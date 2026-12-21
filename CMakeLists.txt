cmake_minimum_required(VERSION 3.16)

project(frv_mapper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(frv_mapper_lib
    src/aho_corasick.cpp
    src/fasta_reader.cpp
)
target_include_directories(frv_mapper_lib PUBLIC include)

add_executable(frv-mapper src/main.cpp)
target_link_libraries(frv-mapper PRIVATE frv_mapper_lib)

include(CTest)
if(BUILD_TESTING)
    add_executable(frv_mapper_tests tests/test_aho_corasick.cpp)
    target_link_libraries(frv_mapper_tests PRIVATE frv_mapper_lib)
    add_test(NAME frv_mapper_tests COMMAND frv_mapper_tests)
    add_test(
        NAME frv_mapper_cli
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:frv-mapper>
            -DPATTERNS=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/frvs.fa
            -DREFERENCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/reference.fa
            -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/expected.bed
            -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/mapper-test.bed
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_cli_test.cmake
    )
endif()
