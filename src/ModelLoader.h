#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

struct MeshData {
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> normals;
    std::vector<GLuint>    indices;
};

class ModelLoader {
public:
    /// Load a single mesh from .obj file via Assimp
    static MeshData load(const std::string& filePath);

    /// Load with specific options
    static MeshData loadWithOptions(const std::string& filePath,
                                     bool triangulate = true,
                                     bool joinIdenticalVertices = true);

    /// Verify topology match between base and target
    static bool verifyTopology(const MeshData& base, const MeshData& target,
                               const std::string& targetName = "");

    /// Print first N vertices for base vs target comparison (debug)
    static void compareVertices(const MeshData& base, const MeshData& target,
                                const std::string& targetName, int count = 5);

    /// Compute deltas: target - base. Returns vec4 where w=0 (SSBO padding).
    /// std430 layout aligns vec3 at 16 bytes (same as vec4), so we must pad.
    static std::vector<glm::vec4> computeDeltasVec4(const MeshData& base,
                                                      const MeshData& target);

    /// Convert vec3 vertices to vec4 with w=0 for correct SSBO alignment
    static std::vector<glm::vec4> toVec4(const std::vector<glm::vec3>& in);
};
