#include "ModelLoader.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <stdexcept>
#include <cstdio>

MeshData ModelLoader::load(const std::string& filePath) {
    return loadWithOptions(filePath, true, true);
}

MeshData ModelLoader::loadWithOptions(const std::string& filePath,
                                       bool triangulate,
                                       bool joinIdenticalVertices) {
    Assimp::Importer importer;

    unsigned int flags = aiProcess_GenSmoothNormals;
    if (triangulate)           flags |= aiProcess_Triangulate;
    if (joinIdenticalVertices) flags |= aiProcess_JoinIdenticalVertices;
    flags |= aiProcess_FlipUVs;
    flags |= aiProcess_CalcTangentSpace;

    const aiScene* scene = importer.ReadFile(filePath, flags);
    if (!scene || !scene->HasMeshes()) {
        throw std::runtime_error("Assimp 加载失败: " + filePath +
                                 "\n  错误: " + importer.GetErrorString());
    }

    // Use the first mesh
    const aiMesh* mesh = scene->mMeshes[0];
    printf("  [模型加载] '%s': %u 顶点, %u 面\n",
           fs::path(filePath).filename().string().c_str(),
           mesh->mNumVertices, mesh->mNumFaces);

    MeshData result;

    // Vertices
    result.vertices.reserve(mesh->mNumVertices);
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        result.vertices.emplace_back(
            mesh->mVertices[i].x,
            mesh->mVertices[i].y,
            mesh->mVertices[i].z
        );
    }

    // Normals
    if (mesh->HasNormals()) {
        result.normals.reserve(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            result.normals.emplace_back(
                mesh->mNormals[i].x,
                mesh->mNormals[i].y,
                mesh->mNormals[i].z
            );
        }
    }

    // Indices
    result.indices.reserve(mesh->mNumFaces * 3);
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            result.indices.push_back(face.mIndices[j]);
        }
    }

    return result;
}

bool ModelLoader::verifyTopology(const MeshData& base, const MeshData& target,
                                  const std::string& targetName) {
    if (base.vertices.size() != target.vertices.size()) {
        fprintf(stderr, "[拓扑错误] %s: 顶点数不匹配! "
                "基础=%zu vs 目标=%zu\n",
                targetName.c_str(), base.vertices.size(), target.vertices.size());
        return false;
    }
    if (base.indices.size() != target.indices.size()) {
        fprintf(stderr, "[拓扑错误] %s: 索引数不匹配! "
                "基础=%zu vs 目标=%zu\n",
                targetName.c_str(), base.indices.size(), target.indices.size());
        return false;
    }
    return true;
}

void ModelLoader::compareVertices(const MeshData& base, const MeshData& target,
                                   const std::string& targetName, int count) {
    printf("[顶点对比] 基础 vs '%s' (前%d个顶点):\n",
           targetName.c_str(), count);
    int n = std::min(count, (int)base.vertices.size());
    for (int i = 0; i < n; ++i) {
        const auto& b = base.vertices[i];
        const auto& t = target.vertices[i];
        glm::vec3 delta = t - b;
        printf("  v[%d]  基础:(%+.6f, %+.6f, %+.6f)  目标:(%+.6f, %+.6f, %+.6f)  "
               "偏移:(%+.6f, %+.6f, %+.6f)  长度=%.6f\n",
               i, b.x, b.y, b.z, t.x, t.y, t.z,
               delta.x, delta.y, delta.z, glm::length(delta));
    }
}

std::vector<glm::vec4> ModelLoader::computeDeltasVec4(const MeshData& base,
                                                        const MeshData& target) {
    if (base.vertices.size() != target.vertices.size()) {
        throw std::runtime_error("computeDeltasVec4: vertex count mismatch");
    }
    std::vector<glm::vec4> deltas;
    deltas.reserve(base.vertices.size());
    for (size_t i = 0; i < base.vertices.size(); ++i) {
        glm::vec3 d = target.vertices[i] - base.vertices[i];
        deltas.emplace_back(d.x, d.y, d.z, 0.0f);  // w=0 padding for SSBO
    }
    return deltas;
}

std::vector<glm::vec4> ModelLoader::toVec4(const std::vector<glm::vec3>& in) {
    std::vector<glm::vec4> out;
    out.reserve(in.size());
    for (const auto& v : in) {
        out.emplace_back(v.x, v.y, v.z, 0.0f);
    }
    return out;
}
