#include <algorithm>
#include <cstdio>
#include <iostream>
#include <limits>
#include <numeric>

#include "quantization.h"

static void print_progress(int completed, int total)
{
    const std::string bar(60, '-');
    int filled = 60 * completed / total;
    printf("\rPartitioning: %3d / %3d [%.*s%*s]", completed, total, filled, bar.c_str(), 60 - filled, "");
    fflush(stdout);
}

/*
 * Calculates the variance-covariance matrix from the given pixel data. This is then used to determine
 * eigenvalues and eigenvectors of the given data.
 */
CovMatrix calculate_covariance_matrix(const Eigen::MatrixXd &data)
{
    CovMatrix covariance;
    Eigen::MatrixXd mat = data;

    mat.rowwise() -= data.colwise().mean();

    // max() keeps a one-pixel group at zero spread instead of 0/0.
    covariance = (mat.transpose() * mat) / static_cast<double>(std::max<Eigen::Index>(data.rows() - 1, 1));

    return covariance;
}

/*
 * Calculates the first (largest) eigenvalue and corresponding eigenvalue from a given covariance matrix.
 */
void get_largest_eigenv(const CovMatrix &covariance, double &largestEigenvalue, Eigen::VectorXd &largestEigenvector)
{
    // A covariance matrix is symmetric: eigenvalues are real and sorted ascending, so the largest is last.
    Eigen::SelfAdjointEigenSolver<CovMatrix> solver(covariance);

    largestEigenvalue = solver.eigenvalues()(2);
    largestEigenvector = solver.eigenvectors().col(2);
}

/*
 * Calculates the principal component scores of the pixels contained in the target subset by the following
 * equation:
 *
 *   scores = (X - 1Ne * mX) * V
 *
 * Where mX is a vector comprising the component-wise (column-wise) means of the pixel set X, 1Ne is an
 * N-dimensional column vector with all elements initialized to 1.0, and V is the eigenvector corresponding
 * to the largest eigenvalue.
 */
Eigen::VectorXd calculate_pca_scores(const PixelSubset &targetSubset)
{
    Eigen::VectorXd vec = Eigen::VectorXd::Constant(targetSubset.data.rows(), 1.0);
    return (targetSubset.data - (vec * targetSubset.data.colwise().mean())) * targetSubset.largestEigenvector;
}

/*
 * Find the optimal cutting point in a sorted list of PCA scores based on comparing maximum separability.
 *
 * Separability G(d) of point d* is defined as:
 *
 *     G(d) = w_1(d) * w_2(d) * (m_1(d) - m_2(d))^2
 *
 * Where w_1(d) and m_1(d) are the number of pixels having a PCA score less than or equal to d* and the
 * mean of these scores, respectively. Similarly, w_2(d) and m_2(d) are the number of pixels having a PCA
 * score greater than d* and the mean of these scores, respectively.
 *
 * Returns the index of the last score on the left side of the cut.
 */
int find_cutting_point_index(const Eigen::VectorXd &sortedPcaScores)
{
    const Eigen::Index count = sortedPcaScores.size();
    const double total = sortedPcaScores.sum();
    double sum = 0, bestSeparability = -1;
    int bestIndex = 0;

    // Try every cut once, keeping a running sum of the left side.
    for (Eigen::Index i = 0; i + 1 < count; ++i)
    {
        sum += sortedPcaScores(i);

        double w1 = i + 1, w2 = count - w1;
        double diff = sum / w1 - (total - sum) / w2;
        double separability = w1 * w2 * diff * diff;

        if (separability > bestSeparability)
        {
            bestSeparability = separability;
            bestIndex = i;
        }
    }

    return bestIndex;
}

// Sorts the pixels and their scores together, in ascending score order.
void sort_data_by_pca_score(const MatrixRgb &pixels, const Eigen::VectorXd &pcaScores, MatrixRgb &sortedPixels, Eigen::VectorXd &sortedPcaScores)
{
    std::vector<int> indices(pcaScores.size());
    std::iota(indices.begin(), indices.end(), 0);
    std::sort(indices.begin(), indices.end(), [&pcaScores](int i, int j)
              { return pcaScores(i) < pcaScores(j); });

    sortedPixels = pixels(indices, Eigen::all);
    sortedPcaScores = pcaScores(indices);
}

/*
 * Determine the optimal subset for partitioning. This is determined by the following criteria:
 *
 * (i) A subset that forms a broader distribution takes priority over other subsets.
 * (ii) A subset that contains a larger number of pixels takes priority over other subsets.
 *
 * This criteria also can be represented by the following equation:
 *
 *   optimal_subset = arg max (Ae * Ne)
 *
 * Where Ae is the largest eigenvalue of the covariance matrix of the subset, and Ne is the
 * number of elements contained in the subset
 */
int determine_optimal_subset(std::vector<PixelSubset> &subsets)
{
    double value;
    double largestValue = 0;
    int largestSubsetIndex = 0;

    for (unsigned x = 0; x < subsets.size(); ++x)
    {
        get_largest_eigenv(calculate_covariance_matrix(subsets[x].data), subsets[x].largestEigenvalue, subsets[x].largestEigenvector);

        value = subsets[x].largestEigenvalue * subsets[x].data.rows();

        if (value > largestValue)
        {
            largestSubsetIndex = x;
            largestValue = value;
        }
    }

    return largestSubsetIndex;
}

