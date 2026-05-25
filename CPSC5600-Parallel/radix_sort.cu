/**
 * radix_sort.cu — GPU radix sort built from scan (the primitive inside the sort)
 *
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: nvcc -o radix_sort radix_sort.cu
 * Run:     ./radix_sort
 *
 * SYNTHESIS CONTEXT
 * ================
 * This file demonstrates how radix sort is built entirely from primitives
 * you've already implemented this quarter:
 *
 *   - Prefix scan (HW1, HW4): Each radix pass uses exclusive prefix sum
 *     to compute destination indices for the scatter step.
 *
 *   - Barrier synchronization (HW2): We use __syncthreads() within blocks
 *     just like bitonic sort, but for a fundamentally different purpose —
 *     here it guards the scan, not compare-and-swap.
 *
 *   - Two-tier coordination (HW4): For large arrays, we'd need the same
 *     block-scan → scan-block-sums → propagate pattern from your GPU scan
 *     homework. This version uses a single block for clarity.
 *
 * RADIX SORT vs BITONIC SORT
 * ==========================
 * Bitonic sort (HW2):
 *   - Comparison-based: O(n log²n) work, O(log²n) span
 *   - Built from compare-and-swap + barrier synchronization
 *   - Data-independent access pattern (great for GPU warp efficiency)
 *   - CUB uses it for small, fixed-size sorts within a warp/block
 *
 * Radix sort (this file):
 *   - Not comparison-based: O(n·k) work where k = number of bits
 *   - Built from scan + scatter — scan IS the engine inside the sort
 *   - Data-dependent scatter (less regular, but fewer total operations)
 *   - CUB/Thrust use it for large arrays (DeviceRadixSort)
 *
 * Both are sorts, but built from different fundamental operations:
 *   Bitonic → synchronize primitive (barriers between compare-swap stages)
 *   Radix   → scan primitive (prefix sum computes destination addresses)
 *
 * THE KEY INSIGHT
 * ==============
 * Each pass of radix sort processes one bit position. For that bit:
 *   1. Evaluate predicate: is this key's bit 0 or 1?
 *   2. Scan the predicates: exclusive prefix sum of "bit is 0" gives
 *      the destination index for 0-keys; likewise for 1-keys
 *   3. Scatter: move each key to its computed destination
 *
 * That's it. Steps 1 and 3 are trivial. Step 2 — the scan — does all
 * the real work. You implemented that scan in HW1 (CPU) and HW4 (GPU).
 * Radix sort is just "apply scan k times, once per bit."
 *
 * WHY THIS MATTERS
 * ================
 * When you call thrust::sort or cub::DeviceRadixSort, the inner loop
 * is calling cub::DeviceScan — the exact same two-tier prefix scan
 * you built in HW4. Production sort = your scan homework + a for loop.
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

/// Number of elements to sort (must be <= 1024 for single-block version)
const int N = 16;

/// Number of bits to sort on (enough for values 0..N-1 or small test data)
const int NUM_BITS = 8;

/**
 * Inclusive prefix sum within a single block (dissemination pattern).
 *
 * This is the SAME algorithm from HW4's reduce_scan_1block.cu, just
 * adapted to use int and return the total.
 *
 * Uses the Hillis-Steele (dissemination) pattern:
 *   - Each step, every thread adds the value 'stride' positions to its left
 *   - After log2(n) steps, each position holds its inclusive prefix sum
 *
 * @param data    shared memory array (modified in place)
 * @param n       number of elements
 * @return        total sum of all elements (i.e., data[n-1] after the scan)
 *
 * Connection to your work:
 *   HW4: reduce_scan_1block.cu = this scan
 *   HW1: Ladner-Fischer prefix sum on CPU = same idea, different tree structure
 *   HW3: MPI_Allreduce = the "combine" step, done differently
 */
__device__ int scan(int *data, int n) {
	int tid = threadIdx.x;

	// --- Inclusive scan (Hillis-Steele / dissemination) ---
	// Same double-__syncthreads() pattern as reduce_scan_1block.cu:
	//   first sync: wait for writing partner to store before we read
	//   second sync: wait for reading partner to pull before we update
	for (int stride = 1; stride < n; stride *= 2) {
		__syncthreads();
		int addend = 0;
		if (stride <= tid)
			addend = data[tid - stride];
		__syncthreads();
		data[tid] += addend;
	}

	return data[n - 1];
}

