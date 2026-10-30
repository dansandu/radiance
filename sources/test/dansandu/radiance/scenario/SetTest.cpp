#include "dansandu/radiance/radiance.hpp"

#include <set>

TEST_CLASS(SetTest)
{
public:
    TEST_METHOD(set_representation)
    {
        const auto someIntegersSet = std::set<int>{{1, 2, 3, 4}};

        const auto anotherIntegersSet = std::set<int>{{3, 4, 5}};

        REQUIRE(anotherIntegersSet != someIntegersSet);

        REQUIRE(someIntegersSet == anotherIntegersSet);
    }
};
