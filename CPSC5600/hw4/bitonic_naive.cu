/**
 * Kevin Lundeen, Seattle University, CPSC 5600
 * bitonic_naive.cu - a bitonic sort that only works when the j-loop fits in a single block
 *                  - n must be a power of 2
 */
#include <iostream>
#include <random>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include <cfloat>
using namespace std;
const int MAX_BLOCK_SIZE = 1024; // true for all CUDA architectures so far


/**
  * swaps the given elements in the given array
  * (note the __device__ moniker that says it can only
  *  be called from other device code; we don't need it
  *  here, but __device__ functions can return a value
  *  even though __global__'s cannot)
  */
__device__ void swap(float *data, int a, int b) {
	float temp = data[a];
	data[a] = data[b];
	data[b] = temp;
}

/**
  * inside of the bitonic sort loop for a particular value of i for a given value of k
  * (this function assumes j <= MAX_BLOCK_SIZE--bigger than that and we'd need to 
  *  synchronize across different blocks)
  */
__global__ void bitonicSmall(float *data, int k) {
	__shared__ float local[MAX_BLOCK_SIZE];
	int gindex = blockDim.x * blockIdx.x + threadIdx.x;
	int lindex = threadIdx.x;
	local[lindex] = data[gindex];
	__syncthreads();
	for (int j = min(k/2, blockDim.x/2); j > 0; j /= 2) {
		int ixj = lindex ^ j;
		// avoid data race by only having the lesser of ixj and i actually do the comparison
		if (ixj > lindex) {
			if ((gindex & k) == 0 && local[lindex] > local[ixj])
				swap(local, lindex, ixj);
			if ((gindex & k) != 0 && local[lindex] < local[ixj])
				swap(local, lindex, ixj);
		}
		// wait for all the threads to finish before the next comparison/swap
		__syncthreads();
	}
	data[gindex] = local[lindex];
}

__global__ void bitonicBig(float *data, int j, int k, int n) {
	int gindex = blockDim.x * blockIdx.x + threadIdx.x;
	int ixj = gindex ^ j;
	// avoid data race by only having the lesser of ixj and i actually do the comparison
	if (ixj > gindex) {
		if ((gindex & k) == 0 && data[gindex] > data[ixj])
			swap(data, gindex, ixj);
		if ((gindex & k) != 0 && data[gindex] < data[ixj])
			swap(data, gindex, ixj);
	}
	
}

int main() {
	int fd = open("/home/fac/lundeenk/gpu.lock", O_RDONLY);
    if (fd == -1 || flock(fd, LOCK_EX|LOCK_NB) == -1) {
        std::cout << "GPU is locked by another student--try again shortly" << std::endl;
        return EXIT_FAILURE;
    }
	int n;
	cout << "n = ? (must be power of 2): ";
	cin >> n;
	
	int pad = 1;
	while(pad < n) pad <<= 1;

	// use managed memory for the data array
	float *data;
	cudaMallocManaged(&data, pad * sizeof(*data));

	// fill it with random values
	random_device r;
	default_random_engine gen(r());
	uniform_real_distribution<float> rand(-3.14, +3.14);
	for (int i = 0; i < n; i++)
		data[i] = rand(gen);

	for(int i = n; i < pad; i++)
		data[i] = FLT_MAX;
	
	int blocks = (pad + MAX_BLOCK_SIZE - 1) / MAX_BLOCK_SIZE;
	// sort it with naive bitonic sort
	for (int k = 2; k <= pad; k *= 2) {
		// coming back to the host between values of k acts as a barrier
		// note that in later hardware (compute capabilty >= 7.0), there is a cuda::barrier avaliable
		for(int j = k/2; j >= MAX_BLOCK_SIZE; j /= 2){
			bitonicBig<<<blocks, MAX_BLOCK_SIZE>>>(data, j, k, n);
			cudaError_t err = cudaGetLastError();
			if (err != cudaSuccess) {
				cout << "CUDA error: " << cudaGetErrorString(err) << endl;
			}
			cudaDeviceSynchronize();
		}
		bitonicSmall<<<blocks, MAX_BLOCK_SIZE>>>(data, k);
		cudaError_t err = cudaGetLastError();
		if (err != cudaSuccess) {
			cout << "CUDA error: " << cudaGetErrorString(err) << endl;
		}
		cudaDeviceSynchronize();
	}

	// for (int i = 1; i < n; i++)
	// {
	// 	if(data[i-1] > data[i]){
	// 		cout << "bad data" << endl;
	// 	}
	// }
	
	int flt_max_count = 0;
	for (int i = 0; i < n; i++)
		if (data[i] == FLT_MAX) flt_max_count++;
	cout << "FLT_MAX in first n positions: " << flt_max_count << endl;

	// // print out results
	// for (int i = 0; i < n; i++)
	// 	if (i < 3 || i >= n - 3 || i % 100 == 0)
	// 		cout << data[i] << " ";
	// 	else
	// 		cout << ".";
	// cout << endl;
    cudaFree(data);
	close(fd);
	return 0;
}
