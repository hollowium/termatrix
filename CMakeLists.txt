cmake_minimum_required(VERSION 3.20)

project(termatrix VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
option(TERMATRIX_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(termatrix_core STATIC
    src/glyphs.c
    src/options.c
    src/palette.c
    src/rain.c
    src/render.c
    src/rng.c
)
target_include_directories(termatrix_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(termatrix_core PUBLIC TERMATRIX_VERSION="${PROJECT_VERSION}")

if(MSVC)
    set(TERMATRIX_WARNINGS /W4 /WX)
else()
    set(TERMATRIX_WARNINGS -Wall -Wextra -Wpedantic -Werror)
endif()

target_compile_options(termatrix_core PRIVATE ${TERMATRIX_WARNINGS})

if(WIN32)
    set(TERMATRIX_PLATFORM_SOURCE src/platform_win32.c)
    set(TERMATRIX_PLATFORM_LIBRARIES)
else()
    set(TERMATRIX_PLATFORM_SOURCE src/platform_posix.c)
    set(TERMATRIX_PLATFORM_LIBRARIES)
endif()

add_executable(termatrix src/main.c ${TERMATRIX_PLATFORM_SOURCE})
target_compile_options(termatrix PRIVATE ${TERMATRIX_WARNINGS})
target_link_libraries(termatrix PRIVATE termatrix_core ${TERMATRIX_PLATFORM_LIBRARIES})

if(TERMATRIX_SANITIZE)
    if(MSVC)
        message(WARNING "TERMATRIX_SANITIZE is not supported with MSVC; sanitizers are disabled")
    else()
        target_compile_options(termatrix_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(termatrix_core PUBLIC -fsanitize=address,undefined)
        target_compile_options(termatrix PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(termatrix PRIVATE -fsanitize=address,undefined)
    endif()
endif()

install(TARGETS termatrix RUNTIME DESTINATION bin)

if(BUILD_TESTING)
    foreach(test_name rng glyphs options rain render)
        add_executable(test_${test_name} "tests/test_${test_name}.c")
        target_compile_options(test_${test_name} PRIVATE ${TERMATRIX_WARNINGS})
        target_link_libraries(test_${test_name} PRIVATE termatrix_core)
        add_test(NAME ${test_name} COMMAND test_${test_name})
    endforeach()
    add_test(
        NAME cli
        COMMAND "${CMAKE_COMMAND}" "-DTERMATRIX_EXE=$<TARGET_FILE:termatrix>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.cmake"
    )
endif()
