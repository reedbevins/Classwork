/**
 * 3_gen.cpp — failure probability at each stage (introducing gen)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 3_gen.cpp -o 3_gen
 * Run:     ./3_gen
 *
 * Same gate probability setup as 2_prepare, but now we want the
 * probability of FAILURE by stage i (i.e., 1 - P(survive through i))
 * rather than the probability of survival.
 *
 * We could just subtract in a loop after getScan, but that's not
 * composable — it's a post-hoc fixup outside the framework.
 * Instead, we add a gen method to the base class:
 *   gen(tally) — convert a prefix tally to the final output value
 *
 * For this problem:
 *   init()              → 1.0
 *   prepare(x)          → 1.0 - x
 *   combine(left,right) → left * right
 *   gen(tally)          → 1.0 - tally   ← NEW: invert survival → failure
 *
 * gen runs on each leaf during the scan pass, after combine.
 * The default gen is identity, so all prior examples are unchanged.
 *
 * Note: "gen" is the POPP name (Mattson, Sanders, Massingill).
 *       "finalize" or "report" might be more descriptive.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Base class: now includes gen() as a post-processing step in scan.
// Default gen is identity (returns tally unchanged), so prior examples
// still work without modification.
// ---------------------------------------------------------------------------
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

	/**
	 * Convert a prefix tally into the final output value.
	 * Default is identity.  Override when the scan output needs
	 * post-processing (e.g., inverting, normalizing, formatting).
	 *
	 * @param tally  the prefix tally up to and including this element
	 * @return       the output value to store
	 */
	virtual ElemType gen(ElemType tally) { return tally; }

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
			output->at(i - (n-1)) = gen(combine(tallyPrior, value(i)));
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
// FailScan: probability of failure by stage i
//   data[i] = probability of failure at stage i
//   scan[i] = 1 - product(1 - data[j]) for j=0..i
//
// The monoid (combine/init) is the same as GateScan.
// gen inverts the survival probability to get failure probability.
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class FailScan : public GeneralScan<double> {
public:
	FailScan(const Data *data) : GeneralScan<double>(data) {}
protected:
	double init()                              { return 1.0; }
	double prepare(double failProb)            { return 1.0 - failProb; }
	double combine(double left, double right)  { return left * right; }
	double gen(double survivalProb)            { return 1.0 - survivalProb; }
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	vector<double> data(N, 1e-6);

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	FailScan scan(&data);
	double reduction = scan.getReduction();  // note: reduction is survival prob, not failure
	vector<double> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	cout << "P(survive all " << N << " stages): " << reduction << endl;
	cout << "P(fail by stage " << N << "):      " << 1.0 - reduction << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Sequential check.  Uniform probs again — doesn't exercise
	//  numerical edge cases like very small survival products.)
	double survival = 1.0;
	for (int i = 0; i < N; i++) {
		survival *= (1.0 - data[i]);
		double expected = 1.0 - survival;
		if (abs(prefix[i] - expected) > 1e-8) {
			cout << "FAILED at index " << i
				 << ": got " << prefix[i] << " expected " << expected << endl;
			return 1;
		}
	}
	cout << "scan verified OK" << endl;
	return 0;
}
