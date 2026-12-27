// Runs every SIM_TEST in this folder. See SimTest.h.

#include "SimTest.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
	struct FTestCase
	{
		const char* Name;
		SimTest::FTestFunction Function;
	};

	// Function-local so it exists before any FRegistrar runs.
	std::vector<FTestCase>& GetTests()
	{
		static std::vector<FTestCase> Tests;
		return Tests;
	}

	int FailuresInCurrentTest = 0;
}

SimTest::FRegistrar::FRegistrar(const char* Name, FTestFunction Function)
{
	GetTests().push_back({Name, Function});
}

void SimTest::ReportFailure(const char* File, int Line, const char* Expression)
{
	++FailuresInCurrentTest;
	std::printf("    check failed: %s\n      at %s(%d)\n", Expression, File, Line);
}

int main()
{
	std::vector<FTestCase>& Tests = GetTests();

	// Sorted by name so the order is the same on every run.
	std::sort(Tests.begin(), Tests.end(), [](const FTestCase& A, const FTestCase& B)
	{
		return std::strcmp(A.Name, B.Name) < 0;
	});

	int FailedTests = 0;
	for (const FTestCase& Test : Tests)
	{
		FailuresInCurrentTest = 0;
		Test.Function();
		if (FailuresInCurrentTest == 0)
		{
			std::printf("PASS  %s\n", Test.Name);
		}
		else
		{
			std::printf("FAIL  %s\n", Test.Name);
			++FailedTests;
		}
	}

	std::printf("\nSimCore tests: %d run, %d failed\n", static_cast<int>(Tests.size()), FailedTests);
	std::printf(FailedTests == 0 ? "Result: Succeeded\n" : "Result: Failed\n");
	return FailedTests == 0 ? 0 : 1;
}
