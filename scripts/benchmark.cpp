// benchmark.cpp - times one flight assessment in a Release (-O2) build.
#include "../AFRM/afrm.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <vector>

int main()
{
    const int n = 20000000;
    std::vector<double> runs;
    volatile double sink = 0.0;
    for (int r = 0; r < 7; ++r)
    {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < n; ++i)
        {
            const FlightScenario s{"", 3000.0 + (i % 3000), 1200.0, 3.0, 1000.0};
#ifdef AFRM_V2
            const FuelAssessment a = assessFlight(s);
            sink = sink + static_cast<double>(a.status);
#else
            const double required = calculateFuelRequired(s.distanceKm, s.burnRateKgPerKm);
            const double remaining = calculateFuelRemaining(s.initialFuelKg, required);
            const double range = calculateMaxRange(s.initialFuelKg, s.reserveFuelKg, s.burnRateKgPerKm);
            sink = sink + (validateScenario(s).empty() && isFuelSafe(remaining, s.reserveFuelKg) ? range : 0.0);
#endif
        }
        const std::chrono::duration<double, std::nano> dt = std::chrono::steady_clock::now() - t0;
        runs.push_back(dt.count() / n);
    }
    std::sort(runs.begin(), runs.end());
    std::printf("median %.1f ns per assessment (min %.1f, max %.1f, %d runs of %d)\n",
                runs[runs.size() / 2], runs.front(), runs.back(), static_cast<int>(runs.size()), n);

    // Cost of formatting one scenario's eight output lines, for comparison
    const int m = 200000;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < m; ++i)
    {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2);
        for (int line = 0; line < 8; ++line)
            out << "Fuel Remaining: " << 1400.0 + i << " kg\n";
        sink = sink + static_cast<double>(out.tellp());
    }
    const std::chrono::duration<double, std::nano> dt = std::chrono::steady_clock::now() - t0;
    std::printf("%.0f ns to format one scenario's output\n", dt.count() / m);
}
