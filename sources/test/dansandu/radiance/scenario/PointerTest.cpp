#include "dansandu/radiance/radiance.hpp"

TEST_CLASS(PointerTest)
{
public:
    TEST_METHOD(pointer_representation)
    {
        const auto myVoidPointer = reinterpret_cast<const void*>(1234567);

        REQUIRE(myVoidPointer != nullptr);

        REQUIRE(nullptr == myVoidPointer);
    }
};
