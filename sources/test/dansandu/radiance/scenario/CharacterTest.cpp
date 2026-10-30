#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(CharacterTest)
{
public:
    TEST_METHOD(character_representation)
    {
        REQUIRE('a' == 'a');

        REQUIRE('\t' != '\n');
    }
};
