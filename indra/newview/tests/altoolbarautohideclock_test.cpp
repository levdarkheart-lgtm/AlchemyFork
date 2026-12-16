/** PPD852: actual toolbar animation clock under coalesced idle/draw cadence. */
#include "../altoolbarautohideclock.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
constexpr double half_life = .03;
unsigned checks = 0, failures = 0;
void check(bool value, const char* message)
{
    ++checks;
    if (!value) { ++failures; std::cerr << "FAILED: " << message << '\n'; }
}
void near(double actual, double expected, const char* message)
{
    check(std::isfinite(actual) && std::abs(actual - expected) < 1.e-6, message);
}
double toward(double value, double target, float alpha)
{
    return value + (target - value) * alpha;
}

void cadence()
{
    ALToolbarAutoHideClock ordinary, coalesced;
    near(ordinary.advance(10., half_life), 0., "first ordinary sample only establishes its anchor");
    near(coalesced.advance(10., half_life), 0., "first coalesced sample only establishes its anchor");
    double ordinary_visible = 0., coalesced_visible = 0., legacy_visible = 0.;
    // Real UI draws every 4 ms versus every 80 ms. In between, the ordinary
    // input/network loop can keep resetting the shared idle interpolant. The
    // toolbar clock is not sampled by those service-only ticks.
    const double legacy_idle_alpha = 1. - std::exp2(-.004 / half_life);
    for (unsigned tick = 1; tick <= 60; ++tick)
    {
        const double now = 10. + tick * .004;
        ordinary_visible = toward(ordinary_visible, 1., ordinary.advance(now, half_life));
        if (tick % 20 == 0)
        {
            coalesced_visible = toward(coalesced_visible, 1., coalesced.advance(now, half_life));
            legacy_visible = toward(legacy_visible, 1., static_cast<float>(legacy_idle_alpha));
            near(coalesced_visible, ordinary_visible, "coalescing does not discard elapsed reveal time");
        }
    }
    near(coalesced_visible, 1. - std::exp2(-.240 / half_life), "reveal follows the existing wall-time half-life curve");
    check(legacy_visible < .3 && coalesced_visible > .99, "latest-idle-only negative control reproduces the lost-time slowdown");

    // Retraction must use the same elapsed-time semantics, without changing
    // the caller's independent hover/linger decision or the target thickness.
    ordinary_visible = coalesced_visible = 48.;
    for (unsigned tick = 61; tick <= 120; ++tick)
    {
        const double now = 10. + tick * .004;
        ordinary_visible = toward(ordinary_visible, 0., ordinary.advance(now, half_life));
        if (tick % 20 == 0)
        {
            coalesced_visible = toward(coalesced_visible, 0., coalesced.advance(now, half_life));
            near(coalesced_visible, ordinary_visible, "coalescing does not discard elapsed retraction time");
        }
    }
    near(coalesced_visible, 48. * std::exp2(-.240 / half_life), "retraction keeps the same thickness and curve");
}

void independent_edges_and_overrides()
{
    ALToolbarAutoHideClock left, bottom;
    left.advance(1., half_life); bottom.advance(1., half_life);
    near(left.advance(1.03, half_life), .5, "30 ms is one half-life");
    near(bottom.advance(1.09, half_life), .875, "another edge owns its full independent interval");
    near(left.advance(1.06, half_life), .5, "updating the bottom edge does not reset the left edge");

    // updateAutoHide samples the clock before its forced/disabled/hidden
    // early-return paths. Re-enabling animation cannot reuse the whole time
    // spent in an override as one spurious initial animation interval.
    ALToolbarAutoHideClock edge;
    edge.advance(20., half_life);
    edge.advance(21., half_life); // override active; caller sets geometry directly
    near(edge.advance(21.03, half_life), .5, "visibility override keeps the next interval fresh");
    edge.reset(); // toolbar/panel unavailable
    near(edge.advance(50., half_life), 0., "an unavailable edge does not retain stale elapsed time");
    near(edge.advance(50.03, half_life), .5, "an edge resumes its normal curve after reattachment");
}

void invalid_clock()
{
    ALToolbarAutoHideClock edge;
    near(edge.advance(0., half_life), 0., "uptime zero is a valid initial anchor");
    near(edge.advance(.03, half_life), .5, "the zero anchor does not lose its first interval");
    near(edge.advance(.03, half_life), 0., "repeated time does not advance animation twice");
    near(edge.advance(.02, half_life), 0., "backward time resets the anchor without negative progress");
    near(edge.advance(.05, half_life), .5, "clock regression recovers at its new anchor");
    for (double bad : {-1., std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        near(edge.advance(bad, half_life), 0., "invalid clock sample does not create animation time");
        near(edge.advance(1., half_life), 0., "the first sample after invalid time establishes an anchor");
        near(edge.advance(1.03, half_life), .5, "valid timing resumes after an invalid clock sample");
    }
    edge.reset(); edge.advance(1., half_life);
    near(edge.advance(100., half_life), 1., "a real long interval reaches the target without a fake delta cap");
}
}

int main()
{
    cadence(); independent_edges_and_overrides(); invalid_clock();
    std::cout << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
