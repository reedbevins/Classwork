/**
 * 6_extracted.cpp — all examples using the extracted GeneralScan.h
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * Compile: g++ -std=c++11 -Wall -Werror -pedantic -O3 -pthread 6_extracted.cpp -o 6_extracted
 * Run:     ./6_extracted
 *
 * This file demonstrates all five subclasses from the synthesis sequence,
 * now using GeneralScan.h as a standalone header.  Each subclass is just
 * the contract methods — the tree machinery lives in the header.
 */

#include <iostream>
#include <chrono>
#include <vector>
#include <limits>
#include <random>
#include "GeneralScan.h"

// ---------------------------------------------------------------------------
// SumScan (step 0): prefix sum — the original HW1
// ---------------------------------------------------------------------------
class SumScan : public GeneralScan<int, int, int> {
public:
	SumScan(const RawData *data) : GeneralScan(data) {}
protected:
	int init()                       { return 0; }
	int prepare(int datum)           { return datum; }
	int combine(int left, int right) { return left + right; }
	int gen(int tally)               { return tally; }
};

// ---------------------------------------------------------------------------
// MaxScan (step 1): prefix max — swap the operator
// ---------------------------------------------------------------------------
class MaxScan : public GeneralScan<double, double, double> {
public:
	MaxScan(const RawData *data) : GeneralScan(data) {}
protected:
	double init()                              { return std::numeric_limits<double>::lowest(); }
	double prepare(double datum)               { return datum; }
	double combine(double left, double right)  { return left > right ? left : right; }
	double gen(double tally)                   { return tally; }
};

// ---------------------------------------------------------------------------
// GateScan (step 2): survival probability — non-trivial prepare
// ---------------------------------------------------------------------------
class GateScan : public GeneralScan<double, double, double> {
public:
	GateScan(const RawData *data) : GeneralScan(data) {}
protected:
	double init()                              { return 1.0; }
	double prepare(double failProb)            { return 1.0 - failProb; }
	double combine(double left, double right)  { return left * right; }
	double gen(double tally)                   { return tally; }
};

// ---------------------------------------------------------------------------
// FailScan (step 3): failure probability — non-trivial gen
// ---------------------------------------------------------------------------
class FailScan : public GeneralScan<double, double, double> {
public:
	FailScan(const RawData *data) : GeneralScan(data) {}
protected:
	double init()                              { return 1.0; }
	double prepare(double failProb)            { return 1.0 - failProb; }
	double combine(double left, double right)  { return left * right; }
	double gen(double survivalProb)            { return 1.0 - survivalProb; }
};

// ---------------------------------------------------------------------------
// HistoScan (step 4): parallel histogram — ElemType != TallyType
// ---------------------------------------------------------------------------
const int N_BUCKETS = 10;

struct Histo {
	int bucket[N_BUCKETS];
	Histo() {
		for (int i = 0; i < N_BUCKETS; i++)
			bucket[i] = 0;
	}
};

class HistoScan : public GeneralScan<double, Histo, Histo> {
public:
	HistoScan(const RawData *data) : GeneralScan(data) {}
protected:
	Histo init() {
		return Histo();
	}
	Histo prepare(double datum) {
		Histo h;
		int b = (int)(datum * N_BUCKETS);
		if (b >= N_BUCKETS) b = N_BUCKETS - 1;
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
	Histo gen(Histo tally) {
		return tally;
	}
};

// ---------------------------------------------------------------------------
// StdDevScan (step 5): running stddev — three distinct types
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
		if (variance < 0.0) variance = 0.0;
		return sqrt(variance);
	}
};

