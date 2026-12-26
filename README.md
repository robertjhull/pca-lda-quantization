# Color Quantization Tool

Reduces amount of colors in an image while attempting to retain image quality.

![before](https://github.com/robertjhull/color-quantization-tool/assets/67487694/d73da1f7-a2a8-4503-9304-fe0c31e9693a)
![after](https://github.com/robertjhull/color-quantization-tool/assets/67487694/23fabb41-8f76-4e5c-ad41-49ab1b6e8ff9)

## Building

Requires CMake 3.14+, a C++17 compiler and Git.

```bash
git clone https://github.com/robertjhull/color-quantization
cd color-quantization
cmake -B build
cmake --build build
```

## Running

Pass a PNG and the number of colors (1 to 256). The result is saved as `output.png` in the current directory.

```bash
./build/cq image.png 8
```
