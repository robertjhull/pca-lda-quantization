cmake_minimum_required(VERSION 3.14)
project(ColorQuantization CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Without optimization Eigen is dozens of times slower.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
    eigen
    GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
    GIT_TAG 3147391d946bb4b6c68edd901f2add6ac1f31f8c
)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)  # or Eigen adds its own ~900 tests to ctest
FetchContent_MakeAvailable(eigen)

# Everything except main(), shared by the app and the tests
add_library(cqcore STATIC
    src/image.cpp
    src/quantization.cpp
    third_party/lodepng.cpp
)
target_include_directories(cqcore PUBLIC src third_party ${eigen_SOURCE_DIR})

add_executable(cq src/main.cpp)
target_link_libraries(cq PRIVATE cqcore)

option(BUILD_TESTS "Build the tests" OFF)
if(BUILD_TESTS)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG 3f0283de7a9c43200033da996ff9093be3ac84dc
    )
    FetchContent_MakeAvailable(Catch2)

    enable_testing()
    add_executable(cq-test tests/image.test.cpp tests/quantization.test.cpp)
    target_link_libraries(cq-test PRIVATE cqcore Catch2::Catch2WithMain)
    add_test(NAME cq-test COMMAND cq-test)

    add_test(NAME bad-color-count COMMAND cq any.png 257)
    set_tests_properties(bad-color-count PROPERTIES PASS_REGULAR_EXPRESSION "from 1 to 256")
endif()
