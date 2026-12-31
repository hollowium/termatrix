cmake_minimum_required(VERSION 3.20)

project(cmatrix VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
option(CMATRIX_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(cmatrix_core STATIC
    src/glyphs.c
    src/options.c
    src/palette.c
    src/rain.c
    src/render.c
    src/rng.c
)
target_include_directories(cmatrix_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(cmatrix_core PUBLIC CMATRIX_VERSION="${PROJECT_VERSION}")

if(MSVC)
    set(CMATRIX_WARNINGS /W4 /WX)
else()
    set(CMATRIX_WARNINGS -Wall -Wextra -Wpedantic -Werror)
endif()

target_compile_options(cmatrix_core PRIVATE ${CMATRIX_WARNINGS})

if(WIN32)
    set(CMATRIX_PLATFORM_SOURCE src/platform_win32.c)
    set(CMATRIX_PLATFORM_LIBRARIES)
else()
    set(CMATRIX_PLATFORM_SOURCE src/platform_posix.c)
    set(CMATRIX_PLATFORM_LIBRARIES)
endif()

add_executable(cmatrix src/main.c ${CMATRIX_PLATFORM_SOURCE})
target_compile_options(cmatrix PRIVATE ${CMATRIX_WARNINGS})
target_link_libraries(cmatrix PRIVATE cmatrix_core ${CMATRIX_PLATFORM_LIBRARIES})

if(CMATRIX_SANITIZE)
    if(MSVC)
        message(WARNING "CMATRIX_SANITIZE is not supported with MSVC; sanitizers are disabled")
    else()
        target_compile_options(cmatrix_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(cmatrix_core PUBLIC -fsanitize=address,undefined)
        target_compile_options(cmatrix PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(cmatrix PRIVATE -fsanitize=address,undefined)
    endif()
endif()

install(TARGETS cmatrix RUNTIME DESTINATION bin)

if(BUILD_TESTING)
    foreach(test_name rng glyphs options rain render)
        add_executable(test_${test_name} "tests/test_${test_name}.c")
        target_compile_options(test_${test_name} PRIVATE ${CMATRIX_WARNINGS})
        target_link_libraries(test_${test_name} PRIVATE cmatrix_core)
        add_test(NAME ${test_name} COMMAND test_${test_name})
    endforeach()
    add_test(
        NAME cli
        COMMAND "${CMAKE_COMMAND}" "-DCMATRIX_EXE=$<TARGET_FILE:cmatrix>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.cmake"
    )
endif()
