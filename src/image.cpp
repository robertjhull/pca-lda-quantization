#include <cassert>
#include <iostream>
#include <stdexcept>

#include "image.h"
#include "lodepng.h"

// Flatten the image by concatenating the RGB values of each pixel row-wise, resulting in
// a matrix where each row represents a pixel and each column represents a color channel.
MatrixRgb to_matrix(const std::vector<unsigned char> &rgbImage)
{
    Eigen::Map<const MatrixXuc> result(rgbImage.data(), rgbImage.size() / 3, 3);

    return result.cast<double>();
}

MatrixRgb import_png_as_matrix(const char *filename, unsigned &width, unsigned &height)
{
    std::vector<unsigned char> image; // 3 bytes per pixel (no alpha), ordered RGBRGB...

    unsigned error = lodepng::decode(image, width, height, filename, LCT_RGB);

    if (error)
    {
        throw std::runtime_error(std::string("Could not load ") + filename + ": " + lodepng_error_text(error));
    }

    return to_matrix(image);
}

std::vector<unsigned char> to_char_vector(MatrixRgb &matrixRgb)
{
    MatrixXuc mappedMatrix = matrixRgb.cast<unsigned char>();
    std::vector<unsigned char> result(mappedMatrix.data(), mappedMatrix.data() + mappedMatrix.size());
    return result;
}

int write_image_to_file(const char *filename, MatrixRgb &matrixRgb, unsigned width, unsigned height)
{
    assert(matrixRgb.rows() == width * height && "Image dimensions do not match!");

    unsigned error = lodepng::encode(filename, to_char_vector(matrixRgb), width, height, LCT_RGB);

    if (error)
    {
        std::cout << "encoder error " << error << ": " << lodepng_error_text(error) << std::endl;
        return 1;
    }

    return 0;
}
