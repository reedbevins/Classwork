/**
 * GeneralScan.h — generalized parallel prefix scan framework
 * Kevin Lundeen, Seattle University, CPSC 5600, Synthesis Week, w26
 *
 * A templated base class for parallel reduce and scan on an implicit
 * binary heap.  Subclasses override init, prepare, combine, and gen
 * to define the specific operation.
 *
 * Template parameters:
 *   ElemType   -- type of elements in the input data array
 *   TallyType  -- type of interior node accumulators (default: ElemType)
 *   OutputType -- type of elements in the scan output (default: TallyType)
 *
 * Subclass contract (the four virtual methods):
 *   init    -- identity element for combine
 *   prepare -- convert one ElemType into a TallyType
 *   combine -- associative binary operation on TallyType
 *   gen     -- convert a TallyType into an OutputType for scan output
 *
 * The combine operation must be associative but need not be commutative.
 * Together, (TallyType, combine, init) form a monoid.
 *
 * Note: "gen" follows the naming convention in POPP (Mattson, Sanders,
 *       Massingill), though "finalize" or "report" might be more
 *       descriptive.
 */

#pragma once
#include <vector>
#include <future>
#include <cmath>
#include <stdexcept>

template <typename ElemType, typename TallyType=ElemType, typename OutputType=TallyType>
class GeneralScan {
public:
	typedef std::vector<ElemType> RawData;
	typedef std::vector<TallyType> TallyData;
	typedef std::vector<OutputType> OutputData;

	const int N_THREADS = 16;

	GeneralScan(const RawData *raw) : reduced(false), n(raw->size()), data(raw), height(ceil(log2(n))) {
		if (1<<height != n)
			throw std::invalid_argument("data size must be power of 2 for now"); // FIXME
		interior = new TallyData(n - 1);
	}
	virtual ~GeneralScan() { delete interior; }

	/**
	 * Get the overall reduction (root of the heap).
	 * @return tally of the entire data array
	 */
	TallyType getReduction() {
		reduced = reduced || reduce(ROOT);
		return value(ROOT);
	}

	/**
	 * Compute the inclusive prefix scan into the given output array.
	 * Calls gen on each prefix tally to produce the output.
	 * @param output  pre-allocated OutputData of size n
	 */
	void getScan(OutputData *output) {
		reduced = reduced || reduce(ROOT);
		scan(ROOT, init(), output);
	}

protected:
	/** @return identity element for combine */
	virtual TallyType init() = 0;

	/** @return datum converted to a tally */
	virtual TallyType prepare(ElemType datum) = 0;

	/** @return combination of two tallies (must be associative) */
	virtual TallyType combine(TallyType left, TallyType right) = 0;

	/**
	 * Convert a prefix tally into the final output value.
	 * Override to post-process (e.g., inverting, normalizing).
	 * @param tally  the prefix tally up to and including this element
	 * @return       the output value to store
	 */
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
