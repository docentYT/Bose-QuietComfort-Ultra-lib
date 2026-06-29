cmake_minimum_required(VERSION 3.20)
project(bose_qc_ultra C)

project(bose_qc_ultra VERSION 1.0.0 LANGUAGES C)

option(BUILD_TESTING "Build unit tests" OFF)

add_library(bose_qc_ultra src/bose_qc_ultra.c)

target_compile_definitions(bose_qc_ultra PUBLIC
    BOSE_QC_ULTRA_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    BOSE_QC_ULTRA_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    BOSE_QC_ULTRA_VERSION_PATCH=${PROJECT_VERSION_PATCH}
    BOSE_QC_ULTRA_SPEC_VERSION=2 # Version of the Bose QuietComfort Ultra Headphones Bluetooth SPP Protocol Reverse‑engineered paper used
)

target_include_directories(bose_qc_ultra
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)


# --- Test ---
if (BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        unity
        GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
        GIT_TAG master
    )
    
    FetchContent_MakeAvailable(unity)
    
    enable_testing()
    
    add_executable(bose_tests
        tests/bose-test.c
        ${unity_SOURCE_DIR}/src/unity.c
    )

    target_include_directories(bose_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${unity_SOURCE_DIR}/src
    )

    target_link_libraries(bose_tests PRIVATE bose_qc_ultra)

    add_test(NAME bose_tests COMMAND bose_tests)
endif()