/*
 * Utilizes Linear Discriminant Analysis (LDA) to select an optimal subset of pixels out of the data and partition
 * it on the basis of the of the PCA scores that maximize the separability.
 */
void partition(std::vector<PixelSubset> &subsets)
{
    int subsetIndex = determine_optimal_subset(subsets);

    // Nothing left to split: every group is a single color.
    if (!(subsets[subsetIndex].largestEigenvalue > 0))
        return;

    Eigen::VectorXd pcaScores = calculate_pca_scores(subsets[subsetIndex]);

    MatrixRgb sortedPixels;
    Eigen::VectorXd sortedPcaScores;

    sort_data_by_pca_score(subsets[subsetIndex].data, pcaScores, sortedPixels, sortedPcaScores);

    int cuttingPointIndex = find_cutting_point_index(sortedPcaScores) + 1;

    PixelSubset pixelSubsetA, pixelSubsetB;
    pixelSubsetA.data = sortedPixels.topRows(cuttingPointIndex);
    pixelSubsetB.data = sortedPixels.bottomRows(sortedPixels.rows() - cuttingPointIndex);

    subsets.erase(subsets.begin() + subsetIndex);

    subsets.emplace_back(pixelSubsetA);
    subsets.emplace_back(pixelSubsetB);
}

std::vector<Pixel> get_reduced_palette(const std::vector<PixelSubset> &subsets)
{
    std::cout << "\nReducing palette...";

    std::vector<Pixel> palette;

    for (const PixelSubset &subset : subsets)
    {
        palette.emplace_back(subset.data.colwise().mean());
    }

    std::cout << " done." << std::endl;

    return palette;
}

Pixel find_closest_pixel_value(const Pixel &targetColor, const std::vector<Pixel> &colorPalette)
{
    int closestIndex = 0;
    double minDistance = std::numeric_limits<double>::max();

    for (unsigned i = 0; i < colorPalette.size(); ++i)
    {
        // Squared distance ranks colors the same as distance, without the sqrt.
        double distance = (targetColor - colorPalette[i]).squaredNorm();
        if (distance < minDistance)
        {
            minDistance = distance;
            closestIndex = i;
        }
    }

    return colorPalette[closestIndex];
}

void map_to_palette(MatrixRgb &originalImage, const std::vector<Pixel> &palette)
{
    for (Eigen::Index pixel = 0; pixel < originalImage.rows(); ++pixel)
    {
        originalImage.row(pixel) = find_closest_pixel_value(originalImage.row(pixel), palette);
    }
}

void append_palette(MatrixRgb &image, unsigned width, unsigned &height, std::vector<Pixel> palette)
{
    // Darkest first, weighting the channels by how bright the eye finds them (Rec. 709).
    const Eigen::Vector3d luma(0.2126, 0.7152, 0.0722);
    std::sort(palette.begin(), palette.end(), [&luma](const Pixel &a, const Pixel &b)
              { return a.dot(luma) < b.dot(luma); });

    const unsigned count = palette.size();

    // Squares share the width, at most 1/8 of it each. Narrow images wrap onto more rows.
    const unsigned side = std::max(1u, std::min(width / count, width / 8));
    const unsigned columns = std::min(width / side, count);
    const unsigned rows = (count + columns - 1) / columns;
    const unsigned left = (width - columns * side) / 2;

    // New rows start white.
    image.conservativeResize((height + rows * side) * width, Eigen::NoChange);
    image.bottomRows(rows * side * width).setConstant(255);

    for (unsigned i = 0; i < count; ++i)
    {
        const unsigned x = left + (i % columns) * side;
        const unsigned y = height + (i / columns) * side;

        for (unsigned line = 0; line < side; ++line)
            image.middleRows((y + line) * width + x, side).rowwise() = palette[i];
    }

    height += rows * side;
}

/*
    Color quantization method based on principal component analysis and linear discriminant analysis
    for palette-based image generation.
*/
std::vector<Pixel> quantize(MatrixRgb &originalImage, const Options &options)
{
    std::cout << "Image: " << options.filename << std::endl;
    std::cout << "Dimensions: " << options.width << "x" << options.height << "px" << std::endl;
    std::cout << "Target number of colors: " << options.targetNumColors << std::endl;

    // Start with every pixel in one subset. Each partition adds at most one more.
    std::vector<PixelSubset> subsets(1);
    subsets[0].data = originalImage;

    for (unsigned colors = 1; colors < options.targetNumColors; ++colors)
    {
        partition(subsets);
        print_progress(subsets.size(), options.targetNumColors);
    }

    // Get the reduced color palette from the partitioned subsets.
    std::vector<Pixel> palette = get_reduced_palette(subsets);

    map_to_palette(originalImage, palette);

    std::cout << "Finished." << std::endl;

    return palette;
}
