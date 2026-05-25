/**
 * 1_operator.cpp — prefix max scan (swapping the operator)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 1_operator.cpp -o 1_operator
 * Run:     ./1_operator
 *
 * Same framework as 0_template but with a different combine operator.
 * The only changes from SumScan:
 *   init()              → numeric_limits::lowest()  (identity for max)
 *   combine(left,right) → max(left,right)
 *
 * prepare is still identity.  The scan output at position i is the
 * running maximum of data[0..i].
 *
 * Lesson: switching from sum to max required changing two methods.
 * The tree, the threading, the scan pass — all inherited unchanged.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
#include <limits>
#include <stdexcept>

template <typename ElemType>
class GeneralScan {
public:
	typedef std::vector<ElemType> Data;
	const int N_THREADS = 16;

	GeneralScan(const Data *raw) : reduced(false), n(raw->size()), data(raw), height(ceil(log2(n))) {
		if (1<<height != n)
			throw std::invalid_argument("data size must be power of 2 for now");
		interior = new Data(n - 1);
	}
	virtual ~GeneralScan() { delete interior; }

	ElemType getReduction() {
		reduced = reduced || reduce(ROOT);
		return value(ROOT);
	}
	void getScan(Data *output) {
		reduced = reduced || reduce(ROOT);
		scan(ROOT, init(), output);
	}

protected:
	virtual ElemType init() = 0;
	virtual ElemType prepare(ElemType datum) = 0;
	virtual ElemType combine(ElemType left, ElemType right) = 0;

private:
	const int ROOT = 0;
	bool reduced;
	int n;
	const Data *data;
	Data *interior;
	int height;

	int size()       { return (n-1) + n; }
	int left(int i)  { return i*2+1; }
	int right(int i) { return left(i)+1; }
	bool isLeaf(int i) { return right(i) >= size(); }
	ElemType value(int i) {
		return i < n-1 ? interior->at(i) : prepare(data->at(i - (n-1)));
	}

	bool reduce(int i) {
		if (!isLeaf(i)) {
			if (i < N_THREADS-2) {
				auto handle = std::async(std::launch::async, &GeneralScan::reduce, this, left(i));
				reduce(right(i));
				handle.wait();
			} else {
				reduce(left(i));
				reduce(right(i));
			}
			interior->at(i) = combine(value(left(i)), value(right(i)));
		}
		return true;
	}

	void scan(int i, ElemType tallyPrior, Data *output) {
		if (isLeaf(i)) {
			output->at(i - (n-1)) = combine(tallyPrior, value(i));
		} else {
			if (i < N_THREADS-2) {
				auto handle = std::async(std::launch::async, &GeneralScan::scan,
									this, left(i), tallyPrior, output);
				scan(right(i), combine(tallyPrior, value(left(i))), output);
				handle.wait();
			} else {
				scan(left(i), tallyPrior, output);
				scan(right(i), combine(tallyPrior, value(left(i))), output);
			}
		}
	}
};

// ---------------------------------------------------------------------------
// MaxScan: combine is max, init is -infinity, prepare is identity.
// Only init and combine changed from SumScan.
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class MaxScan : public GeneralScan<double> {
public:
	MaxScan(const Data *data) : GeneralScan<double>(data) {}
protected:
	double init()                              { return std::numeric_limits<double>::lowest(); }
	double prepare(double datum)               { return datum; }
	double combine(double left, double right)  { return left > right ? left : right; }
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	vector<double> data(N);
	for (int i = 0; i < N; i++)
		data[i] = N - i;       // descending: N, N-1, ..., 1
	data[N/2] = N * 2.0;      // spike in the middle

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	MaxScan scan(&data);
	double reduction = scan.getReduction();
	vector<double> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	cout << "max reduction: " << reduction << " (expected " << N * 2.0 << ")" << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Sequential running max.  Doesn't test boundary conditions,
	//  NaN handling, ties, etc.)
	double running_max = numeric_limits<double>::lowest();
	for (int i = 0; i < N; i++) {
		running_max = max(running_max, data[i]);
		if (prefix[i] != running_max) {
			cout << "FAILED at index " << i << endl;
			return 1;
		}
	}
	cout << "scan verified OK" << endl;


	for (int i = N-3; i < N; i++){
		cout << prefix[i] << " ";
	}
	cout << endl;


	double max1 = 0, max2 = 0, max3 = 0;
	for(int i = 0; i < N; i++){
		if(data[i] > max1){
			max3 = max2;
			max2 = max1;
			max1 = data[i];
		}
	}

	cout << max1 << " " << max2 << " " << max3 << endl;

	return 0;
}
