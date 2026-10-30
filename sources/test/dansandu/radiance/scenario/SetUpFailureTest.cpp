#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

#include <stdexcept>

TEST_CLASS(SetUpFailureTest)
{
public:
    void setUp() override
    {
        throw std::runtime_error{"setup failed"};
    }

    void cleanUp() override
    {
        LOG_INFO("cleanUp should run after a failed setUp");
    }

    TEST_METHOD(test_method_should_not_run_after_a_failed_setup)
    {
        LOG_ERROR("test method should not run after a failed setUp");
    }
};
