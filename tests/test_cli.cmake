# Black-box checks of the built termatrix executable. Run with:
#   cmake -DTERMATRIX_EXE=/path/to/termatrix -P tests/test_cli.cmake

if(NOT DEFINED TERMATRIX_EXE)
    message(FATAL_ERROR "TERMATRIX_EXE must point to the built termatrix executable")
endif()

string(ASCII 27 ESC)
string(ASCII 10 LF)

# --help and --version succeed and write to stdout.
execute_process(
    COMMAND "${TERMATRIX_EXE}" --help
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)
if(NOT result STREQUAL "0" OR NOT output MATCHES "Usage:" OR NOT output MATCHES "--frames N"
   OR NOT error STREQUAL "")
    message(FATAL_ERROR "--help check failed: exit=${result} stderr=${error}")
endif()

execute_process(
    COMMAND "${TERMATRIX_EXE}" --version
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)
if(NOT result STREQUAL "0" OR NOT output MATCHES "termatrix [0-9]+\\.[0-9]+\\.[0-9]+"
   OR NOT error STREQUAL "")
    message(FATAL_ERROR "--version check failed: exit=${result} stdout=${output} stderr=${error}")
endif()

# Invalid command lines exit with status 2 and explain the problem on stderr.
execute_process(
    COMMAND "${TERMATRIX_EXE}" --bogus
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)
if(NOT result STREQUAL "2" OR NOT output STREQUAL ""
   OR NOT error MATCHES "unknown option '--bogus'" OR NOT error MATCHES "--help")
    message(FATAL_ERROR "unknown option check failed: exit=${result} stderr=${error}")
endif()

execute_process(
    COMMAND "${TERMATRIX_EXE}" --speed 0
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)
if(NOT result STREQUAL "2" OR NOT output STREQUAL "" OR NOT error MATCHES "invalid speed '0'")
    message(FATAL_ERROR "invalid value check failed: exit=${result} stderr=${error}")
endif()

# Without --frames, a non-terminal stdout is refused with a runtime error.
execute_process(
    COMMAND "${TERMATRIX_EXE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)
if(NOT result STREQUAL "1" OR NOT output STREQUAL "" OR NOT error MATCHES "termatrix: error:"
   OR NOT error MATCHES "terminal")
    message(FATAL_ERROR "redirected interactive check failed: exit=${result} stderr=${error}")
endif()

# --frames renders a deterministic ANSI recording when stdout is redirected.
foreach(run 1 2)
    execute_process(
        COMMAND "${TERMATRIX_EXE}" --frames 2 --seed 42 --fps 30
        RESULT_VARIABLE result_${run}
        OUTPUT_VARIABLE frame_output_${run}
        ERROR_VARIABLE frame_error_${run}
    )
    if(NOT result_${run} STREQUAL "0" OR NOT frame_error_${run} STREQUAL "")
        message(
            FATAL_ERROR
            "finite run ${run} failed: exit=${result_${run}} stderr=${frame_error_${run}}"
        )
    endif()
endforeach()

if(NOT frame_output_1 STREQUAL frame_output_2)
    message(FATAL_ERROR "--frames output changed between identical runs")
endif()

string(FIND "${frame_output_1}" "${ESC}[2J${ESC}[H" start_position)
if(NOT start_position EQUAL 0)
    message(FATAL_ERROR "--frames output does not start with clear-screen and cursor-home")
endif()

string(FIND "${frame_output_1}" "${ESC}[0m${LF}" end_position)
if(end_position EQUAL -1)
    message(FATAL_ERROR "--frames output does not end each run with an SGR reset and newline")
endif()

string(FIND "${frame_output_1}" "38;5;" color_position)
if(color_position EQUAL -1)
    message(FATAL_ERROR "--frames output contains no 256-color SGR sequence")
endif()

execute_process(
    COMMAND "${TERMATRIX_EXE}" --frames 2 --seed 43 --fps 30
    RESULT_VARIABLE result_other
    OUTPUT_VARIABLE output_other
    ERROR_VARIABLE error_other
)
if(NOT result_other STREQUAL "0" OR NOT error_other STREQUAL ""
   OR output_other STREQUAL frame_output_1)
    message(FATAL_ERROR "different --seed values did not produce different output")
endif()
