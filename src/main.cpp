#include "pch/cqt_pch.h"

#include "shared.h"
#include "image.h"
#include "quantization.h"

int execute(Options &options)
{
    MatrixRgb matrixRgb = import_png_as_matrix(options.filename.c_str(), options.width, options.height);

    quantize(matrixRgb, options);

    return write_image_to_file(options.outputFileName.c_str(), matrixRgb, options.width, options.height);
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: cq <path-to-image.png> <number-of-colors>\n";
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
        return execute(options);
    }
    catch (const std::runtime_error &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
