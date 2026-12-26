# PCA + LDA Quantization 

Reduces amount of colors in an image while attempting to retain image quality.

**Original**

![Two parrots, original photo](images/parrots.png)

**16 colors**

![The same photo reduced to 16 colors, with the palette below](images/parrots-16.png)

**8 colors**

![The same photo reduced to 8 colors, with the palette below](images/parrots-8.png)

## Building

Requires CMake 3.14+, a C++17 compiler and Git.

```bash
git clone https://github.com/robertjhull/color-quantization
cd color-quantization
cmake -B build
cmake --build build
```

## Running

Pass a PNG and the number of colors (1 to 256). Add `--palette` to show the palette as color squares below the image. The result is saved as `output.png` in the current directory.

```bash
./build/cq images/parrots.png 16 --palette
```
