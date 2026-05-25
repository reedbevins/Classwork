/**
 * @file hw4.cu
 * @author Reed Bevins, Seattle University, CPSC 5600
 * @brief reads in csv of x and y values, sorts by x value, and then does a scan of the y values. Outputs a csv with the original index, x value, y value, and scan result.
 * @date 2026-03-01
 * 
 *  Time (%)  Total Time (ns)  Instances  Avg (ns)  Med (ns)  Min (ns)  Max (ns)  StdDev (ns)                Name
 --------  ---------------  ---------  --------  --------  --------  --------  -----------  --------------------------------
     53.2        2,172,247         55  39,495.4  39,581.0    38,077    42,588        826.8  bitonicBig(X_Y *, int, int, int)
     44.0        1,796,926         20  89,846.3  95,639.0    61,403   102,391     10,740.7  bitonicSmall(X_Y *, int)
      1.4           56,667          1  56,667.0  56,667.0    56,667    56,667          0.0  scan(X_Y *)
      1.2           50,555          1  50,555.0  50,555.0    50,555    50,555          0.0  scanPrefix(X_Y *, float *)
      0.1            4,671          1   4,671.0   4,671.0     4,671     4,671          0.0  scanTier2(X_Y *, float *, int)

    One optimization is that I managed memory myself. I am also using shared memory for the kernals with loops.

    Note: the outputs are the same they are just in scientific notation for some reason and this makes it round some times
 */


#include <string>
#include <iostream>
#include <random>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include <cfloat>
#include <fstream>
#include <sstream>
#include <iomanip>

using namespace std;

const int MAX_BLOCK_SIZE = 1024;
const int MAX_DATA_SIZE = 1<<20;

struct X_Y{
    float x = 0;
    float y = 0;
    int origin = 0;
    float sum = 0;
};

/**
  * swaps the given elements in the given array
  * (note the __device__ moniker that says it can only
  *  be called from other device code; we don't need it
  *  here, but __device__ functions can return a value
  *  even though __global__'s cannot)
  */
__device__ void swap(X_Y *data, int a, int b) {
	X_Y temp = data[a];
	data[a] = data[b];
	data[b] = temp;
}

/**
 * @brief sorts local data when j is small enough
 * 
 * @param data array of X_Y structs to sort
 * @param k k value
 * @return __global__ 
 */
__global__ void bitonicSmall(X_Y *data, int k) {
	__shared__ X_Y local[MAX_BLOCK_SIZE];
	int gindex = blockDim.x * blockIdx.x + threadIdx.x;
	int lindex = threadIdx.x;
	local[lindex] = data[gindex];
	__syncthreads();
	for (int j = min(k/2, blockDim.x/2); j > 0; j /= 2) {
		int ixj = lindex ^ j;
		// avoid data race by only having the lesser of ixj and i actually do the comparison
		if (ixj > lindex) {
			if ((gindex & k) == 0 && local[lindex].x > local[ixj].x)
				swap(local, lindex, ixj);
			if ((gindex & k) != 0 && local[lindex].x < local[ixj].x)
				swap(local, lindex, ixj);
		}
		// wait for all the threads to finish before the next comparison/swap
		__syncthreads();
	}
	data[gindex] = local[lindex];
}

/**
 * @brief Sorts global data when j is too big for 1 block
 * 
 * @param data 
 * @param j 
 * @param k 
 * @param n 
 * @return __global__ 
 */
__global__ void bitonicBig(X_Y *data, int j, int k, int n) {
	int gindex = blockDim.x * blockIdx.x + threadIdx.x;
	int ixj = gindex ^ j;
	// avoid data race by only having the lesser of ixj and i actually do the comparison
	if (ixj > gindex) {
		if ((gindex & k) == 0 && data[gindex].x > data[ixj].x)
			swap(data, gindex, ixj);
		if ((gindex & k) != 0 && data[gindex].x < data[ixj].x)
			swap(data, gindex, ixj);
	}
	
}

/**
 * @brief sorts data using cuda kernals
 * 
 * @param data 
 * @param n 
 * @param pad 
 */
void sort(X_Y *data, int n, int pad){
	
	int blocks = (pad + MAX_BLOCK_SIZE - 1) / MAX_BLOCK_SIZE;
	// sort it with naive bitonic sort
	for (int k = 2; k <= pad; k *= 2) {
		// coming back to the host between values of k acts as a barrier
		// note that in later hardware (compute capabilty >= 7.0), there is a cuda::barrier avaliable
		for(int j = k/2; j >= MAX_BLOCK_SIZE; j /= 2){
			bitonicBig<<<blocks, MAX_BLOCK_SIZE>>>(data, j, k, n);
			cudaDeviceSynchronize();
		}
		bitonicSmall<<<blocks, MAX_BLOCK_SIZE>>>(data, k);
		cudaDeviceSynchronize();
	}
}

/**
 * @brief kernal scans blocks of the array
 * 
 * @param data 
 * @return __global__ 
 */
