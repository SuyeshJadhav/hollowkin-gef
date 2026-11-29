execute_process(
    COMMAND "${HOLLOWKIN_EXECUTABLE}" --help
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
)
if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "hollowkin --help exited with ${result}\n${output}")
endif()

string(FIND "${output}" "Usage: hollowkin [--heap] [--seed N] [--help]" usage_index)
if(usage_index EQUAL -1)
    message(FATAL_ERROR "hollowkin --help did not print the expected usage\n${output}")
endif()
