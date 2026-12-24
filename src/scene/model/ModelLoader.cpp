#include "scene/model/ModelLoader.h"

#include <filesystem>
#include <stdexcept>
#include <unordered_map>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

namespace {
Material toMaterial(const tinyobj::material_t* source) {
    Material material;
    if (!source)
        return material;
    material.albedo = {source->diffuse[0], source->diffuse[1], source->diffuse[2]};
    material.roughness = 1.0f - source->shininess / (source->shininess + 1.0f);
    if (source->illum == 5 || source->illum == 7 || source->illum == 9)
        material.type = Material::METAL;
    return material;
}
}

Model ModelLoader::load(const std::string& path) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn;
    std::string err;
    const std::filesystem::path source(path);
    const std::string baseDir = source.has_parent_path() ? source.parent_path().string() + "/" : "";
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err,
                          path.c_str(), baseDir.c_str(), true))
        throw std::runtime_error("Could not load OBJ '" + path + "': " + err);

    Model model;
    model.sourcePath = source.lexically_normal().string();
    model.name = source.stem().string();
    for (const tinyobj::shape_t& shape : shapes) {
        std::unordered_map<int, size_t> meshByMaterial;
        size_t indexOffset = 0;
        for (size_t face = 0; face < shape.mesh.num_face_vertices.size(); ++face) {
            const size_t faceSize = shape.mesh.num_face_vertices[face];
            if (faceSize != 3)
                throw std::runtime_error("OBJ triangulation failed for '" + path + "'");
            const int materialId = face < shape.mesh.material_ids.size() ? shape.mesh.material_ids[face] : -1;
            auto [entry, inserted] = meshByMaterial.emplace(materialId, model.meshes.size());
            if (inserted) {
                Mesh mesh;
                mesh.material = materialId >= 0 && static_cast<size_t>(materialId) < materials.size()
                    ? toMaterial(&materials[materialId]) : toMaterial(nullptr);
                model.meshes.push_back(std::move(mesh));
            }
            Mesh& mesh = model.meshes[entry->second];
            for (size_t corner = 0; corner < faceSize; ++corner) {
                const tinyobj::index_t& index = shape.mesh.indices[indexOffset + corner];
                if (index.vertex_index < 0 || static_cast<size_t>(index.vertex_index) * 3 + 2 >= attrib.vertices.size())
                    throw std::runtime_error("OBJ contains an invalid vertex index: " + path);
                Vertex vertex{};
                vertex.position = {attrib.vertices[3 * index.vertex_index], attrib.vertices[3 * index.vertex_index + 1], attrib.vertices[3 * index.vertex_index + 2]};
                if (index.normal_index >= 0 && static_cast<size_t>(index.normal_index) * 3 + 2 < attrib.normals.size())
                    vertex.normal = {attrib.normals[3 * index.normal_index], attrib.normals[3 * index.normal_index + 1], attrib.normals[3 * index.normal_index + 2]};
                if (index.texcoord_index >= 0 && static_cast<size_t>(index.texcoord_index) * 2 + 1 < attrib.texcoords.size())
                    vertex.uv = {attrib.texcoords[2 * index.texcoord_index], attrib.texcoords[2 * index.texcoord_index + 1]};
                mesh.indices.push_back(static_cast<uint32_t>(mesh.vertices.size()));
                mesh.vertices.push_back(vertex);
            }
            indexOffset += faceSize;
        }
    }
    if (model.meshes.empty())
        throw std::runtime_error("OBJ has no triangle geometry: " + path);
    return model;
}
