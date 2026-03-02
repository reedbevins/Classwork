#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <string>

using namespace std;

const double EPS = 1e-6;   // tolerance for float comparison

bool nearlyEqual(double a, double b, double eps = EPS) {
    return fabs(a - b) <= eps * max(1.0, max(fabs(a), fabs(b)));
}

bool parseLine(const string& line, int& n, double& x, double& y, double& scan) {
    stringstream ss(line);
    string token;

    if (!getline(ss, token, ',')) return false;
    n = stoi(token);

    if (!getline(ss, token, ',')) return false;
    x = stod(token);

    if (!getline(ss, token, ',')) return false;
    y = stod(token);

    if (!getline(ss, token, ',')) return false;
    scan = stod(token);

    return true;
}

int main(int argc, char* argv[]) {

    if (argc != 3) {
        cout << "Usage: " << argv[0] << " file1.csv file2.csv\n";
        return 1;
    }

    ifstream f1(argv[1]);
    ifstream f2(argv[2]);

    if (!f1 || !f2) {
        cout << "Error opening files.\n";
        return 1;
    }

    string line1, line2;

    // Skip header
    getline(f1, line1);
    getline(f2, line2);

    int lineNumber = 1;
    bool allMatch = true;

    while (true) {
        bool read1 = static_cast<bool>(getline(f1, line1));
        bool read2 = static_cast<bool>(getline(f2, line2));

        if (!read1 && !read2) break;

        if (read1 != read2) {
            cout << "Files differ in length.\n";
            return 1;
        }

        int n1, n2;
        double x1, y1, s1;
        double x2, y2, s2;

        if (!parseLine(line1, n1, x1, y1, s1) ||
            !parseLine(line2, n2, x2, y2, s2)) {
            cout << "Error parsing line " << lineNumber << endl;
            return 1;
        }

        if (n1 != n2 ||
            !nearlyEqual(x1, x2) ||
            !nearlyEqual(y1, y2) ||
            !nearlyEqual(s1, s2)) {

            cout << "Mismatch at line " << lineNumber << ":\n";
            cout << "File1: " << line1 << "\n";
            cout << "File2: " << line2 << "\n";
            allMatch = false;
        }

        lineNumber++;
    }

    if (allMatch)
        cout << "Files match.\n";
    else
        cout << "Files differ.\n";

    return 0;
}