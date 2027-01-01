cmake_minimum_required(VERSION 3.16)

project(sfcpp LANGUAGES CXX)

message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "Compiler version: ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Operating system: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Architecture: ${CMAKE_SYSTEM_PROCESSOR}")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#add_library(sfcpp_mm OBJECT
#    src/arenas.cpp
#)

add_library(sfcpp_internal OBJECT
    src/internal.cpp
)

add_library(sfcpp_datastruct OBJECT
    src/datastruct/string.cpp
)

option(ENABLE_SANITIZERS "Enable sanitizers" OFF)
#enable_testing()

function(configure_sfcpp_target target)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_features(${target} INTERFACE cxx_std_17)

    set_target_properties(${target} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        CXX_EXTENSIONS OFF
    )

    target_include_directories(${target} PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}
    )

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -fpermissive)
    endif()

    if(ENABLE_SANITIZERS)
        if(MSVC)
            target_compile_options(${target} PRIVATE
                /fsanitize=address
                /Zi
                /Zc:preprocessor
            )

            target_link_options(${target} PUBLIC
                /INCREMENTAL:NO
            )

        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
                -g
            )

            target_link_options(${target} PUBLIC
                -fsanitize=address,undefined
            )

        else()
            message(FATAL_ERROR
                "Sanitizers unsupported for ${CMAKE_CXX_COMPILER_ID}"
            )
        endif()
    endif()
endfunction()

configure_sfcpp_target(sfcpp_internal)

add_library(sfcpp STATIC)

configure_sfcpp_target(sfcpp_datastruct)

target_link_libraries(sfcpp PRIVATE
    sfcpp_internal
    sfcpp_datastruct
)


add_custom_command(TARGET sfcpp PRE_LINK
    COMMAND ${CMAKE_COMMAND} -E echo
        "LD        $<TARGET_FILE_NAME:sfcpp>"
    VERBATIM
)

add_custom_command(TARGET sfcpp PRE_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo
        "CF        $<TARGET_FILE_NAME:sfcpp>"
    VERBATIM
)

add_executable(sfcpp_tests
    tests/tests.cpp
    tests/datastruct/string_test.cpp
    tests/mm/buffers_test.cpp
)

target_include_directories(sfcpp_tests PRIVATE
    tests
)

configure_sfcpp_target(sfcpp_tests)

target_link_libraries(sfcpp_tests PRIVATE
    sfcpp
)

#add_test(NAME sfcpp_tests COMMAND sfcpp_tests)