class StdDevScan : public GeneralScan<double, Stats, double> {
public:
	StdDevScan(const RawData *data) : GeneralScan(data) {}
protected:
	Stats init() {
		return Stats();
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
// Test harness — run all six
// ---------------------------------------------------------------------------
void printHisto(const Histo &h, const char *label) {
	using namespace std;
	cout << label << ": [";
	for (int i = 0; i < N_BUCKETS; i++)
		cout << (i ? ", " : "") << h.bucket[i];
	cout << "]" << endl;
}

bool test_sum() {
	using namespace std;
	const int N = 1<<20;
	vector<int> data(N, 1);
	data[0] = 47;
	data[98213] = 91;
	SumScan scan(&data);
	cout << "sum reduction: " << scan.getReduction()
		 << " (expected " << N + 47 + 91 - 2 << ")" << endl;
	vector<int> prefix(N);
	scan.getScan(&prefix);
	int tally = 0;
	for (int i = 0; i < N; i++) {
		tally += data[i];
		if (prefix[i] != tally) { cout << "  FAILED" << endl; return false; }
	}
	cout << "  OK" << endl;
	return true;
}

bool test_max() {
	using namespace std;
	const int N = 1<<20;
	vector<double> data(N);
	for (int i = 0; i < N; i++) data[i] = N - i;
	data[N/2] = N * 2.0;
	MaxScan scan(&data);
	cout << "max reduction: " << scan.getReduction()
		 << " (expected " << N * 2.0 << ")" << endl;
	vector<double> prefix(N);
	scan.getScan(&prefix);
	double running = numeric_limits<double>::lowest();
	for (int i = 0; i < N; i++) {
		running = max(running, data[i]);
		if (prefix[i] != running) { cout << "  FAILED" << endl; return false; }
	}
	cout << "  OK" << endl;
	return true;
}

bool test_gate() {
	using namespace std;
	const int N = 1<<20;
	vector<double> data(N, 1e-6);
	GateScan scan(&data);
	cout << "gate P(survive): " << scan.getReduction() << endl;
	vector<double> prefix(N);
	scan.getScan(&prefix);
	double check = 1.0;
	for (int i = 0; i < N; i++) {
		check *= (1.0 - data[i]);
		if (abs(prefix[i] - check) > 1e-8) { cout << "  FAILED" << endl; return false; }
	}
	cout << "  OK" << endl;
	return true;
}

bool test_fail() {
	using namespace std;
	const int N = 1<<20;
	vector<double> data(N, 1e-6);
	FailScan scan(&data);
	cout << "fail P(fail): " << 1.0 - scan.getReduction() << endl;
	vector<double> prefix(N);
	scan.getScan(&prefix);
	double survival = 1.0;
	for (int i = 0; i < N; i++) {
		survival *= (1.0 - data[i]);
		if (abs(prefix[i] - (1.0 - survival)) > 1e-8) { cout << "  FAILED" << endl; return false; }
	}
	cout << "  OK" << endl;
	return true;
}

bool test_histo() {
	using namespace std;
	const int N = 1<<20;
	mt19937 rng(42);
	uniform_real_distribution<double> dist(0.0, 1.0);
	vector<double> data(N);
	for (int i = 0; i < N; i++) data[i] = dist(rng);
	HistoScan scan(&data);
	Histo reduction = scan.getReduction();
	printHisto(reduction, "histo");
	int total = 0;
	for (int i = 0; i < N_BUCKETS; i++) total += reduction.bucket[i];
	cout << "  total: " << total << " (expected " << N << ")" << endl;
	cout << "  OK" << endl;
	return true;
}

bool test_stddev() {
	using namespace std;
	const int N = 1<<20;
	mt19937 rng(42);
	normal_distribution<double> dist(100.0, 15.0);
	vector<double> data(N);
	for (int i = 0; i < N; i++) data[i] = dist(rng);
	StdDevScan scan(&data);
	Stats r = scan.getReduction();
	double mean = r.sum / r.n;
	double sd = r.stddev();
	cout << "stddev: n=" << r.n << "  mean=" << mean << "  stddev=" << sd << endl;
	vector<double> prefix(N);
	scan.getScan(&prefix);
	double sum = 0.0, sum_sq = 0.0;
	for (int i = 0; i < N; i++) {
		sum += data[i];
		sum_sq += data[i] * data[i];
		int count = i + 1;
		double em = sum / count;
		double ev = sum_sq / count - em * em;
		if (ev < 0.0) ev = 0.0;
		double expected = sqrt(ev);
		if (count >= 2 && abs(prefix[i] - expected) > 1e-6) { cout << "  FAILED" << endl; return false; }
	}
	cout << "  OK" << endl;
	return true;
}

int main() {
	test_sum();
	test_max();
	test_gate();
	test_fail();
	test_histo();
	test_stddev();
	return 0;
}
