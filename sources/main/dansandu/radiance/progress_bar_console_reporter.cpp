#include "dansandu/radiance/progress_bar_console_reporter.hpp"
#include "dansandu/journey/common.hpp"
#include "dansandu/journey/utility.hpp"
#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/utility.hpp"

#include <algorithm>
#include <cstring>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

using dansandu::journey::Level;
using dansandu::journey::toString;
using dansandu::journey::utility::getTypeName;
using dansandu::radiance::exception::AssertionFailureException;
using dansandu::radiance::progress_bar::ProgressBar;
using dansandu::radiance::utility::TextHighlight;

// Every failed test method is printed as a block of the following form:
//
// FAILED TestClass::test_method (run 2/3)
//   path/to/TestClass.cpp:17 in setUp()
//   REQUIRE(counter != 3)
//           3 != 3
//
// The header identifies the failed test method and the run, if the test class runs multiple times. Each cause of the
// failure has a location, followed by the stage if the failure didn't occur in the test method itself, and a
// description. Consecutive causes with the same location share it.

namespace dansandu::radiance::progress_bar_console_reporter
{

namespace
{

using Highlighter = ProgressBarConsoleReporter::Highlighter;

const auto causeIndentation = std::string(2, ' ');

const auto detailIndentation = std::string(4, ' ');

const auto logIndentation = std::string(6, ' ');

const char* getStageSuffix(const AssertionScope assertionScope)
{
    switch (assertionScope)
    {
    case AssertionScope::none:
    case AssertionScope::testMethod:
        return "";
    case AssertionScope::constructor:
        return " in constructor";
    case AssertionScope::setUp:
        return " in setUp()";
    case AssertionScope::cleanUp:
        return " in cleanUp()";
    }

    return "";
}

AssertionScope getTestMethodExceptionScope(const TestMethodResult& testMethodResult)
{
    switch (testMethodResult.setUpStatus)
    {
    case StageStatus::NotRun:
        return AssertionScope::constructor;
    case StageStatus::Failed:
        return AssertionScope::setUp;
    case StageStatus::Succeeded:
        return AssertionScope::testMethod;
    }

    return AssertionScope::testMethod;
}

std::string getLocation(const TestClassMetadata& testClassMetadata, const int lineNumber, const AssertionScope scope)
{
    return testClassMetadata.testClassFilePath + ":" + std::to_string(lineNumber) + getStageSuffix(scope);
}

TextHighlight getLevelHighlight(const Level level)
{
    switch (level)
    {
    case Level::none:
        return TextHighlight::None;
    case Level::debug:
        return TextHighlight::Blue;
    case Level::info:
        return TextHighlight::Green;
    case Level::warning:
        return TextHighlight::Yellow;
    case Level::error:
    case Level::critical:
        return TextHighlight::Red;
    }

    return TextHighlight::None;
}

std::string highlightLevel(const Highlighter& highlighter, const Level level)
{
    return highlighter(toString(level), getLevelHighlight(level));
}

int getNumberOfLogsToPrint(const std::vector<Log>& logs, const int logLimit)
{
    const auto size = static_cast<int>(logs.size());

    return logLimit > 0 ? std::min(size, logLimit) : size;
}

int getLevelWidth(const std::vector<Log>& logs, const int logLimit)
{
    auto width = 0;

    for (auto index = 0; index < getNumberOfLogsToPrint(logs, logLimit); ++index)
    {
        width = std::max(width, static_cast<int>(std::strlen(toString(logs[index].level))));
    }

    return width;
}

void printLogs(
    std::ostringstream& stream, const Highlighter& highlighter, const std::string& indentation,
    const std::vector<Log>& logs, const int logLimit, const int levelWidth
)
{
    const auto numberOfLogsToPrint = getNumberOfLogsToPrint(logs, logLimit);

    for (auto index = 0; index < numberOfLogsToPrint; ++index)
    {
        const auto padding = levelWidth - static_cast<int>(std::strlen(toString(logs[index].level)));

        stream << indentation << highlightLevel(highlighter, logs[index].level) << std::string(padding, ' ') << " "
               << logs[index].message << std::endl;
    }

    const auto numberOfLogsHidden = static_cast<int>(logs.size()) - numberOfLogsToPrint;

    if (numberOfLogsHidden > 0)
    {
        stream << indentation << "... " << numberOfLogsHidden << " more" << std::endl;
    }
}

void printException(std::ostringstream& stream, const std::string& indentation, const ExceptionMetadata& exception)
{
    stream << indentation << "threw " << exception.exceptionType << ": " << exception.exceptionMessage << std::endl;
}

const char* getMacroName(const AssertionVariant& assertionVariant)
{
    const auto visitor = [](auto&& argument)
    {
        using ArgumentType = std::decay_t<decltype(argument)>;

        if constexpr (std::is_same_v<ArgumentType, UnaryAssertion> || std::is_same_v<ArgumentType, BinaryAssertion>)
        {
            return "REQUIRE";
        }
        else if constexpr (std::is_same_v<ArgumentType, ThrowAssertion>)
        {
            return "REQUIRE_THROW";
        }
        else if constexpr (std::is_same_v<ArgumentType, LogAssertion>)
        {
            return "REQUIRE_LOGGING";
        }
        else
        {
            static_assert(false, "Assertion macro name visitor is non-exhaustive");
        }
    };

    return std::visit(visitor, assertionVariant);
}

std::string
describeAssertionFailure(const Highlighter& highlighter, const AssertionResult& assertionResult, const int logLimit)
{
    auto stream = std::ostringstream{};

    const auto& expression = assertionResult.assertionMetadata.expression;

    const auto macroName = std::string{getMacroName(assertionResult.assertionVariant)};

    stream << causeIndentation << highlighter(macroName, TextHighlight::Blue) << "(" << expression << ")" << std::endl;

    if (assertionResult.exceptionMetadata)
    {
        printException(stream, detailIndentation, *assertionResult.exceptionMetadata);

        return stream.str();
    }

    // Align the representation with the expression.
    const auto representationIndentation = std::string(causeIndentation.size() + macroName.size() + 1, ' ');

    const auto visitor = [&](auto&& argument)
    {
        using ArgumentType = std::decay_t<decltype(argument)>;

        if constexpr (std::is_same_v<ArgumentType, UnaryAssertion>)
        {
            if (argument.representation != expression)
            {
                stream << representationIndentation << argument.representation << std::endl;
            }
        }
        else if constexpr (std::is_same_v<ArgumentType, BinaryAssertion>)
        {
            const auto representation =
                argument.firstRepresentation + " " + argument.operation + " " + argument.secondRepresentation;

            if (representation != expression)
            {
                stream << representationIndentation << representation << std::endl;
            }
        }
        else if constexpr (std::is_same_v<ArgumentType, ThrowAssertion>)
        {
            if (argument.exceptionThrown)
            {
                printException(
                    stream, detailIndentation,
                    ExceptionMetadata{
                        .exceptionType = argument.actualException,
                        .exceptionMessage = argument.exceptionMessage,
                    }
                );
            }
            else
            {
                stream << detailIndentation << "nothing was thrown" << std::endl;
            }
        }
        else if constexpr (std::is_same_v<ArgumentType, LogAssertion>)
        {
            const auto levelWidth =
                std::max(getLevelWidth(argument.expectedLogs, logLimit), getLevelWidth(argument.actualLogs, logLimit));

            stream << detailIndentation << "expected:" << std::endl;

            printLogs(stream, highlighter, logIndentation, argument.expectedLogs, logLimit, levelWidth);

            stream << detailIndentation << "actual:" << std::endl;

            printLogs(stream, highlighter, logIndentation, argument.actualLogs, logLimit, levelWidth);
        }
        else
        {
            static_assert(false, "Assertion visitor is non-exhaustive");
        }
    };

    std::visit(visitor, assertionResult.assertionVariant);

    return stream.str();
}

ExceptionMetadata getPropagatedException(const AssertionResult& assertionResult)
{
    if (assertionResult.exceptionMetadata)
    {
        return *assertionResult.exceptionMetadata;
    }

    if (const auto throwAssertion = std::get_if<ThrowAssertion>(&assertionResult.assertionVariant);
        throwAssertion && throwAssertion->exceptionThrown)
    {
        return ExceptionMetadata{
            .exceptionType = throwAssertion->actualException,
            .exceptionMessage = throwAssertion->exceptionMessage,
        };
    }

    const auto includeNamespace = true;

    return ExceptionMetadata{
        .exceptionType = getTypeName<AssertionFailureException>(includeNamespace),
        .exceptionMessage = "Assertion failed",
    };
}

struct Cause
{
    std::string location;
    std::string description;
};

}

ProgressBarConsoleReporter::ProgressBarConsoleReporter(
    Printer progressBarPrinter, Printer outputPrinter, Highlighter highlighter
)
    : progressBarPrinter_{std::move(progressBarPrinter)},
      outputPrinter_{std::move(outputPrinter)},
      highlighter_{std::move(highlighter)}
{
}

void ProgressBarConsoleReporter::testSuiteBegin(const TestSuiteMetadata& testSuiteMetadata)
{
    const auto stageName = "test";
    const auto resolution = testSuiteMetadata.testClassesToRun;
    const auto displayElapsedTime = true;

    progressBar_.emplace(stageName, resolution, progressBarPrinter_, displayElapsedTime);
}

void ProgressBarConsoleReporter::testSuiteEnd(const TestSuiteResult& testSuiteResult)
{
    progressBar_->updateTestClassesSummary(
        testSuiteResult.testClassesFailed, testSuiteResult.testSuiteMetadata.testClassesToSkip,
        testSuiteResult.testClassesPassed, testSuiteResult.testMethodsPassed, testSuiteResult.assertionsPassed
    );

    progressBar_.reset();

    const auto output = stream_.str();

    if (!output.empty())
    {
        outputPrinter_(output);
    }
}

void ProgressBarConsoleReporter::testClassBegin(const TestClassMetadata& testClassMetadata)
{
    progressBar_->updateDescription(testClassMetadata.testClassName);
}

void ProgressBarConsoleReporter::testClassEnd(const TestClassResult&)
{
    progressBar_->advance();
}

void ProgressBarConsoleReporter::testMethodBegin(const TestMethodMetadata&)
{
    assertionFailures_.clear();
}

void ProgressBarConsoleReporter::testMethodEnd(const TestMethodResult& testMethodResult)
{
    const auto& testMethodMetadata = testMethodResult.testMethodMetadata;
    const auto& testClassRunMetadata = testMethodMetadata.testClassRunMetadata;
    const auto& testClassMetadata = testClassRunMetadata.testClassMetadata;

    auto causes = std::vector<Cause>{};

    // An exception that was propagated by a failed assertion of the same stage is already described by it.
    const auto addExceptionCause = [&](const std::optional<ExceptionMetadata>& exception, const AssertionScope scope)
    {
        if (!exception)
        {
            return;
        }

        const auto describedByAssertion = std::ranges::any_of(
            assertionFailures_,
            [&](const AssertionFailure& assertionFailure)
            {
                return assertionFailure.assertionScope == scope &&
                       assertionFailure.exceptionMetadata.exceptionType == exception->exceptionType &&
                       assertionFailure.exceptionMetadata.exceptionMessage == exception->exceptionMessage;
            }
        );

        if (describedByAssertion)
        {
            return;
        }

        const auto lineNumber = scope == AssertionScope::testMethod ? testMethodMetadata.testMethodLineNumber
                                                                    : testClassMetadata.testClassLineNumber;

        auto stream = std::ostringstream{};

        printException(stream, causeIndentation, *exception);

        causes.push_back(Cause{getLocation(testClassMetadata, lineNumber, scope), stream.str()});
    };

    const auto addAssertionCauses = [&](const bool cleanUp)
    {
        for (const auto& assertionFailure : assertionFailures_)
        {
            if ((assertionFailure.assertionScope == AssertionScope::cleanUp) == cleanUp)
            {
                causes.push_back(Cause{assertionFailure.location, assertionFailure.description});
            }
        }
    };

    // Add the causes in the order in which they occurred.
    addAssertionCauses(/*cleanUp*/ false);

    addExceptionCause(testMethodResult.exceptionMetadata, getTestMethodExceptionScope(testMethodResult));

    addAssertionCauses(/*cleanUp*/ true);

    addExceptionCause(testMethodResult.cleanUpExceptionMetadata, AssertionScope::cleanUp);

    if (!testMethodResult.loggingSuccess)
    {
        const auto logLimit = testClassMetadata.testClassLogLimit;

        auto stream = std::ostringstream{};

        stream << causeIndentation << "logged "
               << highlightLevel(highlighter_, testClassMetadata.testClassLoggingLevelFailure)
               << " or above:" << std::endl;

        printLogs(
            stream, highlighter_, detailIndentation, testMethodResult.failingLogs, logLimit,
            getLevelWidth(testMethodResult.failingLogs, logLimit)
        );

        causes.push_back(
            Cause{
                getLocation(testClassMetadata, testMethodMetadata.testMethodLineNumber, AssertionScope::testMethod),
                stream.str()
            }
        );
    }

    if (causes.empty())
    {
        return;
    }

    stream_ << highlighter_("FAILED", TextHighlight::Red) << " "
            << highlighter_(
                   testClassMetadata.testClassName + "::" + testMethodMetadata.testMethodName, TextHighlight::Magenta
               );

    if (testClassMetadata.testClassNumberOfRuns > 1)
    {
        stream_ << " (run " << (testClassRunMetadata.testClassRunIndex + 1) << "/"
                << testClassMetadata.testClassNumberOfRuns << ")";
    }

    stream_ << std::endl;

    auto previousLocation = std::string{};

    for (const auto& cause : causes)
    {
        if (cause.location != previousLocation)
        {
            stream_ << causeIndentation << cause.location << std::endl;

            previousLocation = cause.location;
        }

        stream_ << cause.description;
    }

    stream_ << std::endl;
}

void ProgressBarConsoleReporter::assertionEnd(const AssertionResult& assertionResult)
{
    if (assertionResult.assertionSuccess)
    {
        return;
    }

    const auto& assertionMetadata = assertionResult.assertionMetadata;
    const auto& testClassMetadata = assertionMetadata.testMethodMetadata.testClassRunMetadata.testClassMetadata;

    assertionFailures_.push_back(
        AssertionFailure{
            .assertionScope = assertionMetadata.assertionScope,
            .location =
                getLocation(testClassMetadata, assertionMetadata.assertionLineNumber, assertionMetadata.assertionScope),
            .description = describeAssertionFailure(highlighter_, assertionResult, testClassMetadata.testClassLogLimit),
            .exceptionMetadata = getPropagatedException(assertionResult),
        }
    );
}

}
