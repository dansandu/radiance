#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

using dansandu::journey::Level;

TEST_CLASS(MultipleTestClassOptionsTest, .numberOfRuns = 3, .loggingLevelFailure = Level::error)
{
public:
    TEST_METHOD(test_method_passes_when_warnings_are_logged)
    {
        LOG_WARNING("Okay to log warnings");
    }

    TEST_METHOD(test_method_fails_when_errors_are_logged)
    {
        LOG_ERROR("Not okay to log errors");
    }
};
