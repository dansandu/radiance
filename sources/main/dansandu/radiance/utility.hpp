#pragma once

#include "dansandu/journey/common.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/library_export.hpp"

#include <filesystem>
#include <sstream>
#include <string>

namespace dansandu::radiance::utility
{

enum class TextHighlight
{
    None,
    Red,
    Green,
    Yellow,
    Blue,
    Magenta,
};

DANSANDU_RADIANCE_EXPORT std::wstring highlightText(const std::wstring& text, const TextHighlight textHighlight);

DANSANDU_RADIANCE_EXPORT std::wstring readFile(const std::filesystem::path& filePath);

DANSANDU_RADIANCE_EXPORT std::wstring removeCarriage(std::wstring text);

DANSANDU_RADIANCE_EXPORT std::vector<Log>
journeyLogsToRadianceLogs(const std::vector<dansandu::journey::LogEntry>& logs);

template<typename Iterable>
auto join(const Iterable& iterable, const std::wstring separator = L", ")
{
    auto stream = std::wostringstream{};
    for (const auto& element : iterable)
    {
        stream << element << separator;
    }

    auto result = stream.str();
    result.erase(result.end() - std::min(separator.size(), result.size()), result.end());

    return result;
}

}
