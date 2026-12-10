#include "dansandu/radiance/test_class_descriptor.hpp"
#include "dansandu/journey/logging.hpp"
#include "dansandu/journey/reporter.hpp"
#include "dansandu/journey/utility.hpp"
#include "dansandu/radiance/base_test_class.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/reporter.hpp"
#include "dansandu/radiance/test_method_context.hpp"
#include "dansandu/radiance/utility.hpp"

#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using dansandu::journey::logging::Logger;
using dansandu::journey::logging::ReporterGuard;
using dansandu::journey::reporter::InMemoryReporter;
using dansandu::journey::utility::getTypeName;
using dansandu::radiance::base_test_class::BaseTestClass;
using dansandu::radiance::reporter::IReporter;
using dansandu::radiance::test_method_context::TestMethodContext;
using dansandu::radiance::utility::journeyLogsToRadianceLogs;

namespace dansandu::radiance::test_class_descriptor
{

namespace
{

template<typename Callable>
std::optional<ExceptionMetadata> captureException(Callable&& callable)
{
    try
    {
        callable();

        return std::nullopt;
    }
    catch (const std::exception& exception)
    {
        return ExceptionMetadata{
            .exceptionType = getTypeName(/*includeNamespace*/ true, exception),
            .exceptionMessage = exception.what(),
        };
    }
    catch (...)
    {
        return ExceptionMetadata{
            .exceptionType = "<Unknown>",
            .exceptionMessage = "<Unknown>",
        };
    }
}

}

TestClassDescriptor::TestClassDescriptor(
    const std::string& testClassName, const std::string& testClassFilePath, const int testClassLineNumber,
    const TestClassProducer testClassProducer, const TestClassOptions& testClassOptions,
    const SubclassAddressResolver subclassAddressResolver,
    const std::vector<TestMethodDescriptor>& testMethodDescriptors
)
    : testClassName_{testClassName},
      testClassFilePath_{testClassFilePath},
      testClassLineNumber_{testClassLineNumber},
      testClassProducer_{testClassProducer},
      testClassOptions_{testClassOptions},
      subclassAddressResolver_{subclassAddressResolver},
      testMethodDescriptors_{testMethodDescriptors}
{
}

TestClassResult TestClassDescriptor::runTestClass(const TestSuiteMetadata& testSuiteMetadata, IReporter& reporter) const
{
    const auto numberOfRuns = std::max(1, testClassOptions_.numberOfRuns);

    const auto testMethodsTotal = static_cast<int>(testMethodDescriptors_.size());

    auto testClassResult = TestClassResult{
        .testClassMetadata =
            TestClassMetadata{
                .testSuiteMetadata = testSuiteMetadata,
                .testClassName = testClassName_,
                .testClassFilePath = testClassFilePath_,
                .testClassLineNumber = testClassLineNumber_,
                .testClassNumberOfRuns = numberOfRuns,
                .testClassLogLimit = testClassOptions_.logLimit,
                .testMethodsTotal = testMethodsTotal,
                .testClassLoggingLevelFailure = testClassOptions_.loggingLevelFailure,
            },
        .testMethodsPassed = 0,
        .testMethodsFailed = 0,
        .assertionsRan = 0,
        .assertionsPassed = 0,
        .assertionsFailed = 0,
        .loggingSuccess = true,
        .testClassSuccess = true,
    };

    reporter.testClassBegin(testClassResult.testClassMetadata);

    for (auto testClassRunIndex = 0; testClassRunIndex < numberOfRuns; ++testClassRunIndex)
    {
        auto testClassRunResult = TestClassRunResult{
            .testClassRunMetadata =
                TestClassRunMetadata{
                    .testClassMetadata = testClassResult.testClassMetadata,
                    .testClassRunIndex = testClassRunIndex,
                },
            .testMethodsPassed = 0,
            .testMethodsFailed = 0,
            .assertionsRan = 0,
            .assertionsPassed = 0,
            .assertionsFailed = 0,
            .loggingSuccess = true,
            .testClassRunSuccess = true,
        };

        reporter.testClassRunBegin(testClassRunResult.testClassRunMetadata);

        for (const auto& testMethodDescriptor : testMethodDescriptors_)
        {
            auto testMethodResult = TestMethodResult{
                .testMethodMetadata =
                    {
                        .testClassRunMetadata = testClassRunResult.testClassRunMetadata,
                        .testMethodName = testMethodDescriptor.testMethodName,
                        .testMethodLineNumber = testMethodDescriptor.testMethodLineNumber,
                    },
                .assertionsRan = 0,
                .assertionsPassed = 0,
                .assertionsFailed = 0,
                .failingLogs = {},
                .loggingSuccess = false,
                .setUpStatus = StageStatus::NotRun,
                .cleanUpStatus = StageStatus::NotRun,
                .testMethodSuccess = false,
                .exceptionMetadata = std::nullopt,
                .cleanUpExceptionMetadata = std::nullopt,
            };

            LOG_DEBUG("Beginning test method '", testClassName_, "::", testMethodDescriptor.testMethodName, "'");

            reporter.testMethodBegin(testMethodResult.testMethodMetadata);

            const auto reporterName = "RadianceLogger." + testClassName_ + "." + testMethodDescriptor.testMethodName;
            const auto reporterLevel = testClassOptions_.loggingLevelFailure;
            const auto inMemoryReporter = InMemoryReporter{};
            const auto reporterGuard =
                ReporterGuard{Logger::getGlobalInstance(), reporterName, reporterLevel, inMemoryReporter};

            auto testMethodContext = TestMethodContext{testMethodResult, inMemoryReporter, reporter};

            BaseTestClass::setTestMethodContext(&testMethodContext);

            {
                auto testClass = std::unique_ptr<BaseTestClass>{};

                testMethodContext.setAssertionScope(AssertionScope::constructor);

                testMethodResult.exceptionMetadata = captureException([&]() { testClass = testClassProducer_(); });

                if (!testMethodResult.exceptionMetadata)
                {
                    const auto assertionsFailedBeforeSetup = testMethodResult.assertionsFailed;

                    testMethodContext.setAssertionScope(AssertionScope::setUp);

                    testMethodResult.exceptionMetadata = captureException([&]() { testClass->setUp(); });

                    testMethodResult.setUpStatus =
                        testMethodResult.exceptionMetadata ||
                                testMethodResult.assertionsFailed != assertionsFailedBeforeSetup
                            ? StageStatus::Failed
                            : StageStatus::Succeeded;

                    if (testMethodResult.setUpStatus == StageStatus::Succeeded)
                    {
                        testMethodContext.setAssertionScope(AssertionScope::testMethod);

                        testMethodResult.exceptionMetadata = captureException(
                            [&]() { testMethodDescriptor.testMethodInvoker(subclassAddressResolver_(*testClass)); }
                        );
                    }

                    const auto assertionsFailedBeforeCleanup = testMethodResult.assertionsFailed;

                    testMethodContext.setAssertionScope(AssertionScope::cleanUp);

                    testMethodResult.cleanUpExceptionMetadata = captureException([&]() { testClass->cleanUp(); });

                    testMethodResult.cleanUpStatus =
                        testMethodResult.cleanUpExceptionMetadata ||
                                testMethodResult.assertionsFailed != assertionsFailedBeforeCleanup
                            ? StageStatus::Failed
                            : StageStatus::Succeeded;
                }

                testMethodResult.testMethodSuccess = !testMethodResult.exceptionMetadata &&
                                                     testMethodResult.assertionsFailed == 0 &&
                                                     testMethodResult.setUpStatus == StageStatus::Succeeded &&
                                                     testMethodResult.cleanUpStatus == StageStatus::Succeeded;
            }

            BaseTestClass::setTestMethodContext(nullptr);

            testMethodResult.failingLogs = journeyLogsToRadianceLogs(inMemoryReporter.getLoggedEntries());

            testMethodResult.loggingSuccess = testMethodResult.failingLogs.empty();

            testMethodResult.testMethodSuccess &= testMethodResult.loggingSuccess;

            reporter.testMethodEnd(testMethodResult);

            LOG_DEBUG("Ending test method '", testClassName_, "::", testMethodDescriptor.testMethodName, "'");

            testClassRunResult.testMethodsPassed += testMethodResult.testMethodSuccess;
            testClassRunResult.testMethodsFailed += !testMethodResult.testMethodSuccess;

            testClassRunResult.assertionsRan += testMethodResult.assertionsRan;
            testClassRunResult.assertionsPassed += testMethodResult.assertionsPassed;
            testClassRunResult.assertionsFailed += testMethodResult.assertionsFailed;

            testClassRunResult.loggingSuccess &= testMethodResult.loggingSuccess;
            testClassRunResult.testClassRunSuccess &= testMethodResult.testMethodSuccess;
        }

        testClassResult.testMethodsPassed += testClassRunResult.testMethodsPassed;
        testClassResult.testMethodsFailed += testClassRunResult.testMethodsFailed;

        testClassResult.assertionsRan += testClassRunResult.assertionsRan;
        testClassResult.assertionsPassed += testClassRunResult.assertionsPassed;
        testClassResult.assertionsFailed += testClassRunResult.assertionsFailed;

        testClassResult.loggingSuccess &= testClassRunResult.loggingSuccess;
        testClassResult.testClassSuccess &= testClassRunResult.testClassRunSuccess;

        reporter.testClassRunEnd(testClassRunResult);

        if (!testClassResult.testClassSuccess)
        {
            break;
        }
    }

    reporter.testClassEnd(testClassResult);

    return testClassResult;
}

const TestClassOptions& TestClassDescriptor::getTestClassOptions() const
{
    return testClassOptions_;
}

int TestClassDescriptor::getNumberOfTestMethods() const
{
    return static_cast<int>(testMethodDescriptors_.size());
}

int TestClassDescriptor::getNumberOfRuns() const
{
    return testClassOptions_.numberOfRuns;
}

}
