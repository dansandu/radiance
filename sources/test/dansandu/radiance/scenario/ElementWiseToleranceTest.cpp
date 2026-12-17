#include "dansandu/radiance/radiance.hpp"

#include <cmath>
#include <string>

using dansandu::radiance::Tolerance;
using dansandu::radiance::representation::represent;

namespace
{

// Mimics a matrix: it only combines with scalars of its own element type, deduced from both operands, and it's ordered
// element-wise, so a relation holds only if it holds for every pair of corresponding elements.
template<typename T>
struct Pair
{
    using value_type = T;

    std::string toString() const
    {
        return "Pair(" + represent(first) + ", " + represent(second) + ")";
    }

    T first;
    T second;
};

template<typename T>
Pair<T> operator-(const Pair<T>& left, const Pair<T>& right)
{
    return Pair<T>{left.first - right.first, left.second - right.second};
}

template<typename T>
Pair<T> operator+(const T& scalar, const Pair<T>& pair)
{
    return Pair<T>{scalar + pair.first, scalar + pair.second};
}

template<typename T>
Pair<T> operator*(const T& scalar, const Pair<T>& pair)
{
    return Pair<T>{scalar * pair.first, scalar * pair.second};
}

template<typename T>
bool operator<=(const Pair<T>& left, const Pair<T>& right)
{
    return left.first <= right.first && left.second <= right.second;
}

template<typename T>
Pair<T> abs(const Pair<T>& pair)
{
    using std::abs;
    return Pair<T>{abs(pair.first), abs(pair.second)};
}

}

TEST_CLASS(ElementWiseToleranceTest)
{
public:
    TEST_METHOD(float_elements_within_tolerance)
    {
        REQUIRE(Pair<float>{1.0f, 2.0f} == Tolerance(Pair<float>{1.0f, 2.000001f}));

        REQUIRE(Tolerance(Pair<float>{100.0f, -200.0f}, 0.01) == Pair<float>{101.0f, -198.0f});
    }

    TEST_METHOD(float_elements_outside_tolerance)
    {
        REQUIRE(Pair<float>{1.0f, 2.0f} == Tolerance(Pair<float>{1.0f, 2.1f}));
    }
};
