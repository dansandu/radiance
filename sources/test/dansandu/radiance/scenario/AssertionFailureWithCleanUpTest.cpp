#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(AssertionFailureWithCleanUpTest)
{
public:
    AssertionFailureWithCleanUpTest() : cleanedUp_{false}
    {
    }

    ~AssertionFailureWithCleanUpTest() noexcept
    {
        if (!cleanedUp_)
        {
            LOG_ERROR("cleanUp did not run after a failed test method");
        }
    }

    void cleanUp() override
    {
        cleanedUp_ = true;
    }

    TEST_METHOD(cleanup_should_run_after_a_failed_test_method)
    {
        REQUIRE(false);
    }

private:
    bool cleanedUp_;
};
