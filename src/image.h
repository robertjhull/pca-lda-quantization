#pragma once

#include <vector>

#include <Eigen/Dense>

typedef Eigen::MatrixXd MatrixRgb; // one row per pixel: red, green, blue
typedef Eigen::Matrix<unsigned char, Eigen::Dynamic, 3, Eigen::RowMajor> MatrixXuc;

MatrixRgb to_matrix(const std::vector<unsigned char> &rgbImage);
MatrixRgb import_png_as_matrix(const char *filename, unsigned &width, unsigned &height);
std::vector<unsigned char> to_char_vector(MatrixRgb &matrixRgb);
int write_image_to_file(const char *filename, MatrixRgb &matrixRgb, unsigned width, unsigned height);
