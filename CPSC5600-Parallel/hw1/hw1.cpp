#include <iostream>
#include <utility>
#include <stdexcept>
#include <vector>
#include <chrono>
#pragma once

using namespace std;


typedef vector<int> Data;

class Heaper {
public:
    Heaper(const Data *data): n(data->size()), data(data) {
        interior = new Data(*data);
    }
    ~Heaper() {
        delete interior;
    }

protected:
    int n;
    const Data *data;
    Data* interior;

    virtual int size() {
        return (n-1) + n;
    }

    virtual int value(int i){
        if (i < n-1) {
            return interior->at(i);
        }
        return data->at(i - (n-1));
    }

    bool hasLeft(int index) {
        return left(index) < size();
    }

    bool hasRight(int index) {
        return right(index) < size();
    }

    int left(int index) {
        return 2 * index + 1;
    }

    int right(int index) {
        return 2 * index + 2;
    }

    int parent(int index) {
        return (index - 1) / 2;
    }

    bool isLeaf(int index) {
        return index >= n - 1;
    }

};

class SumHeap : public Heaper {
public:
    SumHeap(const Data *data): Heaper(data) {
        calcSum(0);
    }

    int sum(int i){
        return value(i);
    }

    void prefixSums(Data *sums) {
        
    }

private:

    int calcSum(int index) {
        if (isLeaf(index)) {
            return value(index);
        }
        int leftSum = calcSum(left(index));
        int rightSum = calcSum(right(index));
        int total = leftSum + rightSum;
        (*interior)[index] = total;
        return total;
    }
};


const int N = 1<<26;  // FIXME must be power of 2 for now

int main() {
    Data data(N, 1);  // put a 1 in each element of the data array
    data[0] = 10;
    Data prefix(N, 1);

    // start timer
    auto start = chrono::steady_clock::now();

    SumHeap heap(&data);
    heap.prefixSums(&prefix);

    // stop timer
    auto end = chrono::steady_clock::now();
    auto elpased = chrono::duration<double,milli>(end-start).count();

    int check = 10;
    for (int elem: prefix)
        if (elem != check++) {
            cout << "FAILED RESULT at " << check-1;
            break;
        }
    cout << "in " << elpased << "ms" << endl;
    return 0;
}
