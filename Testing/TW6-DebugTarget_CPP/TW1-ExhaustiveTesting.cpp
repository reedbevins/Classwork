// TW1-ExhaustiveTesting.cpp : This file contains the 'main' function. Program execution begins and ends there.
//  CPSC 5210    Brian Daugherty, MSE   Seattle University

#include <iostream>
#include <cstdio>
#include <chrono>

int main()
{

	printf("Solve ax^2 + bx + c = 0   given x=17\n\n");

	int printEveryNloops_a = 1;
	int printEveryNloops_b = 10000;


	std::chrono::steady_clock::time_point beginTotal = std::chrono::steady_clock::now();
	std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();  // begin for a
	std::chrono::steady_clock::time_point begin_b = std::chrono::steady_clock::now();
	std::chrono::steady_clock::time_point end   = std::chrono::steady_clock::now();  // end for a
	std::chrono::steady_clock::time_point end_b = std::chrono::steady_clock::now();

	int x = 17;
	int a, b, c;
	int sum;
	for (a = -1000000; a < 1000000; a++)                // will overflow sum if MIN_INT to MAX_INT  (SHRT_MIN SHRT_MAX ?)    subset -4914 to +4914
	{
		if (a % printEveryNloops_a == 0)
		{
			// every Nth loop
		    printf("  New value   a = %d    printing every %d values of a\n", a, printEveryNloops_a);
			printf("  Total Elapsed time = %I64d mSec", std::chrono::duration_cast<std::chrono::milliseconds> (end - beginTotal).count());
			printf("  Time since last new a value = %I64d mSec\n", std::chrono::duration_cast<std::chrono::milliseconds> (end - begin).count());
			begin = std::chrono::steady_clock::now();
		}
		for (b = -1000000; b < 1000000; b++)            // -17 to +4914
		{
			if (b % printEveryNloops_b == 0)
			{
				// every Nth loop
				printf("  New value   b = %d    printing every %d values of b\n", b, printEveryNloops_b);
				printf("  Total Elapsed time = %I64d mSec", std::chrono::duration_cast<std::chrono::milliseconds> (end_b - beginTotal).count());
				printf("  Time since last new b value = %I64d mSec\n", std::chrono::duration_cast<std::chrono::milliseconds> (end_b - begin_b).count());
				begin_b = std::chrono::steady_clock::now();
			}

			for (c = 0; c < 100000; c++)        // INT_MIN -2 billion-ish  to   +2 billion
			{
				sum = a * (17 * 17) + b * (17) + c;
				if (sum == 0)
				{
					printf("      Found: sum 0 for a=%d  b=%d  c=%d    =========================================================\n", a, b, c);					
				}
			} // end - for c
			end_b = std::chrono::steady_clock::now();
		} // end - for b
	    end = std::chrono::steady_clock::now();
	} // end - for a

	end = std::chrono::steady_clock::now();
	printf("\n\n  Exiting: Total program elapsed time = %I64d mSec", std::chrono::duration_cast<std::chrono::milliseconds> (end - beginTotal).count());
	return 0;
    
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
