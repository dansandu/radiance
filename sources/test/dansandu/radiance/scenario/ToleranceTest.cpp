#include "dansandu/radiance/radiance.hpp"

using dansandu::radiance::Tolerance;

TEST_CLASS(ToleranceTest)
{
public:
    TEST_METHOD(tolerance_success)
    {
        REQUIRE(0.1 == Tolerance(0.1));

        REQUIRE(1000.0 == Tolerance(1001.0, 1.0e-3));

        REQUIRE(Tolerance(0.0005, 0.0, 0.001) == 0.0001);

        // Neither the relative (0.5005) nor the absolute (0.5) allowance alone covers the difference of 1.
        REQUIRE(1000.0 == Tolerance(1001.0, 0.0005, 0.5));

        REQUIRE(1000.0 != Tolerance(1100.0, 0.01));

        REQUIRE(Tolerance(0.01, 0.0, 0.001) != 0.0001);
    }

    TEST_METHOD(tolerance_failure)
    {
        REQUIRE(0.0001 == Tolerance(0.01, 0.01, 0.001));
    }
};
