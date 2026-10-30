#include "dansandu/radiance/test_suite.hpp"
#include "dansandu/journey/logging.hpp"
#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/exception.hpp"
#include "dansandu/radiance/reporter.hpp"

using dansandu::radiance::reporter::IReporter;
using dansandu::radiance::test_class_descriptor::TestClassDescriptor;

namespace dansandu::radiance::test_suite
{

TestSuiteResult runTestSuite(
    const std::set<std::string>& testClassNames,
    const std::map<std::string, TestClassDescriptor>& testClassDescriptorsByClassName,
    dansandu::radiance::reporter::IReporter& reporter
)
{
    const auto testClassesTotal = static_cast<int>(testClassDescriptorsByClassName.size());

    auto testClassesToRun = std::vector<const TestClassDescriptor*>{};

    auto testMethodsTotal = 0;

    if (testClassNames.empty())
    {
        for (const auto& [testClassName, testClassDescriptor] : testClassDescriptorsByClassName)
        {
            const auto testMethods = testClassDescriptor.getNumberOfTestMethods();

            if (testMethods > 0 && testClassDescriptor.getNumberOfRuns() > 0)
            {
                testClassesToRun.push_back(&testClassDescriptor);

                testMethodsTotal += testMethods;
            }
            else if (testMethods <= 0)
            {
                LOG_WARNING("The test class '", testClassName, "' has no test methods and will be skipped");
            }
        }
    }
    else
    {
        for (const auto& testClassName : testClassNames)
        {
            const auto position = testClassDescriptorsByClassName.find(testClassName);

            if (position == testClassDescriptorsByClassName.cend())
            {
                THROW(std::runtime_error, "Test class '", testClassName, "' was not found");
            }

            const auto testMethods = position->second.getNumberOfTestMethods();

            if (testMethods > 0)
            {
                if (position->second.getNumberOfRuns() <= 0)
                {
                    LOG_WARNING(
                        "The test class '", testClassName,
                        "' will run once because its invocation has been forced despite its number of runs being set "
                        "to zero"
                    );
                }

                testClassesToRun.push_back(&position->second);

                testMethodsTotal += testMethods;
            }
            else
            {
                LOG_WARNING(
                    "The test class '", testClassName,
                    "' invocation cannot be forced because it has no test methods and will be skipped"
                );
            }
        }
    }

    const auto testClassesToRunInteger = static_cast<int>(testClassesToRun.size());

    const auto testClassesToSkip = testClassesTotal - testClassesToRunInteger;

    auto testSuiteResult = TestSuiteResult{
        .testSuiteMetadata =
            TestSuiteMetadata{
                .testClassesTotal = testClassesTotal,
                .testClassesToRun = testClassesToRunInteger,
                .testClassesToSkip = testClassesToSkip,
                .testMethodsTotal = testMethodsTotal,
            },
        .testClassesPassed = 0,
        .testClassesFailed = 0,
        .testMethodsPassed = 0,
        .testMethodsFailed = 0,
        .assertionsRan = 0,
        .assertionsPassed = 0,
        .assertionsFailed = 0,
        .loggingSuccess = true,
        .testSuiteSuccess = testClassesToSkip == 0 && testClassesTotal > 0,
    };

    reporter.testSuiteBegin(testSuiteResult.testSuiteMetadata);

    for (const auto testClassDescriptor : testClassesToRun)
    {
        const auto testClassResult = testClassDescriptor->runTestClass(testSuiteResult.testSuiteMetadata, reporter);

        testSuiteResult.testClassesPassed += testClassResult.testClassSuccess;
        testSuiteResult.testClassesFailed += !testClassResult.testClassSuccess;

        testSuiteResult.testMethodsPassed += testClassResult.testMethodsPassed;
        testSuiteResult.testMethodsFailed += testClassResult.testMethodsFailed;

        testSuiteResult.assertionsRan += testClassResult.assertionsRan;
        testSuiteResult.assertionsPassed += testClassResult.assertionsPassed;
        testSuiteResult.assertionsFailed += testClassResult.assertionsFailed;

        testSuiteResult.loggingSuccess &= testClassResult.loggingSuccess;
        testSuiteResult.testSuiteSuccess &= testClassResult.testClassSuccess;
    }

    reporter.testSuiteEnd(testSuiteResult);

    return testSuiteResult;
}

}
