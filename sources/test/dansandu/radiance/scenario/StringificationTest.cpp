#include "dansandu/radiance/radiance.hpp"

#include <string>

namespace
{

struct ToStringType
{
    std::string toString() const
    {
        return "ToStringType";
    }
};

bool operator==(const ToStringType& left, const ToStringType& right)
{
    return left.toString() == right.toString();
}

}

TEST_CLASS(StringificationTest)
{
public:
    TEST_METHOD(test_to_string_method)
    {
        REQUIRE(ToStringType() == ToStringType());
    }
};
