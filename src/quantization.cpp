#include "pch/cqt_pch.h"

#include "shared.h"
#include "quantization.h"
#include "palette.h"
#include "log.h"

// #define NDEBUG

/*
 * Calculates the variance-covariance matrix from the given pixel data. This is then used to determine
 * eigenvalues and eigenvectors of the given data.
 */
CovMatrix calculate_covariance_matrix(const Eigen::MatrixXd &data)
{
    CovMatrix covariance;
    Eigen::MatrixXd mat = data;

    mat.rowwise() -= data.colwise().mean();

    covariance = (mat.transpose() * mat) / static_cast<double>(data.rows() - 1);

    return covariance;
}

/*
 * Calculates the first (largest) eigenvalue and corresponding eigenvalue from a given covariance matrix.
 */
void get_largest_eigenv(const CovMatrix &covariance, double &largestEigenvalue, Eigen::VectorXd &largestEigenvector)
{
    int index;
    Eigen::EigenSolver<CovMatrix> solver(covariance, true);
    Eigen::MatrixXd eigenVectors = solver.eigenvectors().real();
    Eigen::VectorXd eigenValues = solver.eigenvalues().real();

    largestEigenvalue = eigenValues.maxCoeff(&index);
    largestEigenvector = eigenVectors.col(index);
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

// TODO: cleanup
void sort_data_by_pca_score(MatrixRgb &pixels, Eigen::VectorXd pcaScores, MatrixRgb &sortedPixels, Eigen::VectorXd &sortedPcaScores)
{
    // Sort the pixel indices by PCA score and use to slice into new matrix.
    std::vector<int> indices(pcaScores.size());
    std::iota(indices.begin(), indices.end(), 0);
    std::sort(indices.begin(), indices.end(), [&pcaScores](int i, int j)
              { return pcaScores(i) < pcaScores(j); }); // doesn't work on MatrixXd, so we sort the indices instead
    sortedPixels = pixels(indices, Eigen::all);

    // Sorting PCA scores in ascending order.
    std::vector<double> scores(pcaScores.data(), pcaScores.data() + pcaScores.size());
    std::sort(scores.begin(), scores.end()); // doesn't work on VectorXd, hence the conversion to vector and back
    std::copy(scores.begin(), scores.end(), sortedPcaScores.data());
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
    double largestSubsetIndex = 0;

    for (unsigned x = 0; x < subsets.size(); ++x)
    {
        subsets[x].covariance = calculate_covariance_matrix(subsets[x].data);

        get_largest_eigenv(subsets[x].covariance, subsets[x].largestEigenvalue, subsets[x].largestEigenvector);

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
 * TODO: cleanup
 */
void partition(std::vector<PixelSubset> &subsets)
{
    // idea: store indices of subsets and use those speed up palette mapping
    int subsetIndex = determine_optimal_subset(subsets);

    // Nothing left to split: every group is a single color.
    if (!(subsets[subsetIndex].largestEigenvalue > 0))
        return;

    Eigen::VectorXd pcaScores = calculate_pca_scores(subsets[subsetIndex]);

    MatrixRgb sortedPixels;
    Eigen::VectorXd sortedPcaScores(pcaScores.size());

    sort_data_by_pca_score(subsets[subsetIndex].data, pcaScores, sortedPixels, sortedPcaScores);

    int cuttingPointIndex = find_cutting_point_index(sortedPcaScores) + 1;

    PixelSubset pixelSubsetA, pixelSubsetB;
    pixelSubsetA.data = sortedPixels.topRows(cuttingPointIndex);
    pixelSubsetB.data = sortedPixels.bottomRows(sortedPixels.rows() - cuttingPointIndex);

    subsets.erase(subsets.begin() + subsetIndex);

    subsets.emplace_back(pixelSubsetA);
    subsets.emplace_back(pixelSubsetB);
}

/*
    Color quantization method based on principal component analysis and linear discriminant analysis
    for palette-based image generation.
*/
void quantize(MatrixRgb &originalImage, const Options &options)
{
    std::vector<PixelSubset> subsets;

    LogInfo(options, (FILENAME | DIMENSIONS | TARGET_NCOLORS));

#ifdef LOG_TIME
    std::chrono::_V2::system_clock::time_point start, stop;
    start = std::chrono::high_resolution_clock::now();
#endif

    // Initialize the vector for holding matrix subsets with the original matrix as the first element.
    PixelSubset initialSubset;
    initialSubset.data = originalImage;
    subsets.emplace_back(initialSubset);

    unsigned safeguard = 0;

    while (subsets.size() < options.targetNumColors)
    {
        // Loop should only execute N times for N colors.
        if (safeguard > options.targetNumColors)
            break;

        partition(subsets);

        printProgress("Partitioning", subsets.size(), options.targetNumColors);

        safeguard++;
    }

    // Get the reduced color palette from the partitioned subsets.
    std::vector<Pixel> palette = get_reduced_palette(subsets);

    map_to_palette(originalImage, palette);

// OPTIONAL LOGGING
#ifndef LOG_TIME
    std::cout << "Finished." << std::endl;
#endif
#ifdef LOG_TIME
    stop = chrono::high_resolution_clock::now();
    // Print execution time in seconds
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(stop - start);
    std::cout << "Finished color quantization to " << options.targetNumColors << " colors finished in " << duration.count() << " seconds." << std::endl;
#endif
}