/**
 * 4_tally.cpp — parallel histogram (ElemType != TallyType)
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 4_tally.cpp -o 4_tally
 * Run:     ./4_tally
 *
 * Build a histogram of doubles in [0, 1) with 10 buckets.
 * The data is doubles, but the tally is a Histo struct — an array
 * of 10 bucket counts.  This is the first time ElemType != TallyType.
 *
 * The base class now takes two template parameters:
 *   ElemType  — type of the input data
 *   TallyType — type of interior nodes and scan output (default: ElemType)
 *
 * For this problem:
 *   init()              → Histo with all zeros
 *   prepare(x)          → Histo with 1 in the appropriate bucket
 *   combine(left,right) → element-wise sum of buckets
 *   gen(tally)          → tally (identity — the histogram IS the answer)
 *
 * The monoid is (Histo, element-wise +, zero-Histo).
 *
 * The scan output is a running histogram: scan[i] has the bucket
 * counts for data[0..i].  (The reduction alone — the overall
 * histogram — is the more common use case, but the scan shows
 * the framework handles it.)
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <future>
#include <cmath>
#include <random>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Base class: now takes ElemType and TallyType (defaults to ElemType).
// When TallyType differs from ElemType, prepare converts ElemType → TallyType
// and the interior nodes, scan output, and combine all operate on TallyType.
// ---------------------------------------------------------------------------
template <typename ElemType, typename TallyType=ElemType>
class GeneralScan {
public:
	typedef std::vector<ElemType> RawData;
	typedef std::vector<TallyType> TallyData;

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
	void getScan(TallyData *output) {
		reduced = reduced || reduce(ROOT);
		scan(ROOT, init(), output);
	}

protected:
	virtual TallyType init() = 0;
	virtual TallyType prepare(ElemType datum) = 0;
	virtual TallyType combine(TallyType left, TallyType right) = 0;
	virtual TallyType gen(TallyType tally) { return tally; }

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

	void scan(int i, TallyType tallyPrior, TallyData *output) {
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
// Histo: a tally of 10 bucket counts for values in [0, 1).
// ---------------------------------------------------------------------------
const int N_BUCKETS = 10;

struct Histo {
	int bucket[N_BUCKETS];
	Histo() {
		for (int i = 0; i < N_BUCKETS; i++)
			bucket[i] = 0;
	}
};

// ---------------------------------------------------------------------------
// HistoScan: parallel histogram over doubles in [0, 1).
//   ElemType  = double
//   TallyType = Histo
//
// TODO: fill in the subclass
// ---------------------------------------------------------------------------
class HistoScan : public GeneralScan<double, Histo> {
public:
	HistoScan(const RawData *data) : GeneralScan<double, Histo>(data) {}
protected:
	Histo init() {
		return Histo();  // all zeros — additive identity
	}
	Histo prepare(double datum) {
		Histo h;
		int b = (int)(datum * N_BUCKETS);
		if (b >= N_BUCKETS) b = N_BUCKETS - 1;  // clamp 1.0
		if (b < 0) b = 0;
		h.bucket[b] = 1;
		return h;
	}
	Histo combine(Histo left, Histo right) {
		Histo h;
		for (int i = 0; i < N_BUCKETS; i++)
			h.bucket[i] = left.bucket[i] + right.bucket[i];
		return h;
	}
};

// ---------------------------------------------------------------------------
// Test harness
// ---------------------------------------------------------------------------
void printHisto(const Histo &h, const char *label) {
	using namespace std;
	cout << label << ": [";
	for (int i = 0; i < N_BUCKETS; i++)
		cout << (i ? ", " : "") << h.bucket[i];
	cout << "]" << endl;
}

int main() {
	using namespace std;

	// --- setup ---
	const int N = 1<<20;
	mt19937 rng(42);
	uniform_real_distribution<double> dist(0.0, 1.0);
	vector<double> data(N);
	for (int i = 0; i < N; i++)
		data[i] = dist(rng);

	// --- set up the timer ---
	auto start = chrono::steady_clock::now();

	// --- run the model ---
	HistoScan scan(&data);
	Histo reduction = scan.getReduction();
	vector<Histo> prefix(N);
	scan.getScan(&prefix);

	// --- stop timer and report ---
	auto end = chrono::steady_clock::now();
	printHisto(reduction, "histogram");

	int total = 0;
	for (int i = 0; i < N_BUCKETS; i++)
		total += reduction.bucket[i];
	cout << "total: " << total << " (expected " << N << ")" << endl;
	cout << "in " << chrono::duration<double,milli>(end-start).count() << " ms" << endl;

	// --- cheesy verification ---
	// (Sequential histogram accumulation.  Only checks uniform random data —
	//  doesn't test boundary values like exactly 0.0 or 1.0, negatives, etc.)
	Histo check;
	for (int i = 0; i < N; i++) {
		int b = (int)(data[i] * N_BUCKETS);
		if (b >= N_BUCKETS) b = N_BUCKETS - 1;
		if (b < 0) b = 0;
		check.bucket[b]++;
		for (int j = 0; j < N_BUCKETS; j++) {
			if (prefix[i].bucket[j] != check.bucket[j]) {
				cout << "FAILED at index " << i << " bucket " << j << endl;
				return 1;
			}
		}
	}
	cout << "scan verified OK" << endl;
	return 0;
}
