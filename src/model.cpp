#include "model.h"

#include "imgui.h"
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <filesystem>
#include <iostream>
#include <string>

#include "stbi_image.h"

namespace fs = std::filesystem;

#define flags                                                                  \
  aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |                    \
      aiProcess_GenNormals | aiProcess_CalcTangentSpace |                      \
      aiProcess_ImproveCacheLocality | aiProcess_RemoveRedundantMaterials |    \
      aiProcess_ValidateDataStructure | aiProcess_SortByPType |                \
      aiProcess_FlipUVs

Model::Model(MAI::Renderer *ren, const char *filename, const char *dir)
    : ren(ren) {

  const aiScene *scene = aiImportFile(filename, flags);

  meshes.reserve(scene->mNumMeshes);

  for (uint32_t m = 0; m < scene->mNumMeshes; m++) {
    const aiMesh *mesh = scene->mMeshes[m];
    std::vector<MeshVertex> vertices;
    std::vector<uint32_t> indices;
    vertices.reserve(mesh->mNumVertices);
    indices.reserve(3 * mesh->mNumFaces);
    for (uint32_t i = 0; i < mesh->mNumVertices; i++) {
      const aiVector3D p = mesh->mVertices[i];
      const aiVector3D n = mesh->mNormals[i];
      const aiVector3D t = mesh->mTextureCoords[0] ? mesh->mTextureCoords[0][i]
                                                   : aiVector3D(0.0f);
      const aiVector3D tangent = mesh->mTangents[i];
      const aiVector3D biTangent = mesh->mBitangents[i];

      vertices.emplace_back(MeshVertex{
          .pos = glm::vec3(p.x, p.y, p.z),
          .norm = glm::vec3(n.x, n.y, n.z),
          .uv = glm::vec2(t.x, t.y),
          .tangent = glm::vec3(tangent.x, tangent.y, tangent.z),
          .bitangent = glm::vec3(biTangent.x, biTangent.y, biTangent.z),
      });
    }

    for (uint32_t i = 0; i < mesh->mNumFaces; i++)
      for (uint32_t j = 0; j < mesh->mFaces[i].mNumIndices; j++)
        indices.emplace_back(mesh->mFaces[i].mIndices[j]);

    MAI::Buffer *vertexBuff = ren->createBuffer({
        .usage = MAI::Storage_Buffer,
        .storage = MAI::StorageType_Device,
        .size = sizeof(MeshVertex) * vertices.size(),
        .data = vertices.data(),
    });

    MAI::Buffer *indexBuffer = ren->createBuffer({
        .usage = MAI::IndexBuffer,
        .storage = MAI::StorageType_Device,
        .size = sizeof(uint32_t) * indices.size(),
        .data = indices.data(),
    });

    meshes.emplace_back(Mesh{
        .vertexBuff = vertexBuff,
        .indexBuffer = indexBuffer,
        .indicesSize = (uint32_t)indices.size(),
    });
  }

  modelPerFrameBuffer = ren->createBuffer({
      .usage = MAI::Uniform_Buffer,
      .storage = MAI::HostVisible,
      .size = sizeof(ModelPerFrameData),
  });

  std::string path;
  if (dir)
    path = dir;
  else {
    path = filename;
    path = path.substr(0, path.find_last_of('/') + 1);
    path += "/textures/";
  }

  for (uint32_t i = 0; i < scene->mNumMaterials; i++) {
    const aiMaterial *mat = scene->mMaterials[i];
    prepareTextures(path.c_str(), mat);
  }

  aiReleaseImport(scene);
  preparePipeline();
}

void Model::modelBeforeDraw(MAI::CommandBuffer *buff) {
  if (textures.albedo)
    modelPerFrameData.albedo = textures.albedo->getIndex();
  if (textures.normal)
    modelPerFrameData.normal = textures.normal->getIndex();
  if (textures.ao)
    modelPerFrameData.ao = textures.ao->getIndex();
  if (textures.metalroughness)
    modelPerFrameData.metalRoughness = textures.metalroughness->getIndex();
  if (textures.emissive)
    modelPerFrameData.emissive = textures.emissive->getIndex();

  buff->update(modelPerFrameBuffer, &modelPerFrameData,
               sizeof(ModelPerFrameData));
}

