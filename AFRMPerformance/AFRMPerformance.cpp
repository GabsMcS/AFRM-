// AFRMPe// AFRMPerformance.cpp - performance tests for the AFRM prototype
// Measures the non-functional requirements in test plan document:
//   NFR-01 execution time per assessment   (target: under 1 microsecond)
//   NFR-02 response time for all scenarios (target: under 100 ms)
//   NFR-03 calculation throughput          (target: over 1 million per second)
//   NFR-05 determinism                     (target: identical results every run)

#include "../AFRM/afrm.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
	using Clock = std::chrono::steady_clock;

	// Same scenarios as the console application (TC01-TC06, plus TC07 in v2.0.0)
	const std::vector<FlightScenario> scenarios = {
		{"TC01", 5000.0,  1200.0, 3.0, 1000.0},
		{"TC02", 4000.0,  1200.0, 3.0, 1000.0},
		{"TC03", 4600.0,  1200.0, 3.0, 1000.0},
		{"TC04", 3000.0,  1200.0, 3.0, 1000.0},
		{"TC05", 5000.0,  1200.0, 0.0, 1000.0},
		{"TC06", 5000.0, -1200.0, 3.0, 1000.0},
		{"TC07", 4700.0,  1200.0, 3.0, 1000.0}
	};

	// One complete assessment: validate, calculate and classify.
	// Returns the status as text so both versions can be compared.
	template <typename Scenario>
	std::string assessOne(const Scenario& s)
	{
		if constexpr (requires { assessFlight(s); })
		{
			// v2.0.0: graded status
			return statusText(assessFlight(s).status);
		}
		else
		{
			// v1.0.0: SAFE or WARNING
			if (!validateScenario(s).empty())
				return "INVALID INPUT";
			const double required = calculateFuelRequired(s.distanceKm, s.burnRateKgPerKm);
			const double remaining = calculateFuelRemaining(s.initialFuelKg, required);
			const double range = calculateMaxRange(s.initialFuelKg, s.reserveFuelKg, s.burnRateKgPerKm);
			(void)range;
			return isFuelSafe(remaining, s.reserveFuelKg) ? "SAFE" : "WARNING";
		}
	}

	double median(std::vector<double> values)
	{
		std::sort(values.begin(), values.end());
		return values[values.size() / 2];
	}

	void result(const std::string& id, const std::string& measure, double value,
		const std::string& unit, const std::string& target, bool pass)
	{
		std::cout << std::left << std::setw(8) << id << std::setw(34) << measure
			<< std::right << std::setw(14) << std::fixed << std::setprecision(1) << value
			<< " " << std::left << std::setw(12) << unit << std::setw(22) << target
			<< (pass ? "PASS" : "FAIL") << "\n";
	}
}

int main()
{
	const int assessments = 2000000;   // per run
	const int runs = 7;                // the median of 7 runs is reported
	std::uint64_t checksum = 0;        // stops the compiler removing the work

	// NFR-01 and NFR-03: time many assessments, varying the fuel each time
	std::vector<double> nsPerAssessment;
	for (int r = 0; r < runs; ++r)
	{
		const auto start = Clock::now();
		for (int i = 0; i < assessments; ++i)
		{
			const FlightScenario s{ "P", 3000.0 + (i % 3000), 1200.0, 3.0, 1000.0 };
			checksum += assessOne(s).size();
		}
		const std::chrono::duration<double, std::nano> elapsed = Clock::now() - start;
		nsPerAssessment.push_back(elapsed.count() / assessments);
	}
	const double executionNs = median(nsPerAssessment);
	const double throughput = 1e9 / executionNs;

	// NFR-02: assess and format every scenario, as the application does
	std::vector<double> responseMs;
	for (int r = 0; r < 101; ++r)
	{
		const auto start = Clock::now();
		std::ostringstream out;
		out << std::fixed << std::setprecision(2);
		for (const FlightScenario& s : scenarios)
			out << s.id << ": " << s.initialFuelKg << " kg, " << assessOne(s) << "\n";
		checksum += out.str().size();
		const std::chrono::duration<double, std::milli> elapsed = Clock::now() - start;
		responseMs.push_back(elapsed.count());
	}
	const double responseTimeMs = median(responseMs);

	// NFR-05: the same inputs must always give the same results
	std::string first, repeat;
	for (const FlightScenario& s : scenarios) first += assessOne(s) + ";";
	bool deterministic = true;
	for (int r = 0; r < 1000; ++r)
	{
		repeat.clear();
		for (const FlightScenario& s : scenarios) repeat += assessOne(s) + ";";
		deterministic = deterministic && (repeat == first);
	}

	std::cout << "AFRM performance tests (Release build recommended)\n";
	std::cout << "Statuses: " << first << "\n\n";
	std::cout << std::left << std::setw(8) << "ID" << std::setw(34) << "Measure"
		<< std::right << std::setw(14) << "Result" << " " << std::left << std::setw(12) << "Unit"
		<< std::setw(22) << "Target" << "Outcome\n";
	std::cout << std::string(96, '-') << "\n";
	result("NFR-01", "Execution time per assessment", executionNs, "ns", "Under 1,000 ns", executionNs < 1000.0);
	result("NFR-02", "Response time, all scenarios", responseTimeMs * 1000.0, "us", "Under 100,000 us", responseTimeMs < 100.0);
	result("NFR-03", "Calculation throughput", throughput / 1e6, "million/s", "Over 1 million/s", throughput > 1e6);
	std::cout << std::left << std::setw(8) << "NFR-05" << std::setw(34) << "Identical results in 1,000 runs"
		<< std::right << std::setw(14) << (deterministic ? "Yes" : "No") << " " << std::left
		<< std::setw(12) << "" << std::setw(22) << "Yes" << (deterministic ? "PASS" : "FAIL") << "\n";
	std::cout << "\n(" << runs << " runs of " << assessments << " assessments; checksum " << checksum << ")\n";
	return 0;
}