/**
 * One pass of radix sort for a single bit position.
 *
 * This kernel implements the three-step pattern for one bit:
 *   Step 1: Evaluate predicate (is bit 0?)
 *   Step 2: Scan the predicates  ← THIS IS WHERE THE WORK HAPPENS
 *   Step 3: Scatter to destination
 *
 * The scan in step 2 computes two things:
 *   - zeros_before[i]: how many 0-bit keys come before position i
 *   - ones_before[i]:  how many 1-bit keys come before position i
 *
 * These ARE the destination addresses. A key with bit=0 goes to
 * index zeros_before[i]. A key with bit=1 goes to index
 * total_zeros + ones_before[i].
 *
 * @param d_in   input keys (device memory)
 * @param d_out  output keys (device memory, reordered by this bit)
 * @param n      number of keys
 * @param bit    which bit position to sort on (0 = LSB)
 */
__global__ void radix_sort_pass(int *d_in, int *d_out, int n, int bit) {
	int tid = threadIdx.x;

	// Shared memory for the scan workspace
	// (In HW4, this was your per-block shared memory for the scan kernel)
	__shared__ int zeros[1024];  // predicate: bit is 00
	__shared__ int ones[1024];   // predicate: bit is 01
	__shared__ int twos[1024];   // not used in this 1-bit version, but would be for radix-4 or higher
	__shared__ int threes[1024]; // likewise for radix-4 or higher

	// ---------------------------------------------------------------
	// STEP 1: Evaluate predicate
	// Trivial — just test one bit. This is the "compute locally" phase.
	// ---------------------------------------------------------------
	int key = (tid < n) ? d_in[tid] : 0;
	int b = (key >> bit) & 3;  // extract the bit at position 'bit'


	zeros[tid] = (tid < n && b == 0) ? 1 : 0;
	ones[tid]  = (tid < n && b == 1) ? 1 : 0;
	twos[tid]  = (tid < n && b == 2) ? 1 : 0;
	threes[tid] = (tid < n && b == 3) ? 1 : 0;
	__syncthreads();

	// ---------------------------------------------------------------
	// STEP 2: Scan the predicates
	// THIS is the core of radix sort — everything else is bookkeeping.
	// We compute exclusive prefix sums of both predicates:
	//   zeros_scan[i] = number of 0-bit keys at positions 0..i-1
	//   ones_scan[i]  = number of 1-bit keys at positions 0..i-1
	//
	// After scanning:
	//   zeros_scan[i] is one more than the destination for the i-th 0-key
	//   total_zeros + ones_scan[i] likewise for 1-keys
	//   (inclusive scan counts self, so subtract 1 for zero-based index)
	//
	// This is YOUR HW1/HW4 scan doing the heavy lifting inside a sort.
	// ---------------------------------------------------------------
	// Run the scans — same dissemination algorithm as HW4's reduce_scan_1block.cu
	// All 1024 threads participate; positions >= n are zero so they don't affect sums.
	// The scan returns the total, so no separate counting step needed.
	int total_zeros = scan(zeros, blockDim.x);
	// No __syncthreads() needed: the two scans use independent arrays
	int total_ones = scan(ones, blockDim.x);
	int total_twos = scan(twos, blockDim.x);
	int total_threes = scan(threes, blockDim.x);
	__syncthreads();

	// ---------------------------------------------------------------
	// STEP 3: Scatter
	// Each key now knows its destination. Move it there.
	// The inclusive scan counts self, so subtract 1 for zero-based dest.
	//   - 0-bit keys go to index zeros[tid] - 1  (packed at the front)
	//   - 1-bit keys go to index total_zeros + ones[tid] - 1  (packed after)
	// This is a stable partition: keys with the same bit value keep
	// their relative order, which is essential for radix sort correctness.
	// ---------------------------------------------------------------
	if (tid < n) {
		int dest;
		if (b == 0)
			dest = zeros[tid] - 1;                  // 0-keys: inclusive, so -1
		else if (b == 1)
			dest = total_zeros + ones[tid] - 1;      // 1-keys: after all 0s
		else if (b == 2)
			dest = total_zeros + total_ones + twos[tid] - 1;      // 2-keys: after all 0s and 1s
		else
			dest = total_zeros + total_ones + total_twos + threes[tid] - 1;      // 3-keys: after all 0s, 1s, and 2s
		d_out[dest] = key;
	}
}

