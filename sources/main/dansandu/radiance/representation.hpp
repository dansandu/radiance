#pragma once

#include "dansandu/journey/utility.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/library_export.hpp"
#include "dansandu/radiance/utility.hpp"

#include <array>
#include <concepts>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace dansandu::radiance::representation
{

DANSANDU_RADIANCE_EXPORT std::wstring represent(std::nullptr_t);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const bool value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const void* const value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const char* const value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const wchar_t* const value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const char value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const unsigned char value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const wchar_t value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const int value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const unsigned int value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const unsigned long value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const unsigned long long value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const float value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const double value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const std::string& value);

DANSANDU_RADIANCE_EXPORT std::wstring represent(const std::wstring& value);

template<typename T>
std::wstring represent(const T* const value);

template<typename T>
std::wstring represent(const Tolerance<T>& tolerance);

template<typename K, typename V>
std::wstring represent(const std::map<K, V>& map);

template<typename T>
std::wstring represent(const std::set<T>& set);

template<typename T>
std::wstring represent(const std::vector<T>& vector);

template<typename T>
std::wstring represent(const T& value);

template<typename T>
std::wstring represent(const T* const value)
{
    return represent(static_cast<const void* const>(value));
}

template<typename T>
std::wstring represent(const Tolerance<T>& tolerance)
{
    auto stream = std::wostringstream{};

    stream << L"Tolerance(" << represent(tolerance.target) << L", relative=" << tolerance.relative << L", absolute="
           << tolerance.absolute << L")";

    return stream.str();
}

template<typename K, typename V>
std::wstring represent(const std::map<K, V>& map)
{
    auto elements = std::vector<std::wstring>{};

    for (const auto& entry : map)
    {
        elements.push_back(represent(entry.first) + L": " + represent(entry.second));
    }

    return L"{" + dansandu::radiance::utility::join(elements) + L"}";
}

template<typename T>
std::wstring represent(const std::set<T>& set)
{
    auto elements = std::vector<std::wstring>{};

    for (const auto& element : set)
    {
        elements.push_back(represent(element));
    }

    return L"{" + dansandu::radiance::utility::join(elements) + L"}";
}

template<typename T>
std::wstring represent(const std::vector<T>& vector)
{
    auto elements = std::vector<std::wstring>{};

    for (const auto& element : vector)
    {
        elements.push_back(represent(element));
    }

    return L"[" + dansandu::radiance::utility::join(elements) + L"]";
}

template<typename T, size_t N>
std::wstring represent(const std::array<T, N>& array)
{
    auto elements = std::vector<std::wstring>{};

    for (const auto& element : array)
    {
        elements.push_back(represent(element));
    }

    return L"[" + dansandu::radiance::utility::join(elements) + L"]";
}

template<typename T>
std::wstring represent(const T& value)
{
    if constexpr (dansandu::journey::utility::HasToWideStringMethod<T>)
    {
        return value.toWideString();
    }
    else if constexpr (dansandu::journey::utility::HasToStringMethod<T>)
    {
        return dansandu::journey::utility::toWideString(value.toString());
    }
    else
    {
        return L"???";
    }
}

}
