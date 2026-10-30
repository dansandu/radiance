#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(LoggingFailureTest, .logLimit = 4)
{
public:
    TEST_METHOD(all_logs_are_printed_below_the_limit)
    {
        LOG_WARNING("first warning");

        LOG_ERROR("first error");
    }

    TEST_METHOD(logs_below_the_limit_are_not_printed)
    {
        for (auto index = 1; index <= 6; ++index)
        {
            LOG_ERROR("error number ", index);
        }
    }
};
