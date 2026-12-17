#pragma once

#include "dansandu/journey/common.hpp"

#include <cmath>
#include <optional>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace dansandu::radiance
{

struct TestSuiteMetadata
{
    int testClassesTotal = 0;
    int testClassesToRun = 0;
    int testClassesToSkip = 0;
    int testMethodsTotal = 0;
};

enum class StageStatus
{
    NotRun,
    Succeeded,
    Failed,
};

constexpr const char* toString(const StageStatus stageStatus)
{
    switch (stageStatus)
    {
    case StageStatus::NotRun:
        return "not run";
    case StageStatus::Succeeded:
        return "succeeded";
    case StageStatus::Failed:
        return "failed";
    }

    return "<Unknown>";
}

struct ExceptionMetadata
{
    std::string exceptionType;
    std::string exceptionMessage;
};

struct TestSuiteResult
{
    TestSuiteMetadata testSuiteMetadata;
    int testClassesPassed = 0;
    int testClassesFailed = 0;
    int testMethodsPassed = 0;
    int testMethodsFailed = 0;
    int assertionsRan = 0;
    int assertionsPassed = 0;
    int assertionsFailed = 0;
    bool loggingSuccess = false;
    bool testSuiteSuccess = false;
};

constexpr auto defaultNumberOfRuns = 1;
constexpr auto defaultLogLimit = 5;
constexpr auto defaultLoggingLevelFailure = dansandu::journey::Level::warning;

struct TestClassOptions
{
    int numberOfRuns = defaultNumberOfRuns;
    int logLimit = defaultLogLimit;
    dansandu::journey::Level loggingLevelFailure = defaultLoggingLevelFailure;
};

struct TestClassMetadata
{
    TestSuiteMetadata testSuiteMetadata;
    std::string testClassName;
    std::string testClassFilePath;
    int testClassLineNumber = 0;
    int testClassNumberOfRuns = defaultNumberOfRuns;
    int testClassLogLimit = defaultLogLimit;
    int testMethodsTotal = 0;
    dansandu::journey::Level testClassLoggingLevelFailure = defaultLoggingLevelFailure;
};

struct TestClassResult
{
    TestClassMetadata testClassMetadata;
    int testMethodsPassed = 0;
    int testMethodsFailed = 0;
    int assertionsRan = 0;
    int assertionsPassed = 0;
    int assertionsFailed = 0;
    bool loggingSuccess = false;
    bool testClassSuccess = false;
};

struct TestClassRunMetadata
{
    TestClassMetadata testClassMetadata;
    int testClassRunIndex = 0;
};

struct TestClassRunResult
{
    TestClassRunMetadata testClassRunMetadata;
    int testMethodsPassed = 0;
    int testMethodsFailed = 0;
    int assertionsRan = 0;
    int assertionsPassed = 0;
    int assertionsFailed = 0;
    bool loggingSuccess = false;
    bool testClassRunSuccess = false;
};

struct TestMethodMetadata
{
    TestClassRunMetadata testClassRunMetadata;
    std::string testMethodName;
    int testMethodLineNumber = 0;
};

struct Log
{
    friend bool operator==(const Log& left, const Log& right) = default;

    dansandu::journey::Level level;
    std::string message;
};

struct TestMethodResult
{
    TestMethodMetadata testMethodMetadata;
    int assertionsRan = 0;
    int assertionsPassed = 0;
    int assertionsFailed = 0;
    std::vector<Log> failingLogs;
    bool loggingSuccess = false;
    StageStatus setUpStatus = StageStatus::NotRun;
    StageStatus cleanUpStatus = StageStatus::NotRun;
    bool testMethodSuccess = false;
    std::optional<ExceptionMetadata> exceptionMetadata;
    std::optional<ExceptionMetadata> cleanUpExceptionMetadata;
};

enum class AssertionScope
{
    none,
    constructor,
    setUp,
    testMethod,
    cleanUp,
};

struct AssertionMetadata
{
    TestMethodMetadata testMethodMetadata;
    std::string expression;
    int assertionLineNumber = 0;
    AssertionScope assertionScope = AssertionScope::none;
};

struct UnaryAssertion
{
    std::string representation;
};

struct BinaryAssertion
{
    std::string firstRepresentation;
    std::string secondRepresentation;
    std::string operation;
};

struct ThrowAssertion
{
    std::string exceptionMessage;
    std::string expectedException;
    std::string actualException;
    bool exceptionThrown = false;
};

struct LogAssertion
{
    std::vector<Log> expectedLogs;
    std::vector<Log> actualLogs;
};

using AssertionVariant = std::variant<UnaryAssertion, BinaryAssertion, ThrowAssertion, LogAssertion>;

struct BindingEvaluation
{
    AssertionVariant assertionVariant;
    bool assertionSuccess = false;
};

struct AssertionResult
{
    AssertionMetadata assertionMetadata;
    bool assertionSuccess = false;
    AssertionVariant assertionVariant;
    std::optional<ExceptionMetadata> exceptionMetadata;
};

template<typename T>
struct Tolerance
{
    template<typename A>
    Tolerance(A&& target, const double relative = 1.0e-6, const double absolute = 1.0e-6)
        : target{std::forward<A>(target)}, relative{relative}, absolute{absolute}
    {
    }

    T target;
    double relative;
    double absolute;
};

template<typename A>
Tolerance(A&& target, const double relative = 1.0e-6, const double absolute = 1.0e-6) -> Tolerance<std::decay_t<A>>;

template<typename T, typename U>
bool operator==(const T& value, const Tolerance<U>& tolerance)
{
    using std::abs;
    // Element-wise types, such as a matrix of floats, may only combine with scalars of their own element type, so the
    // allowed difference is computed in their floating point element type. Otherwise it's computed in double, so that
    // integral targets aren't truncated to zero tolerance.
    if constexpr (requires { requires std::is_floating_point_v<typename U::value_type>; })
    {
        using Scalar = typename U::value_type;
        return abs(value - tolerance.target) <= static_cast<Scalar>(tolerance.absolute) +
                                                    static_cast<Scalar>(tolerance.relative) * abs(tolerance.target);
    }
    else
    {
        return abs(value - tolerance.target) <= tolerance.absolute + tolerance.relative * abs(tolerance.target);
    }
}

template<typename T, typename U>
bool operator==(const Tolerance<T>& tolerance, const U& value)
{
    return value == tolerance;
}

// Defined as the negation of equality rather than through operator>, because element-wise types, such as matrices, may
// be only partially ordered: a > b means every element is greater, which isn't the opposite of a <= b.
template<typename T, typename U>
bool operator!=(const T& value, const Tolerance<U>& tolerance)
{
    return !(value == tolerance);
}

template<typename T, typename U>
bool operator!=(const Tolerance<T>& tolerance, const U& value)
{
    return value != tolerance;
}

}
