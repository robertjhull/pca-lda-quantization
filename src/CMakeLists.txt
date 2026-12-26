add_executable(cq main.cpp image.cpp lodepng.cpp palette.cpp quantization.cpp)
target_include_directories(cq PRIVATE ${eigen_SOURCE_DIR})
