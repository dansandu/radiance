#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/radiance.hpp"

using dansandu::radiance::exception::AssertionFailureException;

TEST_CLASS(CaughtAssertionFailureTest)
{
public:
    TEST_METHOD(test_method_should_still_fail_if_assertion_exception_is_caught)
    {
        try
        {
            REQUIRE(false);
        }
        catch (const AssertionFailureException&)
        {
        }
    }
};
