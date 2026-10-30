#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/radiance.hpp"

using dansandu::radiance::exception::AssertionFailureException;

TEST_CLASS(CaughtCleanUpAssertionFailureTest)
{
public:
    void cleanUp() override
    {
        try
        {
            REQUIRE(false);
        }
        catch (const AssertionFailureException&)
        {
        }
    }

    TEST_METHOD(cleanup_should_still_fail_if_the_assertion_exception_is_caught)
    {
    }
};
