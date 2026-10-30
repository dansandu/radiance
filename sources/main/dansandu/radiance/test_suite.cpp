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

    auto testClassesToRun = 0;

    if (testClassNames.empty())
    {
        for (const auto& entry : testClassDescriptorsByClassName)
        {
            testClassesToRun += (entry.second.getTestClassOptions().numberOfRuns > 0);
        }
    }
    else
    {
        for (const auto& testClassName : testClassNames)
        {
            if (!testClassDescriptorsByClassName.contains(testClassName))
            {
                THROW(std::runtime_error, "Test class '", testClassName, "' was not found");
            }
        }

        testClassesToRun = static_cast<int>(testClassNames.size());
    }

    auto testSuiteResult = TestSuiteResult{
        .testSuiteMetadata =
            TestSuiteMetadata{
                .testClassesTotal = testClassesTotal,
                .testClassesToRun = testClassesToRun,
                .testClassesToSkip = testClassesTotal - testClassesToRun,
            },
        .testClassesRan = 0,
        .testClassesPassed = 0,
        .testClassesFailed = 0,
        .testMethodsRan = 0,
        .testMethodsPassed = 0,
        .testMethodsFailed = 0,
        .assertionsRan = 0,
        .assertionsPassed = 0,
        .assertionsFailed = 0,
        .loggingSuccess = true,
        .testSuiteSuccess = true,
    };

    reporter.testSuiteBegin(testSuiteResult.testSuiteMetadata);

    for (const auto& [testClassName, testClassDescriptor] : testClassDescriptorsByClassName)
    {
        const auto& testClassOptions = testClassDescriptor.getTestClassOptions();

        const auto forceInvocation = testClassNames.contains(testClassName);

        if (!testClassNames.empty() && !forceInvocation)
        {
            continue;
        }

        auto numberOfRuns = testClassOptions.numberOfRuns;

        if (numberOfRuns < 1)
        {
            if (!forceInvocation)
            {
                continue;
            }

            LOG_WARNING(
                "The test class '", testClassName,
                "' will run once because it has been explicitly invoked despite its number of runs being set to zero"
            );

            numberOfRuns = 1;
        }

        const auto testClassResult =
            testClassDescriptor.runTestClass(testSuiteResult.testSuiteMetadata, numberOfRuns, reporter);

        testSuiteResult.testClassesRan += 1;
        testSuiteResult.testClassesPassed += testClassResult.testClassSuccess;
        testSuiteResult.testClassesFailed += !testClassResult.testClassSuccess;

        testSuiteResult.testMethodsRan += testClassResult.testMethodsRan;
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
