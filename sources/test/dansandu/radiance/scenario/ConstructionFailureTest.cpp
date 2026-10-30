#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

#include <stdexcept>

TEST_CLASS(ConstructionFailureTest)
{
public:
    ConstructionFailureTest()
    {
        throw std::runtime_error{"construction failed"};
    }

    void setUp() override
    {
        LOG_ERROR("setUp should not run after a failed construction");
    }

    TEST_METHOD(test_method_should_not_run_after_a_failed_construction)
    {
        LOG_ERROR("test method should not run after a failed construction");
    }
};
