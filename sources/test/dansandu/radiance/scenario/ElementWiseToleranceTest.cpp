#include "dansandu/radiance/radiance.hpp"

#include <cmath>
#include <string>

using dansandu::radiance::Tolerance;
using dansandu::radiance::representation::represent;

namespace
{

// Mimics a matrix: it's ordered element-wise, so a relation holds only if it holds for every pair of corresponding
// elements.
struct Pair
{
    std::string toString() const
    {
        return "Pair(" + represent(first) + ", " + represent(second) + ")";
    }

    double first;
    double second;
};

Pair operator-(const Pair& left, const Pair& right)
{
    return Pair{left.first - right.first, left.second - right.second};
}

Pair operator+(const double scalar, const Pair& pair)
{
    return Pair{scalar + pair.first, scalar + pair.second};
}

Pair operator*(const double scalar, const Pair& pair)
{
    return Pair{scalar * pair.first, scalar * pair.second};
}

bool operator<=(const Pair& left, const Pair& right)
{
    return left.first <= right.first && left.second <= right.second;
}

[[maybe_unused]] bool operator>(const Pair& left, const Pair& right)
{
    return left.first > right.first && left.second > right.second;
}

Pair abs(const Pair& pair)
{
    using std::abs;
    return Pair{abs(pair.first), abs(pair.second)};
}

}

TEST_CLASS(ElementWiseToleranceTest)
{
public:
    TEST_METHOD(single_element_outside_tolerance)
    {
        REQUIRE(Pair{1.0, 2.0} != Tolerance(Pair{1.0, 2.1}));

        REQUIRE(Tolerance(Pair{1.0, 2.1}) != Pair{1.0, 2.0});
    }

    TEST_METHOD(elements_within_tolerance_are_not_different)
    {
        REQUIRE(Pair{1.0, 2.0} != Tolerance(Pair{1.0, 2.000001}));
    }
};
