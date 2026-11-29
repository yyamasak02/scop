// Copyright [2026] yyamasak
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "custom/Vec.hpp"

constexpr int kVertexStride = 8;

struct ObjData {
  std::vector<float> vertices;
  int vertexCount = 0;
};

class WaveFrontObjectLoader {
 public:
  static ObjData load(const std::string& path);

 private:
  WaveFrontObjectLoader() = delete;

  static int faceAxis(const std::vector<ft_math::Vec3>& pos,
                      const std::vector<int>& face, float* sign);
};
