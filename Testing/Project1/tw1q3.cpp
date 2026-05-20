
#include <iostream>
#include <cstdlib>

int main() {
	double pi;
	double radius;
	double area;
	
	pi = 3.14;
	radius = 7;
	area = pi * radius * radius;
	printf("Area = %f\n", area);

	//// 1. Did not compile because == on pi
	//// 2. Above
	//// 3. pi never gets initialized, compiler stopped
	//// 4. cant calcuate area


}