// Tiny test harness for the simulation core. Plain C++, no Unreal, no libraries.
//
// Write a test like this, in any .cpp file in this folder:
//
//     #include "SimTest.h"
//
//     SIM_TEST(Clock_StartsAtZero)
//     {
//         FSimClock Clock;
//         SIM_CHECK(Clock.GetStepCount() == 0);
//     }
//
// Every test in the folder is found and run by run-tests.ps1.

#pragma once

namespace SimTest
{
	using FTestFunction = void (*)();

	// Adds a test to the list. Called by SIM_TEST before main() starts.
	struct FRegistrar
	{
		FRegistrar(const char* Name, FTestFunction Function);
	};

	// Records a failed check in the test that is running now.
	void ReportFailure(const char* File, int Line, const char* Expression);
}

#define SIM_TEST(Name) \
	static void Name(); \
	static const SimTest::FRegistrar Name##_Registrar(#Name, &Name); \
	static void Name()

// A failed check is recorded and the test keeps going, so one run shows every failure.
#define SIM_CHECK(Expression) \
	do \
	{ \
		if (!(Expression)) \
		{ \
			SimTest::ReportFailure(__FILE__, __LINE__, #Expression); \
		} \
	} while (false)
