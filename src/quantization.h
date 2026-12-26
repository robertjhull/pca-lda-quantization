#pragma once

#include <string>
#include <vector>

#include "image.h"

typedef Eigen::RowVectorXd Pixel;
typedef Eigen::Matrix3d CovMatrix;

struct PixelSubset
{
    MatrixRgb data;
    double largestEigenvalue;
    Eigen::VectorXd largestEigenvector;
};

struct Options
{
    const std::string filename;
    const unsigned targetNumColors;
    const std::string outputFileName;
    unsigned width;
    unsigned height;
};

// Splitting the pixels into subsets
CovMatrix calculate_covariance_matrix(const Eigen::MatrixXd &data);
void get_largest_eigenv(const CovMatrix &covariance, double &largestEigenvalue, Eigen::VectorXd &largestEigenvector);
Eigen::VectorXd calculate_pca_scores(const PixelSubset &targetSubset);
int find_cutting_point_index(const Eigen::VectorXd &sortedPcaScores);
void sort_data_by_pca_score(const MatrixRgb &pixels, const Eigen::VectorXd &pcaScores, MatrixRgb &sortedPixels, Eigen::VectorXd &sortedPcaScores);
int determine_optimal_subset(std::vector<PixelSubset> &subsets);
void partition(std::vector<PixelSubset> &subsets);

// Building and applying the palette
std::vector<Pixel> get_reduced_palette(const std::vector<PixelSubset> &subsets);
Pixel find_closest_pixel_value(const Pixel &targetColor, const std::vector<Pixel> &colorPalette);
void map_to_palette(MatrixRgb &originalImage, const std::vector<Pixel> &palette);

// Adds one square per palette color below the image and grows height to match.
void append_palette(MatrixRgb &image, unsigned width, unsigned &height, std::vector<Pixel> palette);

// Reduces the image in place and returns the palette it used.
std::vector<Pixel> quantize(MatrixRgb &originalImage, const Options &options);
