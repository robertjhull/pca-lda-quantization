#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "quantization.h"

TEST_CASE("Calculate covariance matrix", "[covariance_matrix]")
{
    using Catch::Matchers::WithinAbs;

    MatrixRgb m(4, 3);
    m << 1.0, 2.0, 3.0,
        2.0, 4.0, 1.0,
        3.0, 1.0, 1.0,
        4.0, 1.0, 2.0;

    CovMatrix covariance = calculate_covariance_matrix(m);

    CHECK_THAT(covariance.row(0)(0), WithinAbs(1.667, 0.1));
    CHECK_THAT(covariance.row(0)(1), WithinAbs(-1.0, 0.1));
    CHECK_THAT(covariance.row(0)(2), WithinAbs(-0.5, 0.1));
    CHECK_THAT(covariance.row(1)(0), WithinAbs(-1.0, 0.1));
    CHECK_THAT(covariance.row(1)(1), WithinAbs(2.0, 0.1));
    CHECK_THAT(covariance.row(1)(2), WithinAbs(-0.333, 0.1));
    CHECK_THAT(covariance.row(2)(0), WithinAbs(-0.5, 0.1));
    CHECK_THAT(covariance.row(2)(1), WithinAbs(-0.333, 0.1));
    CHECK_THAT(covariance.row(2)(2), WithinAbs(0.916, 0.1));
}

TEST_CASE("Determine largest eigenvalue and eigenvector", "[largest_eigenv]")
{
    using Catch::Matchers::WithinAbs;

    Eigen::VectorXd v;
    double d;
    CovMatrix c;
    c << 0.95, 2.0, 0.5,
        2.0, -1.45, -1.6666666667,
        0.5, -1.6666666667, 1.5;

    get_largest_eigenv(c, d, v);

    CHECK_THAT(d, WithinAbs(2.46261, 0.1));
    CHECK_THAT(v(0), WithinAbs(0.490258, 0.1));
    CHECK_THAT(v(1), WithinAbs(0.541518, 0.1));
    CHECK_THAT(v(2), WithinAbs(-0.682939, 0.1));
}

TEST_CASE("Find cutting point in PCA scores", "[cutting_point]")
{
    Eigen::VectorXd a(7), b(6), c(6);
    int idx_a, idx_b, idx_c;

    a << -4.0, -1.3, 0.1, 0.8, 2.0, 5.5, 9.1;
    b << -1.0, -0.8, -0.3, 0.2, 0.6, 1.0;
    c << -9.1, -5.5, -2.0, 0.1, 1.3, 4.0;

    idx_a = find_cutting_point_index(a);
    idx_b = find_cutting_point_index(b);
    idx_c = find_cutting_point_index(c);

    CHECK(idx_a == 4);
    CHECK(idx_b == 2);
    CHECK(idx_c == 1);
}

TEST_CASE("Sort PCA scores and data matrix", "[sorting_by_pca]")
{
    Eigen::VectorXd _a(7), _b(6), _c(6), a(7), b(6), c(6);
    Eigen::MatrixXd _x(7, 3), _y(6, 3), _z(6, 3), x(7, 3), y(6, 3), z(6, 3);

    _a << 0.8, 9.1, 2.0, 5.5, -4.0, -1.3, 0.1;
    _b << 1.0, 0.2, -0.3, -0.8, 0.6, -1.0;
    _c << -9.1, -5.5, -2.0, 0.1, 1.3, 4.0;

    _x << 3, 1, 2, // 3
        4, 5, 1,   // 6
        4, 9, 9,   // 4
        1, 2, 5,   // 5
        4, 2, 7,   // 0
        0, 7, 8,   // 1
        1, 0, 2;   // 2

    _y << 3, 1, 2, // 5
        4, 5, 1,   // 3
        4, 9, 9,   // 2
        1, 2, 5,   // 1
        4, 2, 7,   // 4
        0, 7, 8;   // 0

    _z = _y;

    sort_data_by_pca_score(_x, _a, x, a);
    sort_data_by_pca_score(_y, _b, y, b);
    sort_data_by_pca_score(_z, _c, z, c);

    CHECK((x.row(0)(0) == 4 && x.row(0)(1) == 2 && x.row(0)(2) == 7));
    CHECK((x.row(1)(0) == 0 && x.row(1)(1) == 7 && x.row(1)(2) == 8));
    CHECK((x.row(2)(0) == 1 && x.row(2)(1) == 0 && x.row(2)(2) == 2));
    CHECK((x.row(3)(0) == 3 && x.row(3)(1) == 1 && x.row(3)(2) == 2));
    CHECK((x.row(4)(0) == 4 && x.row(4)(1) == 9 && x.row(4)(2) == 9));
    CHECK((x.row(5)(0) == 1 && x.row(5)(1) == 2 && x.row(5)(2) == 5));
    CHECK((x.row(6)(0) == 4 && x.row(6)(1) == 5 && x.row(6)(2) == 1));

    CHECK((y.row(0)(0) == 0 && y.row(0)(1) == 7 && y.row(0)(2) == 8));
    CHECK((y.row(1)(0) == 1 && y.row(1)(1) == 2 && y.row(1)(2) == 5));
    CHECK((y.row(2)(0) == 4 && y.row(2)(1) == 9 && y.row(2)(2) == 9));
    CHECK((y.row(3)(0) == 4 && y.row(3)(1) == 5 && y.row(3)(2) == 1));
    CHECK((y.row(4)(0) == 4 && y.row(4)(1) == 2 && y.row(4)(2) == 7));
    CHECK((y.row(5)(0) == 3 && y.row(5)(1) == 1 && y.row(5)(2) == 2));

    CHECK((z.row(0)(0) == 3 && z.row(0)(1) == 1 && z.row(0)(2) == 2));
    CHECK((z.row(1)(0) == 4 && z.row(1)(1) == 5 && z.row(1)(2) == 1));
    CHECK((z.row(2)(0) == 4 && z.row(2)(1) == 9 && z.row(2)(2) == 9));
    CHECK((z.row(3)(0) == 1 && z.row(3)(1) == 2 && z.row(3)(2) == 5));
    CHECK((z.row(4)(0) == 4 && z.row(4)(1) == 2 && z.row(4)(2) == 7));
    CHECK((z.row(5)(0) == 0 && z.row(5)(1) == 7 && z.row(5)(2) == 8));
}

