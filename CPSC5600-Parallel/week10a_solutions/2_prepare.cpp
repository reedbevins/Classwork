/**
 * 2_prepare.cpp — gate probability (non-trivial prepare)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 2_prepare.cpp -o 2_prepare
 * Run:     ./2_prepare
 *
 * A pipeline of n stages each has a probability x_i of failure.
 * The probability of surviving through stage i is:
 *     product(1 - x_j) for j = 0..i
 *
 * This is the practice exam "gate probability" problem.  For the
 * first time, prepare does real work:
 *   init()              → 1.0          (multiplicative identity)
 *   prepare(x)          → 1.0 - x      (failure prob → pass prob)
 *   combine(left,right) → left * right  (independent events multiply)
 *
 * The monoid is (R, *, 1).  Note that commutativity holds here
 * (multiplication is commutative) but is NOT required by the
 * framework — we only need associativity.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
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
// GateScan: probability of passing through stages 0..i
//   data[i] = probability of FAILURE at stage i
//   scan[i] = product of (1 - data[j]) for j=0..i = probability of passing
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class GateScan : public GeneralScan<double> {
public:
	GateScan(const Data *data) : GeneralScan<double>(data) {}
protected:
	double init()                              { return 1.0; }
	double prepare(double failProb)            { return 1.0 - failProb; }
	double combine(double left, double right)  { return left * right; }
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	vector<double> data(N, 1e-6);  // small failure probs so product doesn't vanish

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	GateScan scan(&data);
	double reduction = scan.getReduction();
	vector<double> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	cout << "P(survive all " << N << " stages): " << reduction << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Sequential prefix product.  Uniform failure probs are a weak test —
	//  doesn't stress varying magnitudes or near-zero products.)
	double check = 1.0;
	for (int i = 0; i < N; i++) {
		check *= (1.0 - data[i]);
		if (abs(prefix[i] - check) > 1e-8) {
			cout << "FAILED at index " << i
				 << ": got " << prefix[i] << " expected " << check << endl;
			return 1;
		}
	}
	cout << "scan verified OK" << endl;
	return 0;
}
