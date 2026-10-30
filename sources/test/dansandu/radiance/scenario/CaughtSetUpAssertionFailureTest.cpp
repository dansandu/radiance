#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/radiance.hpp"

using dansandu::radiance::exception::AssertionFailureException;

TEST_CLASS(CaughtSetUpAssertionFailureTest)
{
public:
    void setUp() override
    {
        try
        {
            REQUIRE(false);
        }
        catch (const AssertionFailureException&)
        {
        }
    }

    void cleanUp() override
    {
        LOG_INFO("cleanUp runs after a failed setUp");
    }

    TEST_METHOD(test_method_should_not_run_after_caught_setup_assertion)
    {
        LOG_ERROR("test method shouldn't run after a failed setUp");
    }
};
