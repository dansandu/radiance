#include "dansandu/journey/exception.hpp"
#include "dansandu/journey/logging.hpp"
#include "dansandu/journey/reporter.hpp"
#include "dansandu/journey/utility.hpp"
#include "dansandu/radiance/compound_reporter.hpp"
#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/progress_bar.hpp"
#include "dansandu/radiance/progress_bar_console_reporter.hpp"
#include "dansandu/radiance/test_class_registry.hpp"
#include "dansandu/radiance/test_reporter.hpp"
#include "dansandu/radiance/test_suite.hpp"
#include "dansandu/radiance/utility.hpp"
#include "dansandu/service_runner/service_registry.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>

using dansandu::journey::Level;
using dansandu::journey::logging::Logger;
using dansandu::journey::logging::ReporterGuard;
using dansandu::journey::reporter::LogFileReporter;
using dansandu::journey::utility::getEnvironmentVariable;
using dansandu::journey::utility::writeToStandardError;
using dansandu::journey::utility::writeToStandardOutput;
using dansandu::radiance::compound_reporter::CompoundReporter;
using dansandu::radiance::progress_bar::ProgressBar;
using dansandu::radiance::progress_bar_console_reporter::ProgressBarConsoleReporter;
using dansandu::radiance::test_class_descriptor::TestClassDescriptor;
using dansandu::radiance::test_class_registry::TestClassRegistry;
using dansandu::radiance::test_reporter::TestReporter;
using dansandu::radiance::test_suite::runTestSuite;
using dansandu::radiance::utility::readFile;
using dansandu::radiance::utility::removeCarriage;
using dansandu::radiance::utility::TextHighlight;

namespace
{

const auto scenariosDirectory = std::filesystem::path{"resources/test/dansandu/radiance/scenario"};

const auto testReporterDirectoryName = "test_reporter";

const auto consoleReporterDirectoryName = "console_reporter";

// Delay printing the errors to the console otherwise the progress bar may erase them.
bool matchesBaseline(
    const std::string& reporterDirectoryName, const std::string& fileName, const std::string& result,
    std::string& errors
)
{
    const auto baselineFilePath = scenariosDirectory / reporterDirectoryName / fileName;

    const auto baselineExists = std::filesystem::exists(baselineFilePath);

    if (baselineExists && removeCarriage(readFile(baselineFilePath)) == result)
    {
        return true;
    }

    const auto outputFilePath = "target/temporary/actual_" + reporterDirectoryName + "_" + fileName;

    if (baselineExists)
    {
        errors += dansandu::journey::utility::format(
            "Scenario baseline \"", baselineFilePath.generic_string(), "\" doesn't match. "
        );
    }
    else
    {
        errors += dansandu::journey::utility::format(
            "Scenario baseline \"", baselineFilePath.generic_string(), "\" doesn't exist. "
        );
    }

    errors += dansandu::journey::utility::format("See \"", outputFilePath, "\" for actual output.\n");

    auto file = std::ofstream{std::filesystem::path{outputFilePath}, std::ios_base::binary};
    file << std::noskipws << result;

    return false;
}

struct ScenarioOutput
{
    std::string testReporterOutput;
    std::string consoleReporterOutput;
};

ScenarioOutput runScenario(
    const std::string& testClassName, const std::map<std::string, TestClassDescriptor>& testClassDescriptorsByClassName
)
{
    auto testReporter = TestReporter{};

    auto consoleOutput = std::string{};

    auto consoleReporter = ProgressBarConsoleReporter{
        [](const std::string&) {},
        [&](const std::string& text) { consoleOutput += text; },
        [](const std::string& text, const TextHighlight) { return text; },
    };

    auto compoundReporter = CompoundReporter{{testReporter, consoleReporter}};

    auto testClassDescriptorsCopy = std::map<std::string, TestClassDescriptor>{};

    if (const auto position = testClassDescriptorsByClassName.find(testClassName);
        position != testClassDescriptorsByClassName.cend())
    {
        testClassDescriptorsCopy.insert(*position);
    }

    runTestSuite({testClassName}, testClassDescriptorsCopy, compoundReporter);

    return ScenarioOutput{testReporter.getString(), consoleOutput};
}

int runTestSuiteTestService(const int argumentCount, const char* const* const arguments)
{
    if (argumentCount < 2)
    {
        writeToStandardError("Please supply the library path from which to load the test classes.");

        return 1;
    }

    const auto reporterGuard = ReporterGuard{
        Logger::getGlobalInstance(), "RadianceTestSuiteLogFile", Level::debug, LogFileReporter{"unit_tests.log"}
    };

    const auto libraryName = arguments[1];

    const auto testClassDescriptorsByClassName =
        TestClassRegistry::getGlobalInstance().getTestClassDescriptors(libraryName);

    const auto stageName = "test";
    const auto scenariosTotal = static_cast<int>(testClassDescriptorsByClassName.size());
    const auto displayElapsedTime = true;

    std::optional<ProgressBar> progressBar(
        std::in_place, stageName, scenariosTotal, [](const auto& text) { writeToStandardOutput(text); },
        displayElapsedTime
    );

    auto scenariosFailed = 0;
    auto scenariosPassed = 0;

    auto errors = std::string{};

    for (const auto& [testClassName, testClassDescriptor] : testClassDescriptorsByClassName)
    {
        const auto fileName = testClassName + ".txt";

        progressBar->updateDescription(testClassName);

        const auto output = runScenario(testClassName, testClassDescriptorsByClassName);

        const auto testReporterMatches =
            matchesBaseline(testReporterDirectoryName, fileName, output.testReporterOutput, errors);

        const auto consoleReporterMatches =
            matchesBaseline(consoleReporterDirectoryName, fileName, output.consoleReporterOutput, errors);

        if (!testReporterMatches || !consoleReporterMatches)
        {
            ++scenariosFailed;
        }
        else
        {
            ++scenariosPassed;
        }

        progressBar->advance();
    }

    auto orphanedBaselineNames = std::set<std::string>{};

    for (const auto reporterDirectoryName : {testReporterDirectoryName, consoleReporterDirectoryName})
    {
        for (const auto& entry : std::filesystem::directory_iterator{scenariosDirectory / reporterDirectoryName})
        {
            const auto baselineName = entry.path().stem().string();

            if (!testClassDescriptorsByClassName.contains(baselineName))
            {
                orphanedBaselineNames.insert(baselineName);

                errors += dansandu::journey::utility::format(
                    "Scenario baseline \"", entry.path().generic_string(),
                    "\" doesn't have a corresponding test class.\n"
                );
            }
        }
    }

    const auto scenariosSkipped = static_cast<int>(orphanedBaselineNames.size());

    progressBar->updateTestScenariosSummary(scenariosFailed, scenariosSkipped, scenariosPassed);

    progressBar.reset();

    writeToStandardError(errors, /*flush*/ true);

    const auto returnCode = scenariosFailed == 0 && scenariosSkipped == 0 ? 0 : 1;

    return returnCode;
}

}

DANSANDU_SERVICE_RUNNER_REGISTER_SERVICE("dansandu-radiance-radiance_scenarios", runTestSuiteTestService);
