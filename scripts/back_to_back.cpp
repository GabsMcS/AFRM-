// back_to_back.cpp - runs v1.0.0 and v2.0.0 on the same random flights.
// The calculations must match. Every v2 SAFE or MARGINAL must be a v1 SAFE and
// every v2 RESERVE BREACH or INSUFFICIENT a v1 WARNING, apart from flights
// within 0.005 kg of the reserve, where v2 deliberately rounds.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
namespace v1 {
#include AFRM_V1_HEADER
}
#undef AFRM_H
#include "../AFRM/afrm.h"
#include <cstdio>
#include <random>

int main()
{
    std::mt19937_64 gen(20261104);
    std::uniform_real_distribution<double> fuel(0.0, MAX_FUEL_KG), dist(1.0, MAX_DISTANCE_KM),
        burn(0.5, MAX_BURN_RATE_KG_PER_KM), res(0.0, 20000.0);
    const long n = 2000000;
    long calcDiff = 0, mapped = 0, rounded = 0, unexplained = 0;
    long counts[5] = {0, 0, 0, 0, 0};
    for (long i = 0; i < n; ++i)
    {
        double d = dist(gen), b = burn(gen), r = res(gen), f = fuel(gen);
        if (i % 2 == 0) f = std::min(MAX_FUEL_KG, d * b + r * 1.02);   // half the flights close to a decision point
        const FlightScenario s{"X", f, d, b, r};
        const v1::FlightScenario o{"X", f, d, b, r};
        const FuelAssessment a = assessFlight(s);
        const double q = v1::calculateFuelRequired(o.distanceKm, o.burnRateKgPerKm);
        const double rem = v1::calculateFuelRemaining(o.initialFuelKg, q);
        const double range = v1::calculateMaxRange(o.initialFuelKg, o.reserveFuelKg, o.burnRateKgPerKm);
        const bool safeV1 = v1::isFuelSafe(rem, o.reserveFuelKg);
        if (q != a.fuelRequiredKg || rem != a.fuelRemainingKg || (std::max)(0.0, range) != a.maxRangeKm) ++calcDiff;
        ++counts[static_cast<int>(a.status)];
        const bool safeV2 = a.status == FuelStatus::Safe || a.status == FuelStatus::Marginal;
        if (safeV1 == safeV2) ++mapped;
        else if (std::fabs(rem - r) <= 0.005 + 1e-9) ++rounded;
        else ++unexplained;
    }
    std::printf("flights=%ld calc_differences=%ld consistent=%ld rounded_at_boundary=%ld unexplained=%ld\n",
                n, calcDiff, mapped, rounded, unexplained);
    std::printf("v2 status counts: SAFE=%ld MARGINAL=%ld RESERVE_BREACH=%ld INSUFFICIENT=%ld INVALID=%ld\n",
                counts[1], counts[2], counts[3], counts[4], counts[0]);
    return (calcDiff || unexplained) ? 1 : 0;
}
