#include "dansandu/radiance/radiance.hpp"

namespace
{

auto counter = 0;

}

TEST_CLASS(MultipleRunsTest, .numberOfRuns = 4)
{
public:
    TEST_METHOD(unstable_test_method_fails_on_the_third_run)
    {
        ++counter;

        REQUIRE(counter != 3);
    }
};
