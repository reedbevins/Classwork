#include <iostream>
#include <chrono>
#include <cstdio>
int main()
{

	std::chrono::steady_clock::time_point beginTotal = std::chrono::steady_clock::now();

	const int startLoop = 0;
	const int endLoop = 10000;

	int x = 17;
	int a, b, c;
	int sum;
	for (a = 0; a < 1; a++) // Caution: “sum” overflow if range is too large?
	{
		printf("New a value\n");
		for (b = startLoop; b < endLoop; b++) // Caution: “sum” overflow if range is too large?
		{
			for (c = startLoop; c < endLoop; c++) // c should be full range
			{
				sum = a * (17 * 17) + b * (17) + c; // find ax^2 + bx + c = 0
				if (sum == 0)
					printf(" Found: 0 sum for a=%d b=%d c=%d\n", a, b, c);
			}
		}
	}

	double numLoop = endLoop - startLoop;
	double amountOfLoops = numLoop * numLoop * numLoop;

	std::chrono::steady_clock::time_point endTotal = std::chrono::steady_clock::now();
	printf("\n\n Exiting: Total Time = %I64d mSec", std::chrono::duration_cast<std::chrono::milliseconds> (endTotal - beginTotal));

	return 0;
}