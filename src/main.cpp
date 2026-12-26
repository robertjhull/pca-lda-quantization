#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "image.h"
#include "quantization.h"

int main(int argc, char *argv[])
{
    const bool showPalette = argc == 4 && std::string(argv[3]) == "--palette";

    if (argc != 3 && !showPalette)
    {
        std::cerr << "Usage: cq <path-to-image.png> <number-of-colors> [--palette]\n";
        return 1;
    }

    std::string imagePath = argv[1];
    char *end = nullptr;
    long numberOfColors = std::strtol(argv[2], &end, 10);

    if (end == argv[2] || *end != '\0' || numberOfColors < 1 || numberOfColors > 256)
    {
        std::cerr << "Invalid number of colors. It must be a whole number from 1 to 256.\n";
        return 1;
    }

    Options options{imagePath, static_cast<unsigned>(numberOfColors), "output.png"};
    try
    {
        MatrixRgb image = import_png_as_matrix(options.filename.c_str(), options.width, options.height);

        const std::vector<Pixel> palette = quantize(image, options);

        if (showPalette)
            append_palette(image, options.width, options.height, palette);

        return write_image_to_file(options.outputFileName.c_str(), image, options.width, options.height);
    }
    catch (const std::runtime_error &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