/**
 * Print an array (for small test cases).
 */
void print_array(const char *label, int *arr, int n) {
	printf("%s: [", label);
	for (int i = 0; i < n; i++)
		printf("%s%d", i ? ", " : "", arr[i]);
	printf("]\n");
}

/**
 * Print a binary representation of each element alongside its value
 * to help visualize how radix sort processes bits.
 */
void print_binary(const char *label, int *arr, int n, int num_bits) {
	printf("%s:\n", label);
	for (int i = 0; i < n; i++) {
		printf("  [%2d] = %3d = ", i, arr[i]);
		for (int b = num_bits - 1; b >= 0; b--)
			printf("%d", (arr[i] >> b) & 1);
		printf("\n");
	}
}

/**
 * Main: run radix sort bit by bit, showing the state after each pass.
 *
 * The outer loop iterates over bit positions from LSB to MSB.
 * Each iteration calls one radix pass = one scan + one scatter.
 *
 * Total work: O(n * k) where k = NUM_BITS
 * Each pass: O(n) work for the scan, O(n) for scatter
 *
 * Compare to bitonic sort: O(n * log²n) work
 * For 32-bit keys and large n, radix wins because k=32 < log²n for n > ~65K
 */
int main() {
	int h_data[N];

	// Generate shuffled test data
	srand(42);
	for (int i = 0; i < N; i++)
		h_data[i] = i;
	for (int i = N - 1; i > 0; i--) {
		int j = rand() % (i + 1);
		int tmp = h_data[i]; h_data[i] = h_data[j]; h_data[j] = tmp;
	}

	printf("=== GPU Radix Sort: Scan as the Engine Inside Sort ===\n\n");
	print_array("Input", h_data, N);
	print_binary("Binary view", h_data, N, NUM_BITS);
	printf("\n");

	// Allocate device memory (double-buffered, ping-pong between passes)
	int *d_buf0, *d_buf1;
	cudaMalloc(&d_buf0, N * sizeof(int));
	cudaMalloc(&d_buf1, N * sizeof(int));
	cudaMemcpy(d_buf0, h_data, N * sizeof(int), cudaMemcpyHostToDevice);

	// --- The outer loop: one scan-based pass per bit ---
	// This is the entire radix sort. Each pass is:
	//   evaluate predicate → scan → scatter
	// After k passes, the array is sorted.
	int *d_in = d_buf0, *d_out = d_buf1;
	int radixBits = 2; // number of bits processed per pass (1 for simplicity, can be >1 for radix-4 or higher)
	for (int bit = 0; bit < NUM_BITS; bit += radixBits) {
		radix_sort_pass<<<1, 1024>>>(d_in, d_out, N, bit);
		cudaDeviceSynchronize();

		// Show the state after this pass
		cudaMemcpy(h_data, d_out, N * sizeof(int), cudaMemcpyDeviceToHost);
		printf("After pass %d (bit %d):\n", bit, bit);
		print_array("  data", h_data, N);

		// Ping-pong buffers
		int *tmp = d_in; d_in = d_out; d_out = tmp;
	}

	printf("\n");
	cudaMemcpy(h_data, d_in, N * sizeof(int), cudaMemcpyDeviceToHost);
	print_array("Final sorted", h_data, N);

	// Verify
	bool sorted = true;
	for (int i = 1; i < N; i++)
		if (h_data[i] < h_data[i - 1]) { sorted = false; break; }
	printf("\nVerification: %s\n", sorted ? "PASSED" : "FAILED");

	printf("\n");
	printf("=== Summary ===\n");
	printf("Each radix pass = predicate + SCAN + scatter\n");
	printf("Total passes = %d (one per bit)\n", NUM_BITS);
	printf("The scan IS the sort. Everything else is bookkeeping.\n");
	printf("\n");
	printf("Production equivalent: cub::DeviceRadixSort calls cub::DeviceScan\n");
	printf("  internally — the same two-tier scan algorithm from your HW4.\n");

	cudaFree(d_buf0);
	cudaFree(d_buf1);
	return 0;
}