void Model::modelGui() {
  if (const ImGuiViewport *v = ImGui::GetMainViewport()) {
    ImGui::SetNextWindowPos(
        {v->WorkPos.x + v->WorkSize.x - 15.0f, v->WorkPos.y + 100.0f},
        ImGuiCond_Always, {1.0f, 0.0f});

    ImGui::SetNextWindowSize({v->WorkSize.x * 0.3f, 0}, ImGuiCond_Always);
  }
  ImGui::Begin("Model");
  ImGui::InputFloat3("Model Color", glm::value_ptr(modelPerFrameData.color));

  ImVec2 size = ImVec2(100, 100);
  ImGui::NewLine();
  const int column = 3;
  ImGui::BeginTable("Textures", column);

  auto drawTex = [&](auto tex) {
    if (tex) {
      ImGui::TableNextColumn();
      ImGui::Image(tex->getIndex(), size);
    }
  };

  drawTex(textures.albedo);
  drawTex(textures.normal);
  drawTex(textures.ao);
  drawTex(textures.metalroughness);
  drawTex(textures.emissive);

  ImGui::EndTable();

  ImGui::End();
}

void Model::preparePipeline() {
  MAI::Shader *vert = ren->createShader(SHADERS_PATH "model.vert");
  MAI::Shader *frag = ren->createShader(SHADERS_PATH "model.frag");
  pipeline = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = VK_FORMAT_D32_SFLOAT,
      .cullMode = MAI::CullMode::Back,
  });
  delete vert;
  delete frag;
}

void Model::draw(const ModelDrawInfo &info) {

  info.buff->bindPipeline(pipeline);
  glm::mat4 model = glm::mat4(1.0f);
  model *= info.model;
  model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
  model = glm::rotate(model, glm::radians((float)glfwGetTime() * 50),
                      glm::vec3(0.0f, 0.0f, 1.0f));

  for (auto &mesh : meshes) {
    struct PushConstant {
      glm::mat4 proj;
      glm::mat4 view;
      glm::mat4 model;
      uint64_t vertices;
      uint64_t modelPerFrame;
    } pc{
        .proj = info.proj,
        .view = info.view,
        .model = model,
        .vertices = ren->gpuAddress(mesh.vertexBuff),
        .modelPerFrame = ren->gpuAddress(modelPerFrameBuffer),
    };
    info.buff->cmdPushConstant(&pc);
    info.buff->bindIndexBuffer(mesh.indexBuffer, 0, MAI::Uint32);
    info.buff->cmdDrawIndex(mesh.indicesSize);
  }
}

MAI::Texture *Model::loadTexture(const char *filename) {
  int w, h;
  const stbi_uc *pixels = stbi_load(filename, &w, &h, nullptr, 4);
  if (!pixels) {
    std::cerr << "failed to load texture at: " << filename << std::endl;
    return nullptr;
  }

  MAI::Texture *texture = ren->createImage({
      .type = MAI::TextureType_2D,
      .format = MAI::Format_RGBA_S8,
      .dimensions = {(uint32_t)w, (uint32_t)h},
      .data = pixels,
      .usage = MAI::Sampled_Bit,
  });

  return texture;
}

void Model::prepareTextures(const char *dir, const aiMaterial *mat) {

  aiString str;

  // diffuse
  mat->GetTexture(aiTextureType_DIFFUSE, 0, &str);
  if (!str.Empty()) {
    std::string path = dir;
    path += str.C_Str();
    textures.albedo = loadTexture(path.c_str());
  }

  // normals
  mat->GetTexture(aiTextureType_NORMALS, 0, &str);
  if (!str.Empty()) {
    std::string path = dir;
    path += str.C_Str();
    textures.normal = loadTexture(path.c_str());
  }

  // ao
  mat->GetTexture(aiTextureType_AMBIENT_OCCLUSION, 0, &str);
  if (!str.Empty()) {
    std::string path = dir;
    path += str.C_Str();
    textures.ao = loadTexture(path.c_str());
  }

  // metalic roughness
  mat->GetTexture(aiTextureType_GLTF_METALLIC_ROUGHNESS, 0, &str);
  if (!str.Empty()) {
    std::string path = dir;
    path += str.C_Str();
    textures.metalroughness = loadTexture(path.c_str());
  }

  // emissive
  mat->GetTexture(aiTextureType_EMISSIVE, 0, &str);
  if (!str.Empty()) {
    std::string path = dir;
    path += str.C_Str();
    textures.emissive = loadTexture(path.c_str());
  }
}

Model::~Model() {

  for (auto &mesh : meshes) {
    delete mesh.indexBuffer;
    delete mesh.vertexBuff;
  }

  delete modelPerFrameBuffer;
  delete pipeline;
  // textures
  if (textures.ao)
    delete textures.ao;
  if (textures.albedo)
    delete textures.albedo;
  if (textures.normal)
    delete textures.normal;
  if (textures.metalroughness)
    delete textures.metalroughness;
  if (textures.emissive)
    delete textures.emissive;
}