__global__ void scan(X_Y *data) {
	__shared__ float local[MAX_BLOCK_SIZE];
	int gindex = threadIdx.x + blockIdx.x * blockDim.x;
	int index = threadIdx.x;
	local[index] = data[gindex].y;
	for (int stride = 1; stride < blockDim.x; stride *= 2) {
		
		__syncthreads(); 
		float addend = 0.0f;
		if (stride <= index)
			addend = local[index - stride];

		__syncthreads();
		local[index] += addend;
	}
    __syncthreads();
	data[gindex].sum = local[index];
}

/**
 * @brief kernal scans the sum of each block
 * 
 * @param data 
 * @param prefix 
 * @param n 
 * @return __global__ 
 */
__global__ void scanTier2(X_Y *data, float *prefix, int n) {
	__shared__ float local[MAX_BLOCK_SIZE];
	int index = threadIdx.x;

	if(index < ((n + MAX_BLOCK_SIZE - 1) / MAX_BLOCK_SIZE)){
		int gindex = min(n, (threadIdx.x + 1) * MAX_BLOCK_SIZE) - 1;
		local[index] = data[gindex].sum;
	} else {
		local[index] = 0.0f;
	}
	for (int stride = 1; stride < blockDim.x; stride *= 2) {
		
		__syncthreads();
		float addend = 0.0f;
		if (stride <= index)
			addend = local[index - stride];

		__syncthreads();
		local[index] += addend;
	}
    __syncthreads();
	prefix[index] = local[index];
}

/**
 * @brief kernal adds the scan of the block sums to each block
 * 
 * @param data 
 * @param prefix 
 * @return __global__ 
 */
__global__ void scanPrefix(X_Y *data, float *prefix) {
	int gindex = threadIdx.x + blockIdx.x * blockDim.x;
	int index = blockIdx.x - 1;
	if (blockIdx.x > 0)
		data[gindex].sum += prefix[index];
}

/**
 * @brief scans the data using cuda kernals
 * 
 * @param data 
 * @param n 
 */
void scan(X_Y *data, int n){
    float *prefix;
	int size = MAX_BLOCK_SIZE * sizeof(float);
	cudaMalloc((void **) &prefix, size);

    int blocks = (n + MAX_BLOCK_SIZE-1) / MAX_BLOCK_SIZE;

	scan<<<blocks, MAX_BLOCK_SIZE>>>(data);
	cudaDeviceSynchronize();

	scanTier2<<<1, MAX_BLOCK_SIZE>>>(data, prefix, n);
	cudaDeviceSynchronize();

	scanPrefix<<<blocks, MAX_BLOCK_SIZE>>>(data, prefix);
	cudaDeviceSynchronize();

	cudaFree(prefix);
}


/**
 * @brief gets data from file
 * 
 * @param infile 
 * @param n 
 * @return X_Y* 
 */
X_Y* load_data(string infile, int& n){
    ifstream file(infile);
    if (!file.is_open()) {
        cerr << "Failed to open file\n";
        exit(1);
    }

    X_Y *data = new X_Y[MAX_DATA_SIZE];

    string line;
    std::getline(file, line); 
    int count = 0;
    while (std::getline(file, line) && count < MAX_DATA_SIZE) {
        size_t comma_pos = line.find(',');
        if (comma_pos != string::npos) {
            float x = stof(line.substr(0, comma_pos));
            float y = stof(line.substr(comma_pos + 1));
            data[count++] = X_Y{x, y, count};
        }
    }

    file.close();
    n = count;
    return data;

}
/**
 * @brief writes data to file
 * 
 * @param out 
 * @param data 
 * @param n 
 */
void dump_data(string out, X_Y *data, int n){
    fstream file(out, ios::out | ios::trunc);
    if (!file.is_open()) {
        cerr << "Failed to open file\n";
        exit(1);
    }

    file << "n,x,y,scan" << endl;
    for (int i = 0; i < n; i++)
    {
        file << setprecision(8) << data[i].origin << "," << data[i].x << "," << data[i].y << "," << data[i].sum << endl;
    }
    

    file.close();
}

int main() {
    int fd = open("/home/fac/lundeenk/gpu.lock", O_RDONLY);
    if (fd == -1 || flock(fd, LOCK_EX|LOCK_NB) == -1) {
        std::cout << "GPU is locked by another student--try again shortly" << std::endl;
        return EXIT_FAILURE;
    }

    string infile = "/home/fac/lundeenk/x_y.csv";
    string outfile = "./x_y_scan.csv";
    int n = 0;
    X_Y *data = load_data(infile, n);
    if(data == nullptr) {
        cout << "Error loading data from file: " << infile << endl;
        return 1;
    }

    int pad = 1;
	while(pad < n) pad <<= 1;
    for(int i = n; i < pad; i++) data[i] = {FLT_MAX, 0,i};

    X_Y *d_data;
    cudaMalloc((void **) &d_data, pad * sizeof(X_Y));

    cudaMemcpy(d_data, data, pad * sizeof(X_Y), cudaMemcpyHostToDevice);

    cout << "Starting sort" << endl;
    sort(d_data, n, pad);
    cout << "Starting Scan" << endl;
    scan(d_data, pad);
    cudaMemcpy(data, d_data, pad * sizeof(X_Y), cudaMemcpyDeviceToHost);
    dump_data(outfile, data, n);
    delete[] data;
    cudaFree(d_data);
    close(fd);
    return 0;
}