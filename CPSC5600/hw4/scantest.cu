/**
 * reduce_scan_1block.cu - two-kernel prefix scan using dissemination/Hillis-Steele algorithm
 * Refactored to use only two kernels:
 *   1. scan       - scans each block and writes block totals into blockSums[]
 *   2. scanApply  - scans blockSums in-place, then adds the appropriate prefix to each element
 */
#include <iostream>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
using namespace std;

const int MAX_BLOCK_SIZE = 1024;

/**
 * Kernel 1: scan
 * - Each block runs a local Hillis-Steele inclusive scan on its chunk of data.
 * - After the scan, the last (largest) value in the block is written to
 *   blockSums[blockIdx.x], giving us the per-block totals we need for Tier 2.
 */
__global__ void scan(float *data, float *blockSums, int n) {
    __shared__ float local[MAX_BLOCK_SIZE];

    int gindex = threadIdx.x + blockIdx.x * blockDim.x;
    int index  = threadIdx.x;

    // Load from global memory (or 0 if out of range)
    local[index] = (gindex < n) ? data[gindex] : 0.0f;

    // Hillis-Steele inclusive scan within the block
    for (int stride = 1; stride < blockDim.x; stride *= 2) {
        __syncthreads();
        float addend = 0.0f;
        if (stride <= index)
            addend = local[index - stride];
        __syncthreads();
        local[index] += addend;
    }

    // Write scanned value back
    if (gindex < n)
        data[gindex] = local[index];

    // Last thread in each block records the block's total
    if (index == blockDim.x - 1)
        blockSums[blockIdx.x] = local[index];
}

/**
 * Kernel 2: scanApply
 * - Run with exactly 1 block and MAX_BLOCK_SIZE threads.
 * - First, performs an inclusive scan on blockSums[] (at most MAX_BLOCK_SIZE blocks supported).
 * - Then every thread in every original block adds the *preceding* block's scanned sum
 *   to its data element, turning per-block local scans into a global prefix scan.
 *
 * Parameters:
 *   data      - the already locally-scanned data array (from kernel 1)
 *   blockSums - per-block totals written by kernel 1 (length = number of blocks)
 *   n         - number of valid data elements
 *   numBlocks - number of blocks used in kernel 1
 */
__global__ void scanApply(float *data, float *blockSums, int n, int numBlocks) {
    __shared__ float local[MAX_BLOCK_SIZE];

    int index = threadIdx.x;

    // Load block sums (pad with 0 for unused slots)
    local[index] = (index < numBlocks) ? blockSums[index] : 0.0f;

    // Inclusive scan over blockSums
    for (int stride = 1; stride < blockDim.x; stride *= 2) {
        __syncthreads();
        float addend = 0.0f;
        if (stride <= index)
            addend = local[index - stride];
        __syncthreads();
        local[index] += addend;
    }

    // local[b] now holds the sum of all elements in blocks 0..b.
    // We want to add local[b-1] (the exclusive prefix) to every element in block b.
    // Reuse shared memory: write the exclusive prefix for each block.
    __syncthreads();
    float exclusivePrefix = (index > 0) ? local[index - 1] : 0.0f;
    __syncthreads();
    local[index] = exclusivePrefix;  // local[b] = sum of blocks before b
    __syncthreads();

    // Apply: each thread covers one element per block (stride = MAX_BLOCK_SIZE)
    // We iterate so one thread handles all elements in its assigned block.
    for (int b = 0; b < numBlocks; b++) {
        int gindex = index + b * blockDim.x;
        if (gindex < n)
            data[gindex] += local[b];
    }
}

void fillArray(float *data, int n, int sz) {
    for (int i = 0; i < n; i++)
        data[i] = (float)(i + 1);
    for (int i = n; i < sz; i++)
        data[i] = 0.0f;
}

void printArray(float *data, int n, string title, int m = 5) {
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
    if (fd == -1 || flock(fd, LOCK_EX | LOCK_NB) == -1) {
        cout << "GPU is locked by another student--try again shortly" << endl;
        return EXIT_FAILURE;
    }

    int n;
    cout << "How many data elements? ";
    cin >> n;

    int threads    = MAX_BLOCK_SIZE;
    int blocks     = (n + threads - 1) / threads;
    int paddedSize = blocks * threads;

    float *data, *blockSums;
    cudaMallocManaged(&data,      paddedSize * sizeof(float));
    cudaMallocManaged(&blockSums, threads    * sizeof(float)); // up to MAX_BLOCK_SIZE blocks

    fillArray(data, n, paddedSize);
    printArray(data, n, "Before");

    // Kernel 1: local scan within each block; collect block totals
    scan<<<blocks, threads>>>(data, blockSums, n);
    cudaDeviceSynchronize();

    // Kernel 2: scan the block totals, then apply exclusive prefixes globally
    scanApply<<<1, threads>>>(data, blockSums, n, blocks);
    cudaDeviceSynchronize();

    printArray(data, n, "Scan");

    cudaFree(data);
    cudaFree(blockSums);
    close(fd);
    return 0;
}