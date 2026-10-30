#include "dansandu/radiance/base_test_class.hpp"
#include "dansandu/journey/exception.hpp"
#include "dansandu/radiance/test_method_context.hpp"

using dansandu::journey::reporter::InMemoryReporter;
using dansandu::radiance::reporter::IReporter;
using dansandu::radiance::test_method_context::TestMethodContext;

namespace dansandu::radiance::base_test_class
{

namespace
{

thread_local TestMethodContext* testMethodContext;

}

void BaseTestClass::setTestMethodContext(TestMethodContext* const context)
{
    testMethodContext = context;
}

BaseTestClass::BaseTestClass()
{
}

BaseTestClass::~BaseTestClass() noexcept
{
}

void BaseTestClass::handleAssertion(
    const char* const expressionString, const int lineNumber, const std::function<BindingEvaluation()>& expression
)
{
    if (!testMethodContext)
    {
        THROW(std::logic_error, "TestMethodContext was not set");
    }

    testMethodContext->handleAssertion(expressionString, lineNumber, expression);
}

void BaseTestClass::handleLoggingAssertion(
    const char* const expressionString, const int lineNumber, const std::vector<Log>& expectedLogs,
    const std::function<void()>& expression
)
{
    if (!testMethodContext)
    {
        THROW(std::logic_error, "TestMethodContext was not set");
    }

    testMethodContext->handleLoggingAssertion(expressionString, lineNumber, expectedLogs, expression);
}

void BaseTestClass::handleThrowAssertion(
    const char* const expressionString, const int lineNumber, const std::function<void()>& expression,
    const std::type_info& expectedExceptionType
)
{
    if (!testMethodContext)
    {
        THROW(std::logic_error, "TestMethodContext was not set");
    }

    testMethodContext->handleThrowAssertion(expressionString, lineNumber, expression, expectedExceptionType);
}

void BaseTestClass::setUp()
{
}

void BaseTestClass::cleanUp()
{
}

}
