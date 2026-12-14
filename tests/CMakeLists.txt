# --------------------------------------------------
# Harness: main(), headless game loop, simulated input and image checks
# --------------------------------------------------

add_library(kerf_test_harness STATIC
    harness/Image.cpp
    harness/SceneDump.cpp
    harness/TestApp.cpp
    harness/main.cpp
)
target_include_directories(kerf_test_harness PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/harness")
target_include_directories(kerf_test_harness SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/external")
target_compile_definitions(kerf_test_harness PRIVATE
    KERF_TEST_OUTPUT_FOLDER="${PROJECT_BINARY_DIR}/test-output"
    KERF_GOLDEN_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/golden"
)
target_link_libraries(kerf_test_harness PUBLIC kerf)
kerf_apply_warning_flags(kerf_test_harness)

# relative asset paths start next to the executables
add_custom_target(kerf_test_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/resources" "${CMAKE_CURRENT_BINARY_DIR}/resources"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/shaders" "${CMAKE_CURRENT_BINARY_DIR}/shaders"
    COMMENT "Copying resources and shaders for the tests"
)

function(kerf_add_test_executable target_name source_file)
    add_executable(${target_name} "${source_file}")
    target_link_libraries(${target_name} PRIVATE kerf_test_harness)
    kerf_apply_warning_flags(${target_name})
    add_dependencies(${target_name} kerf_test_assets)
endfunction()

# --------------------------------------------------
# functionality/<folder>/<name>_test.cpp becomes the test <folder>_<name>
# --------------------------------------------------

add_custom_target(kerf_tests)

file(GLOB_RECURSE KERF_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/functionality/*_test.cpp"
)
foreach(SRC_FILE ${KERF_TEST_SOURCES})
    file(RELATIVE_PATH TEST_NAME "${CMAKE_CURRENT_SOURCE_DIR}/functionality" "${SRC_FILE}")
    string(REGEX REPLACE "_test\\.cpp$" "" TEST_NAME "${TEST_NAME}")
    string(REPLACE "/" "_" TEST_NAME "${TEST_NAME}")

    kerf_add_test_executable(${TEST_NAME} "${SRC_FILE}")
    add_dependencies(kerf_tests ${TEST_NAME})
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    set_tests_properties(${TEST_NAME} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
endforeach()

# --------------------------------------------------
# scratch/<name>.cpp becomes scratch_<name>, ignored by git and left out of the test run
# --------------------------------------------------

file(GLOB KERF_SCRATCH_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/scratch/*.cpp")
foreach(SRC_FILE ${KERF_SCRATCH_SOURCES})
    get_filename_component(SCRATCH_NAME "${SRC_FILE}" NAME_WE)
    kerf_add_test_executable(scratch_${SCRATCH_NAME} "${SRC_FILE}")
    set_target_properties(scratch_${SCRATCH_NAME} PROPERTIES EXCLUDE_FROM_ALL TRUE)
endforeach()
