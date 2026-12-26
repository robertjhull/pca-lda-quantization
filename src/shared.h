#pragma once

#include "pch/cqt_pch.h"

#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Eigenvalues>

#define PBSTR "------------------------------------------------------------"
#define PBWIDTH 60
#define MAX_DOUBLE 1.79769e+308

typedef Eigen::MatrixXd MatrixRgb;
typedef Eigen::RowVectorXd Pixel;
typedef Eigen::Matrix3d CovMatrix;
typedef Eigen::Matrix<unsigned char, Eigen::Dynamic, 3, Eigen::RowMajor> MatrixXuc;

typedef struct
{
    MatrixRgb data;
    CovMatrix covariance;
    double largestEigenvalue;
    Eigen::VectorXd largestEigenvector;
} PixelSubset;

typedef struct
{
    const std::string filename;
    const unsigned targetNumColors;
    const std::string outputFileName;
    unsigned width;
    unsigned height;
} Options;

void static inline printProgress(const char *action, int completed, int total)
{
    double percentage = static_cast<double>(completed) / static_cast<double>(total);
    int lpad = static_cast<int>(percentage * static_cast<double>(PBWIDTH));
    int rpad = PBWIDTH - lpad;
    printf("\r%s: %3d / %3d [%.*s%*s]", action, completed, total, lpad, PBSTR, rpad, "");
    fflush(stdout);
}
