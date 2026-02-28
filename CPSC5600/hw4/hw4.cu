#include <string>
#include <iostream>

using namespace std;

class X_Y{
private:
    int x;
    int y;
};

void sort(X_Y *data, int n){

}

void scan(X_Y *data, int n){

}

void dump_data(string out, X_Y *data, int n){

}

int main() {
    string infile = " ";
    string outfile = "./x_y_scan.txt";
    int n = 0;
    X_Y *data = load_data(infile, n);
    if(data == nullptr) {
        cout << "Error loading data from file: " << infile << endl;
        return 1;
    }
    sort(data, n);
    scan(data, n);
    dump_data(outfile, data, n);
    delete[] data;
    return 0;
}