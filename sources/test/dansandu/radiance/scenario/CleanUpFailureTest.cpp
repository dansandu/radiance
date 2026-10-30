#include "dansandu/radiance/radiance.hpp"

#include <stdexcept>

TEST_CLASS(CleanUpFailureTest)
{
public:
    void cleanUp() override
    {
        throw std::runtime_error{"cleanup failed"};
    }

    TEST_METHOD(cleanup_should_run_after_successful_test_method)
    {
    }

    TEST_METHOD(cleanup_should_run_after_failed_test_method)
    {
        throw std::domain_error{"method failed"};
    }
};
