#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "image.h"
#include "lodepng.h"

TEST_CASE("Import .png and convert to Eigen Matrix", "[png_import]")
{
    const std::vector<unsigned char> rgb = {195, 134, 81, 178, 139, 80, 1, 2, 3,
                                            4, 5, 6, 7, 8, 9, 200, 195, 198};
    REQUIRE(lodepng::encode("import_test.png", rgb, 3, 2, LCT_RGB) == 0);

    unsigned width, height;
    MatrixRgb mat = import_png_as_matrix("import_test.png", width, height);

    CHECK(width == 3);
    CHECK(height == 2);
    REQUIRE(mat.rows() == 6);
    for (unsigned i = 0; i < rgb.size(); ++i)
    {
        CHECK(mat(i / 3, i % 3) == rgb[i]);
    }
}

TEST_CASE("Convert Eigen matrix to vector<unsigned char>", "[matrix_to_vector]")
{
    MatrixRgb m(7, 3);
    m << 3, 1, 2,
        4, 5, 1,
        4, 9, 9,
        1, 2, 5,
        4, 2, 7,
        0, 7, 8,
        1, 0, 2;

    std::vector<unsigned char> v = to_char_vector(m);

    for (unsigned i = 0; i < v.size(); ++i)
    {
        CHECK(static_cast<double>(v[i]) == m.row(static_cast<int>(i / 3))(i % 3));
    }
}

TEST_CASE("Loading a missing file throws", "[png_import]")
{
    unsigned width, height;
    CHECK_THROWS_AS(import_png_as_matrix("does-not-exist.png", width, height), std::runtime_error);
}
