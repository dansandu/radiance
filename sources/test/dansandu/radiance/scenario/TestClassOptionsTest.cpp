#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

using dansandu::journey::Level;

TEST_CLASS(TestClassOptionsTest, .numberOfRuns = 3, .loggingLevelFailure = Level::error)
{
public:
    TEST_METHOD(test_method_1)
    {
        LOG_WARNING("Okay to log warnings");
    }

    TEST_METHOD(test_method_2)
    {
        LOG_ERROR("Not okay to log errors");
    }
};
