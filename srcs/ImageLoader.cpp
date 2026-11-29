// Copyright [2026] yyamasak
// clang-format off
#include <glad/glad.h>
// clang-format on
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "custom/ImageLoader.hpp"

namespace ft_image {

static const int32_t kMaxSize = 16384;

static uint32_t readU32(const unsigned char* p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
         (static_cast<uint32_t>(p[2]) << 16) |
         (static_cast<uint32_t>(p[3]) << 24);
}

static int32_t readI32(const unsigned char* p) {
  return static_cast<int32_t>(readU32(p));
}

static uint16_t readU16(const unsigned char* p) {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

ImageData loadImage(const std::string& image_path) {
  std::ifstream file(image_path, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("texture file not found: " + image_path);
  }

  unsigned char fileHeader[14];
  file.read(reinterpret_cast<char*>(fileHeader), 14);
  if (!file || fileHeader[0] != 'B' || fileHeader[1] != 'M') {
    throw std::runtime_error("texture is not a BMP: " + image_path);
  }
  uint32_t dataOffset = readU32(fileHeader + 10);

  unsigned char dibSizeBytes[4];
  file.read(reinterpret_cast<char*>(dibSizeBytes), 4);
  if (!file) {
    throw std::runtime_error("failed to read texture DIB header: " +
                             image_path);
  }
  uint32_t dibSize = readU32(dibSizeBytes);
  if (dibSize < 40 || dibSize > 1024) {
    throw std::runtime_error("texture has unsupported DIB header: " +
                             image_path);
  }

  std::vector<unsigned char> dib(dibSize - 4);
  file.read(reinterpret_cast<char*>(dib.data()), dibSize - 4);
  if (!file) {
    throw std::runtime_error("failed to read texture DIB header: " +
                             image_path);
  }

  int32_t w = readI32(dib.data());
  int32_t h = readI32(dib.data() + 4);
  uint16_t bpp = readU16(dib.data() + 10);
  uint32_t compression = readU32(dib.data() + 12);

  if (w <= 0 || w > kMaxSize || h == 0 || h > kMaxSize || h < -kMaxSize) {
    throw std::runtime_error("texture has invalid dimensions: " + image_path);
  }
  if (bpp != 24 && bpp != 32) {
    throw std::runtime_error("texture has unsupported bpp (" +
                             std::to_string(bpp) + "): " + image_path);
  }

  bool standardMasks = compression == 3 && bpp == 32 && dibSize >= 56 &&
                       readU32(dib.data() + 36) == 0x00FF0000 &&
                       readU32(dib.data() + 40) == 0x0000FF00 &&
                       readU32(dib.data() + 44) == 0x000000FF;
  if (compression != 0 && !standardMasks) {
    throw std::runtime_error("texture has unsupported compression: " +
                             image_path);
  }

  ImageData imgData;
  imgData.width = w;
  imgData.bpp = bpp;
  bool topDown = (h < 0);
  imgData.height = topDown ? -h : h;
  int channels = bpp / 8;

  int rowSize = ((imgData.width * channels) + 3) & ~3;
  int rawSize = rowSize * imgData.height;

  file.seekg(dataOffset, std::ios::beg);
  std::vector<unsigned char> raw(rawSize);
  file.read(reinterpret_cast<char*>(raw.data()), rawSize);
  if (!file) {
    throw std::runtime_error("failed to read texture pixels: " + image_path);
  }

  std::vector<unsigned char> pixels(static_cast<size_t>(imgData.width) *
                                    imgData.height * channels);
  for (int y = 0; y < imgData.height; ++y) {
    int srcRow = topDown ? (imgData.height - 1 - y) : y;
    std::memcpy(&pixels[static_cast<size_t>(y) * imgData.width * channels],
                &raw[static_cast<size_t>(srcRow) * rowSize],
                static_cast<size_t>(imgData.width) * channels);
  }

  imgData.format = (channels == 4) ? GL_BGRA : GL_BGR;
  imgData.internalFormat = (channels == 4) ? GL_RGBA : GL_RGB;
  imgData.data = std::move(pixels);
  return imgData;
}

}  // namespace ft_image
