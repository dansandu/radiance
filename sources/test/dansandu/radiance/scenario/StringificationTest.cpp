#include "dansandu/radiance/radiance.hpp"

#include <string>

namespace
{

struct CustomType
{
    std::string toString() const
    {
        return "CustomType::toString()";
    }
};

bool operator==(const CustomType& left, const CustomType& right)
{
    return left.toString() == right.toString();
}

}

TEST_CLASS(StringificationTest)
{
public:
    TEST_METHOD(to_string_method_is_used_to_represent_custom_type)
    {
        REQUIRE(CustomType() == CustomType());
    }
};
