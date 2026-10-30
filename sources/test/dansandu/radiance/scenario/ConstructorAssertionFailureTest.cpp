#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(ConstructorAssertionFailureTest)
{
public:
    ConstructorAssertionFailureTest()
    {
        REQUIRE(false);
    }

    TEST_METHOD(test_method_should_not_run_after_a_failed_assertion_in_constructor)
    {
        LOG_ERROR("test method should not run after a failed assertion in constructor");
    }
};
