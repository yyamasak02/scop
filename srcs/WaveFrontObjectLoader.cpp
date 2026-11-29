// Copyright [2026] yyamasak
#include "custom/WaveFrontObjectLoader.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "custom/Vec.hpp"

using ft_math::Vec3;

int WaveFrontObjectLoader::faceAxis(const std::vector<Vec3>& pos,
                                    const std::vector<int>& face,
                                    float* sign) {
  const Vec3 n =
      ft_math::cross(pos[face[1]] - pos[face[0]], pos[face[2]] - pos[face[0]]);
  const float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
  if (ax > ay && ax > az) {
    *sign = n.x < 0.0f ? -1.0f : 1.0f;
    return 0;
  }
  if (ay > az) {
    *sign = n.y < 0.0f ? -1.0f : 1.0f;
    return 1;
  }
  *sign = n.z < 0.0f ? -1.0f : 1.0f;
  return 2;
}

ObjData WaveFrontObjectLoader::load(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open())
    throw std::runtime_error("Cannot open OBJ file: " + path);

  std::vector<Vec3> positions;
  std::vector<std::vector<int>> faces;
  std::string line;
  while (std::getline(file, line)) {
    std::istringstream ss(line);
    std::string type;
    ss >> type;
    if (type == "v") {
      float x, y, z;
      if (!(ss >> x >> y >> z) || !std::isfinite(x) || !std::isfinite(y) ||
          !std::isfinite(z))
        throw std::runtime_error("Invalid vertex: " + line);
      positions.push_back(Vec3(x, y, z));
    } else if (type == "f") {
      std::vector<int> face;
      long long index;
      while (ss >> index) {
        if (index < 1 || index > static_cast<long long>(positions.size()))
          throw std::runtime_error("Face index out of range: " + line);
        face.push_back(static_cast<int>(index - 1));
      }
      if (!ss.eof() || face.size() < 3)
        throw std::runtime_error("Invalid face: " + line);
      faces.push_back(face);
    }
  }
  if (faces.empty()) throw std::runtime_error("No faces found: " + path);

  Vec3 lo = positions[0], hi = positions[0];
  for (const Vec3& p : positions) {
    lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z));
    hi = Vec3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z));
  }
  const Vec3 center = (lo + hi) * 0.5f;
  const float extent = std::max({hi.x - lo.x, hi.y - lo.y, hi.z - lo.z});
  const float scale = extent > 0.0f ? 2.0f / extent : 1.0f;
  for (Vec3& p : positions) p = (p - center) * scale;

  ObjData data;
  for (size_t i = 0; i < faces.size(); ++i) {
    const std::vector<int>& face = faces[i];
    float sign = 1.0f;
    const int axis = faceAxis(positions, face, &sign);
    const float grey = 0.5f + static_cast<float>(i % 4) * 0.15f;
    for (size_t k = 1; k + 1 < face.size(); ++k) {
      for (int vi : {face[0], face[k], face[k + 1]}) {
        const Vec3& p = positions[vi];
        float u, v;
        if (axis == 0) {
          u = -sign * p.z;
          v = p.y;
        } else if (axis == 1) {
          u = sign * p.x;
          v = -p.z;
        } else {
          u = sign * p.x;
          v = p.y;
        }
        data.vertices.insert(data.vertices.end(),
                             {p.x, p.y, p.z, grey, grey, grey, u * 0.5f + 0.5f,
                              v * 0.5f + 0.5f});
      }
    }
  }
  data.vertexCount = static_cast<int>(data.vertices.size() / kVertexStride);
  return data;
}
