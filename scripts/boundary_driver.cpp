// boundary_driver.cpp - reads scenarios from stdin (initial distance burn reserve)
// and prints MET or BELOW for the reserve criterion. Used by boundary_oracle.py.
#include "../AFRM/afrm.h"
#include <cstdio>
#include <cstdlib>

static bool reserveMet(const FlightScenario& s)
{
#ifdef AFRM_V2
    const FuelStatus status = assessFlight(s).status;
    return status == FuelStatus::Safe || status == FuelStatus::Marginal;
#else
    return isFuelSafe(calculateFuelRemaining(s.initialFuelKg,
                      calculateFuelRequired(s.distanceKm, s.burnRateKgPerKm)), s.reserveFuelKg);
#endif
}

int main()
{
    char a[64], b[64], c[64], d[64];
    while (std::scanf("%63s %63s %63s %63s", a, b, c, d) == 4)
    {
        const FlightScenario s{"X", std::strtod(a, nullptr), std::strtod(b, nullptr),
                               std::strtod(c, nullptr), std::strtod(d, nullptr)};
        std::puts(reserveMet(s) ? "MET" : "BELOW");
    }
}
