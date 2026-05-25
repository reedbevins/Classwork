/**
 * 5_output.cpp — running standard deviation (gen produces a third type)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 5_output.cpp -o 5_output
 * Run:     ./5_output
 *
 * Compute the running (prefix) population standard deviation:
 *   output[i] = stddev(data[0..i])
 *
 * This requires tracking sum, sum-of-squares, and count in the tally,
 * then computing sqrt(E[x^2] - E[x]^2) in gen.  Three distinct types:
 *   ElemType   = double        (the raw data values)
 *   TallyType  = Stats         (n, sum, sum_sq)
 *   OutputType = double        (the standard deviation)
 *
 * The base class now takes three template parameters:
 *   ElemType, TallyType, OutputType (each defaulting to the previous)
 *
 * For this problem:
 *   init()              → Stats()               (zero: n=0, sum=0, sum_sq=0)
 *   prepare(x)          → Stats(x)               (one datum: n=1, sum=x, sum_sq=x*x)
 *   combine(left,right) → Stats{l.n+r.n, l.sum+r.sum, l.sum_sq+r.sum_sq}
 *   gen(tally)          → tally.stddev()
 *
 * gen here is doing real work: it takes a Stats tally and produces
 * a double.  OutputType != TallyType, and the scan output vector
 * is vector<double>, not vector<Stats>.
 *
 * gen is now pure virtual — there is no sensible default conversion
 * from an arbitrary TallyType to an arbitrary OutputType.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
#include <random>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Base class: three template parameters.
//   ElemType   — input data
//   TallyType  — interior nodes and accumulation (default: ElemType)
//   OutputType — scan output after gen (default: TallyType)
//
// gen is pure virtual.  When OutputType == TallyType, subclass can
// just return tally.
// ---------------------------------------------------------------------------
template <typename ElemType, typename TallyType=ElemType, typename OutputType=TallyType>
class GeneralScan {
public:
	typedef std::vector<ElemType> RawData;
	typedef std::vector<TallyType> TallyData;
	typedef std::vector<OutputType> OutputData;

	const int N_THREADS = 16;

	GeneralScan(const RawData *raw) : reduced(false), n(raw->size()), data(raw), height(ceil(log2(n))) {
		if (1<<height != n)
			throw std::invalid_argument("data size must be power of 2 for now");
		interior = new TallyData(n - 1);
	}
	virtual ~GeneralScan() { delete interior; }

	TallyType getReduction() {
		reduced = reduced || reduce(ROOT);
		return value(ROOT);
	}
	void getScan(OutputData *output) {
		reduced = reduced || reduce(ROOT);
		scan(ROOT, init(), output);
	}

protected:
	virtual TallyType init() = 0;
	virtual TallyType prepare(ElemType datum) = 0;
	virtual TallyType combine(TallyType left, TallyType right) = 0;
	virtual OutputType gen(TallyType tally) = 0;

private:
	const int ROOT = 0;
	bool reduced;
	int n;
	const RawData *data;
	TallyData *interior;
	int height;

	int size()       { return (n-1) + n; }
	int left(int i)  { return i*2+1; }
	int right(int i) { return left(i)+1; }
	bool isLeaf(int i) { return right(i) >= size(); }
	TallyType value(int i) {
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

	void scan(int i, TallyType tallyPrior, OutputData *output) {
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
// Stats: sufficient statistics for computing standard deviation.
// ---------------------------------------------------------------------------
struct Stats {
	int n;
	double sum;
	double sum_sq;

	Stats() : n(0), sum(0.0), sum_sq(0.0) {}
	Stats(double datum) : n(1), sum(datum), sum_sq(datum * datum) {}
	Stats(int n, double sum, double sum_sq) : n(n), sum(sum), sum_sq(sum_sq) {}

	double stddev() const {
		if (n < 2)
			return 0.0;
		double mean = sum / n;
		double variance = sum_sq / n - mean * mean;
		if (variance < 0.0) variance = 0.0;  // numerical guard
		return sqrt(variance);
	}
};

// ---------------------------------------------------------------------------
// StdDevScan: running standard deviation
//   ElemType   = double  (raw data)
//   TallyType  = Stats   (n, sum, sum_sq)
//   OutputType = double  (the stddev at each position)
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class StdDevScan : public GeneralScan<double, Stats, double> {
public:
	StdDevScan(const RawData *data) : GeneralScan<double, Stats, double>(data) {}
protected:
	Stats init() {
		return Stats();  // n=0, sum=0, sum_sq=0
	}
	Stats prepare(double datum) {
		return Stats(datum);
	}
	Stats combine(Stats left, Stats right) {
		return Stats(left.n + right.n,
					 left.sum + right.sum,
					 left.sum_sq + right.sum_sq);
	}
	double gen(Stats tally) {
		return tally.stddev();
	}
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	mt19937 rng(42);
	normal_distribution<double> dist(100.0, 15.0);  // mu=100, sigma=15
	vector<double> data(N);
	for (int i = 0; i < N; i++)
		data[i] = dist(rng);

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	StdDevScan scan(&data);
	Stats reduction = scan.getReduction();
	vector<double> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	double mean = reduction.sum / reduction.n;
	double stddev = reduction.stddev();
	cout << "overall: n=" << reduction.n
		 << "  mean=" << mean
		 << "  stddev=" << stddev << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Sequential check using the same E[x^2]-E[x]^2 formula, so this
	//  really only tests the tree plumbing, not numerical stability.
	//  A proper test would use Welford's one-pass algorithm as reference.)
	double sum = 0.0, sum_sq = 0.0;
	for (int i = 0; i < N; i++) {
		sum += data[i];
		sum_sq += data[i] * data[i];
		int count = i + 1;
		double exp_mean = sum / count;
		double exp_var = sum_sq / count - exp_mean * exp_mean;
		if (exp_var < 0.0) exp_var = 0.0;
		double expected = sqrt(exp_var);
		if (count >= 2 && abs(prefix[i] - expected) > 1e-6) {
			cout << "FAILED at index " << i
				 << ": got " << prefix[i] << " expected " << expected << endl;
			return 1;
		}
	}
	cout << "scan verified OK" << endl;
	return 0;
}
