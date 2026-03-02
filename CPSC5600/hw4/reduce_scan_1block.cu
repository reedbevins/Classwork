/**
 * reduce_scan_1block.cu - using dissemination reduction for reducing and scanning a small array with CUDA
 * Kevin Lundeen, Seattle University, CPSC 5600 demo program
 * Notes:
 * - only works for one block (maximum block size for all of CUDA is 1024 threads per block)
 * - eliminated the remaining data races that were in reduce_scan_naive.cu
 * - algo requires power of 2 so we pad with zeros up to 1024 elements
 * - now much faster using block shared memory during loops (which also handily exposed the data races we had before)
 */


// output is sum so far
// take all the final results and scan those with the last block
// do a scan on the blocks

#include <iostream>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
using namespace std;

const int MAX_BLOCK_SIZE = 1024;

__global__ void scan(float *data) {
	__shared__ float local[MAX_BLOCK_SIZE];
	int gindex = threadIdx.x + blockIdx.x * blockDim.x;
	int index = threadIdx.x;
	local[index] = data[gindex];
	for (int stride = 1; stride < blockDim.x; stride *= 2) {
		
		__syncthreads();  // cannot be inside the if-block 'cuz everyone has to call it!
		float addend = 0.0f;
		if (stride <= index)
			addend = local[index - stride];

		__syncthreads();
		local[index] += addend;
	}
	data[gindex] = local[index];
}

__global__ void scanTier2(float *data, float *prefix, int n) {
	__shared__ float local[MAX_BLOCK_SIZE];
	int index = threadIdx.x;
	int blocks = (n + MAX_BLOCK_SIZE - 1) / MAX_BLOCK_SIZE;

	if(index < blocks){
		int gindex = (index + 1) * MAX_BLOCK_SIZE - 1;
        if (gindex >= n) gindex = n - 1;
		local[index] = data[gindex];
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
	prefix[index] = local[index];
}

__global__ void scanPrefix(float *data, float *prefix, int n) {
	int gindex = threadIdx.x + blockIdx.x * blockDim.x;
	int index = blockIdx.x - 1;

	if(gindex >= n) return;

	if (blockIdx.x > 0)
		data[gindex] += prefix[index];
}

void fillArray(float *data, int n, int sz) {
	for (int i = 0; i < n; i++)
		data[i] = (float)(i+1); // + (i+1)/1000.0;
	for (int i = n; i < sz; i++)
		data[i] = 0.0; // pad with 0.0's for addition
}

void printArray(float *data, int n, string title, int m=5) {
	cout << title << ":";
	for (int i = 0; i < m; i++)
		cout << " " << data[i];
	cout << " ...";
	for (int i = n - m; i < n; i++)
		cout << " " << data[i];
	cout << endl;
}

int main(void) {
	int fd = open("/home/fac/lundeenk/gpu.lock", O_RDONLY);
    if (fd == -1 || flock(fd, LOCK_EX|LOCK_NB) == -1) {
        std::cout << "GPU is locked by another student--try again shortly" << std::endl;
        return EXIT_FAILURE;
    }
	int n;
	float *data;
	int threads = MAX_BLOCK_SIZE;
	cout << "How many data elements? ";
	cin >> n;

	float *prefix;
	int size = threads * sizeof(float);
	cudaMalloc((void **) &prefix, size);

	int blocks = (n + threads - 1) / threads;
	int paddedSize = blocks * threads;

	cudaMallocManaged(&data, paddedSize * sizeof(float));
	fillArray(data, n, paddedSize);
	printArray(data, n, "Before");
	scan<<<blocks, threads>>>(data);
	cudaDeviceSynchronize();
	scanTier2<<<1, threads>>>(data, prefix, n);
	cudaDeviceSynchronize();
	scanPrefix<<<blocks, threads>>>(data, prefix, n);
	cudaDeviceSynchronize();
	printArray(data, n, "Scan");
	cudaFree(data);
	cudaFree(prefix);
	close(fd);  // release the lock at the end of main
    return 0;
}
