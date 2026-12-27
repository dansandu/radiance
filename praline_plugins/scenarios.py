from praline.plugin import (
    DirectUserMessageException, ProcessExecutionException, StageArguments, find_executable, stage
)

from argparse import REMAINDER


# Replaces the public test stage because radiance is tested by comparing the output of its scenarios with baselines.
# Some of the scenarios contain tests that fail on purpose.
service_name = 'dansandu-radiance-radiance_scenarios'


program_arguments = [
    {
        'name': '--arguments',
        'action': 'store',
        'nargs': REMAINDER,
        'dest': 'arguments',
        'help': "Forward arguments to the service that runs the scenarios. "
            "All following arguments are forwarded and are no longer used by praline!",
        'default': []
    }
]


def skip_reason(arguments: StageArguments):
    if arguments.resources['test_library'] is None:
        return "Cannot run tests because the project has no test sources"
    return None


@stage(
    requirements=['project_directories', 'external_executables', 'test_library'],
    output=['checks_passed'],
    exposed=True,
    skippable=True,
    program_arguments=program_arguments,
    skip_reason=skip_reason
)
def test(arguments: StageArguments):
    resources = arguments.resources

    executable = find_executable(arguments.compiler, 'dansandu', 'service_runner', resources['external_executables'])
    if executable is None:
        raise DirectUserMessageException("Cannot run tests because the service_runner executable is missing")

    try:
        arguments.file_system.execute_and_fail_on_bad_return(
            [executable, resources['test_library'], service_name] + arguments.program_arguments['byStage']['arguments'],
            add_to_library_path=[arguments.project_structure.external_libraries_root],
            interactive=True,
            log_error_output=True
        )
    except ProcessExecutionException as exception:
        raise DirectUserMessageException(f"Tests failed: {exception}") from exception

    resources['checks_passed'] = ['test']
