/**
 * 0_template.cpp — templatized prefix sum (HW1 revisited)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 0_template.cpp -o 0_template
 * Run:     ./0_template
 *
 * This is HW1's SumHeap recast as a subclass of a templated base class.
 * The base class holds the tree machinery (reduce, scan, threading).
 * The subclass specifies the algebra via three virtual methods:
 *   init()              — identity element for the operation
 *   prepare(datum)      — convert one data element into a tally
 *   combine(left,right) — associative binary operation on tallies
 *
 * For prefix sum, prepare is identity and combine is addition.
 * Nothing new mathematically — the news is the framework.
 *
 * Together, (ElemType, combine, init) must form a monoid:
 *   - combine is associative: (a+b)+c == a+(b+c)
 *   - init is the identity:   combine(init(),x) == x
 * Associativity is what lets us parenthesize via the tree.
 * Commutativity is NOT required — the tree preserves left/right order.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Base class: parallel reduce and scan on an implicit binary heap.
// Subclasses override init, prepare, combine.
// ---------------------------------------------------------------------------
template <typename ElemType>
class GeneralScan {
public:
	typedef std::vector<ElemType> Data;

	const int N_THREADS = 16;

	GeneralScan(const Data *raw) : reduced(false), n(raw->size()), data(raw), height(ceil(log2(n))) {
		if (1<<height != n)
			throw std::invalid_argument("data size must be power of 2 for now"); // FIXME
		interior = new Data(n - 1);
	}

	virtual ~GeneralScan() {
		delete interior;
	}

	/**
	 * Get the overall reduction (root of the heap).
	 * @return tally of the entire data array
	 */
	ElemType getReduction() {
		reduced = reduced || reduce(ROOT);
		return value(ROOT);
	}

	/**
	 * Compute the inclusive prefix scan into the given output array.
	 * @param output  pre-allocated Data of size n
	 */
	void getScan(Data *output) {
		reduced = reduced || reduce(ROOT);
		scan(ROOT, init(), output);
	}

protected:
	/** @return identity element for combine */
	virtual ElemType init() = 0;

	/** @return datum converted to a tally (may just be datum itself) */
	virtual ElemType prepare(ElemType datum) = 0;

	/** @return combination of two tallies (must be associative) */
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
		if (i < n-1)
			return interior->at(i);
		else
			return prepare(data->at(i - (n-1)));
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
// SumScan: combine is +, init is 0, prepare is identity.
// This is exactly HW1.
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class SumScan : public GeneralScan<int> {
public:
	SumScan(const Data *data) : GeneralScan<int>(data) {}
protected:
	int init()                       { return 0; }
	int prepare(int datum)           { return datum; }
	int combine(int left, int right) { return left + right; }
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	vector<int> data(N, 1);
	data[0] = 47;
	data[98213] = 91;
	int expected = N + 47 + 91 - 2;

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	SumScan scan(&data);
	int reduction = scan.getReduction();
	vector<int> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	cout << "reduction: " << reduction << " (expected " << expected << ")" << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Just checks against a sequential loop.  Not a substitute for real
	//  testing — doesn't cover edge cases, numerical issues, etc.)
	int tally = 0;
	for (int i = 0; i < N; i++) {
		tally += data[i];
		if (prefix[i] != tally) {
			cout << "FAILED at index " << i << endl;
			return 1;
		}
	}
	cout << "scan verified OK" << endl;
	return 0;
}
