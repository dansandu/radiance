#include "dansandu/radiance/assertion.hpp"
#include "dansandu/journey/exception.hpp"
#include "dansandu/journey/logging.hpp"
#include "dansandu/journey/reporter.hpp"
#include "dansandu/journey/utility.hpp"
#include "dansandu/radiance/binding.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/reporter.hpp"
#include "dansandu/radiance/utility.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <typeinfo>
#include <variant>

using dansandu::journey::Level;
using dansandu::journey::logging::Logger;
using dansandu::journey::logging::ReporterGuard;
using dansandu::journey::reporter::InMemoryReporter;
using dansandu::journey::utility::getTypeName;
using dansandu::radiance::exception::AssertionFailureException;
using dansandu::radiance::reporter::IReporter;
using dansandu::radiance::utility::journeyLogsToRadianceLogs;

namespace dansandu::radiance::assertion
{

namespace
{

class DisableReporterGuard
{
public:
    explicit DisableReporterGuard(const InMemoryReporter& inMemoryReporter) : inMemoryReporter_{inMemoryReporter}
    {
        inMemoryReporter_.enable(false);
    }

    DisableReporterGuard(const DisableReporterGuard&) = delete;

    DisableReporterGuard& operator=(const DisableReporterGuard&) = delete;

    ~DisableReporterGuard() noexcept
    {
        inMemoryReporter_.enable(true);
    }

private:
    const InMemoryReporter& inMemoryReporter_;
};

template<typename Callable>
void captureExceptionMetadata(AssertionResult& assertionResult, Callable&& callable)
{
    try
    {
        callable();
    }
    catch (const std::exception& exception)
    {
        const auto includeNamespace = true;

        assertionResult.exceptionMetadata = ExceptionMetadata{
            .exceptionType = getTypeName(includeNamespace, exception),
            .exceptionMessage = exception.what(),
        };

        throw;
    }
    catch (...)
    {
        assertionResult.exceptionMetadata = ExceptionMetadata{
            .exceptionType = "<Unknown>",
            .exceptionMessage = "<Unknown>",
        };

        throw;
    }
}

}

Assertion::Assertion(const AssertionMetadata& assertionMetadata, IReporter& reporter)
    : assertionResult_{
          .assertionMetadata = assertionMetadata,
          .assertionSuccess = false,
          .assertionVariant = {},
          .exceptionMetadata = {},
      },
      reporter_{reporter}
{
    reporter_.assertionBegin(assertionResult_.assertionMetadata);
}

Assertion::~Assertion() noexcept
{
    reporter_.assertionEnd(assertionResult_);
}

void Assertion::invoke(const std::function<BindingEvaluation()>& expression)
{
    captureExceptionMetadata(
        assertionResult_,
        [&]()
        {
            auto bindingEvaluation = expression();

            assertionResult_.assertionVariant = std::move(bindingEvaluation.assertionVariant);
            assertionResult_.assertionSuccess = bindingEvaluation.assertionSuccess;
        }
    );

    if (!assertionResult_.assertionSuccess)
    {
        throw AssertionFailureException{"Assertion failed"};
    }
}

void Assertion::logInvoke(
    const InMemoryReporter& inMemoryReporter, const std::vector<Log>& expectedLogs,
    const std::function<void()>& expression
)
{
    // Set the assertion type before evaluating the expression in case it throws.
    assertionResult_.assertionVariant = LogAssertion{
        .expectedLogs = expectedLogs,
        .actualLogs = {},
    };

    static uint64_t uniqueId = 0;

    const auto reporterName = "RadianceAssertionLogTracker_" + std::to_string(uniqueId++);

    const auto reporter = InMemoryReporter{};

    {
        const auto reporterGuard = ReporterGuard{Logger::getGlobalInstance(), reporterName, Level::debug, reporter};

        const auto disableReporterGuard = DisableReporterGuard{inMemoryReporter};

        captureExceptionMetadata(assertionResult_, expression);
    }

    auto& logAssertion = std::get<LogAssertion>(assertionResult_.assertionVariant);

    logAssertion.actualLogs = journeyLogsToRadianceLogs(reporter.getLoggedEntries());

    assertionResult_.assertionSuccess = std::equal(
        expectedLogs.cbegin(), expectedLogs.cend(), logAssertion.actualLogs.cbegin(), logAssertion.actualLogs.cend()
    );

    if (!assertionResult_.assertionSuccess)
    {
        throw AssertionFailureException{"Assertion failed"};
    }
}

void Assertion::throwInvoke(const std::function<void()>& expression, const std::type_info& expectedExceptionType)
{
    const auto includeNamespace = true;

    try
    {
        expression();
    }
    catch (const std::exception& exception)
    {
        assertionResult_.assertionVariant = ThrowAssertion{
            .exceptionMessage = exception.what(),
            .expectedException = getTypeName(includeNamespace, expectedExceptionType),
            .actualException = getTypeName(includeNamespace, exception),
            .exceptionThrown = true,
        };

        if (typeid(exception) == expectedExceptionType)
        {
            assertionResult_.assertionSuccess = true;
        }
        else
        {
            throw;
        }
    }
    catch (...)
    {
        assertionResult_.assertionVariant = ThrowAssertion{
            .exceptionMessage = "<Unknown>",
            .expectedException = getTypeName(includeNamespace, expectedExceptionType),
            .actualException = "<Unknown>",
            .exceptionThrown = true,
        };

        throw;
    }

    if (!assertionResult_.assertionSuccess)
    {
        assertionResult_.assertionVariant = ThrowAssertion{
            .exceptionMessage = {},
            .expectedException = getTypeName(includeNamespace, expectedExceptionType),
            .actualException = {},
            .exceptionThrown = false,
        };

        throw AssertionFailureException{"Assertion failed"};
    }
}

}
