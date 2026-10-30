#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(ForcedInvocationWithoutTestMethodsTest, .numberOfRuns = 0)
{
public:
    void setUp() override
    {
        throw std::logic_error{"test class should not run if it has no test methods even if forced"};
    }
};
