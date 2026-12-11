#pragma once

#include "dansandu/journey/reporter.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/library_export.hpp"
#include "dansandu/radiance/reporter.hpp"

#include <optional>
#include <sstream>
#include <vector>

namespace dansandu::radiance::section_scheduler
{

class SectionScheduler;

class DANSANDU_RADIANCE_EXPORT SectionScope
{
public:
    SectionScope(const std::wstring& name, const int level, const int index);

    ~SectionScope() noexcept;

    const std::wstring name;
    const int level;
    const int index;
    const int uncaughtExceptions_;
    SectionScheduler* scheduler;
};

class DANSANDU_RADIANCE_EXPORT SectionScheduler
{
public:
    SectionScheduler(dansandu::radiance::reporter::IReporter& reporter);

    ~SectionScheduler() noexcept;

    void beginRun(const TestCaseRunMetadata& testCaseRunMetadata,
                  const dansandu::journey::reporter::InMemoryReporter& inMemoryReporter);

    SectionScope newSection(const std::string& sectionName);

    SectionScope newSection(const std::wstring& sectionName);

    bool tryBeginSection(SectionScope& sectionScope);

    void endSection(const bool exceptionThrown);

    void endRun();

    SectionMetadata currentSection() const;

    bool testCaseDone() const;

    std::wstring getLog() const;

    const std::vector<std::wstring>& getSectionsCallStack() const;

private:
    void debug(const int line);

    void assertThat(const bool assertion, const char* const expression, const int line);

    TestCaseRunMetadata testCaseRunMetadata_;
    std::wostringstream logStream_;
    std::vector<int> sequencer_;
    std::vector<std::wstring> sections_;
    std::vector<std::wstring> sectionsCallStack_;
    std::vector<int> trace_;
    int level_;
    bool exitingRun_;
    bool sectionFailed_;
    bool seekingSection_;
    bool testCaseDone_;
    dansandu::radiance::reporter::IReporter& reporter_;
    std::optional<dansandu::journey::reporter::InMemoryReporter> inMemoryReporter_;
};

}
