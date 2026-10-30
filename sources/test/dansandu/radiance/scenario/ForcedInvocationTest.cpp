#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(ForcedInvocationTest, .numberOfRuns = 0)
{
public:
    TEST_METHOD(test_method_should_still_run_if_invocation_is_forced)
    {
        REQUIRE(false);
    }
};