TEST_CASE("Cut large uneven scores at the gap", "[cutting_point]")
{
    // Big enough to overflow an int w1 * w2.
    const int n = 100000;
    Eigen::VectorXd scores(n);
    for (int i = 0; i < n; ++i)
        scores(i) = i < n / 10 ? i * 1e-4 : 100 + i * 1e-4;

    CHECK(find_cutting_point_index(scores) == n / 10 - 1);
}

TEST_CASE("Red and blue split into red and blue", "[partition]")
{
    std::vector<PixelSubset> subsets(1);
    subsets[0].data.resize(64, 3);
    for (int i = 0; i < 64; ++i)
        subsets[0].data.row(i) = i % 8 < 4 ? Eigen::RowVector3d(255, 0, 0) : Eigen::RowVector3d(0, 0, 255);

    partition(subsets);

    REQUIRE(subsets.size() == 2);
    for (const PixelSubset &subset : subsets)
    {
        CHECK(subset.data.rows() == 32);
        CHECK(subset.data.colwise().minCoeff() == subset.data.colwise().maxCoeff());
    }
}

TEST_CASE("A single color is never split", "[partition]")
{
    std::vector<PixelSubset> subsets(1);
    subsets[0].data = MatrixRgb::Constant(16, 3, 30);

    partition(subsets);

    CHECK(subsets.size() == 1);
}

TEST_CASE("Find closest pixel value", "[closest_pixel]")
{
    Pixel p(3);
    Pixel p1(3), p2(3), p3(3);
    std::vector<Pixel> palette;

    p1 << 255, 0, 0;
    p2 << 0, 102, 0;
    p3 << 204, 255, 204;

    palette.emplace_back(p1);
    palette.emplace_back(p2);
    palette.emplace_back(p3);

    SECTION("Find closest pixel value to rgb(255, 0, 127)")
    {
        p << 255, 0, 127;

        Pixel result = find_closest_pixel_value(p, palette);
        CHECK(result == palette[0]);
    }
}

TEST_CASE("Get reduced palette", "[reduce_palette]")
{
    std::vector<PixelSubset> subsets(2);
    subsets[0].data.resize(2, 3);
    subsets[0].data << 40, 50, 40,
        60, 100, 60;
    subsets[1].data = subsets[0].data;

    std::vector<Pixel> palette = get_reduced_palette(subsets);

    REQUIRE(palette.size() == 2);
    CHECK(palette[0][0] == 50);
    CHECK(palette[0][1] == 75);
    CHECK(palette[0][2] == 50);
}

TEST_CASE("Palette squares are added below the image", "[append_palette]")
{
    const std::vector<Pixel> palette = {Eigen::RowVector3d(255, 0, 0), Eigen::RowVector3d(0, 0, 255)};

    // Wide: two 2px squares, centered. Narrow: one 1px square per row.
    for (unsigned width : {16u, 1u})
    {
        unsigned height = 3;
        MatrixRgb image = MatrixRgb::Zero(width * height, 3);

        append_palette(image, width, height, palette);

        const unsigned side = width == 16 ? 2 : 1;
        CHECK(height == 5); // one row of 2px squares, or two rows of 1px
        REQUIRE(image.rows() == width * height);
        CHECK(image.topRows(width * 3).isZero());

        const unsigned first = width == 16 ? 3 * width + 6 : 3;
        const unsigned second = width == 16 ? first + side : 4;
        CHECK(image.row(first) == palette[1]); // darkest first: blue, then red
        CHECK(image.row(second) == palette[0]);
    }
}
