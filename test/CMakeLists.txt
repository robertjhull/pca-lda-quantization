include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG 3f0283de7a9c43200033da996ff9093be3ac84dc
)
FetchContent_MakeAvailable(Catch2)

add_executable(cq-test
    image.test.cpp
    palette.test.cpp
    quantization.test.cpp
    ../src/image.cpp
    ../src/lodepng.cpp
    ../src/palette.cpp
    ../src/quantization.cpp
)
target_include_directories(cq-test PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src ${eigen_SOURCE_DIR})
target_link_libraries(cq-test PRIVATE Catch2::Catch2WithMain)
add_test(NAME cq-test COMMAND cq-test)
