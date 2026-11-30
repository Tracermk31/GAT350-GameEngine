#include "pch.h"

#include "Model.h"
#include "engine.h"

#include "Resources/ResourceManager.h"

#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>

#define DEFAULT_MATERIAL "Materials/phong.material.json"

namespace ChiefEngine {
	bool Model::Load(const std::string& filename, const Renderer& renderer) {
		Assimp::Importer importer;
		const aiScene* scene = importer.ReadFile(filename,
			aiProcess_Triangulate |
			aiProcess_JoinIdenticalVertices |
			aiProcess_GenSmoothNormals |
			aiProcess_FlipUVs |
			aiProcess_CalcTangentSpace |
			aiProcess_OptimizeMeshes);

		if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
			std::cerr << "Could not load assimp file " << filename << ": " << importer.GetErrorString() << std::endl;

			return false;
		}

		// the root node is scene->mRootNode
		std::string directory = GetParentDirectory(filename) + "/";
		LoadMaterials(scene, directory, renderer);

		ProcessNode(scene->mRootNode, scene, renderer);

		return true;
	}

	void Model::Draw(const Renderer& renderer, const std::vector<resource_t<MaterialInstance>>& overrides) const {
		for (const auto& mesh : m_meshes) {

			uint32_t slot = mesh.materialIndex;
			const MaterialInstance& material = (slot < overrides.size() && overrides[slot]) ? *overrides[slot] : m_materials[slot];

			renderer.SetMaterial(material);

			// the buffers are stored as unique_ptr, so dereference them with *
			renderer.SetVertexBuffer(*mesh.vertexBuffer);
			renderer.SetIndexBuffer(*mesh.indexBuffer);
			renderer.DrawIndex(*mesh.indexBuffer);
		}
	}

	void Model::ProcessNode(aiNode* node, const aiScene* scene, const Renderer& renderer) {
		// process the current node meshes
		// a node only stores mesh indices, the actual meshes are stored in scene->mMeshes
		for (unsigned int index = 0; index < node->mNumMeshes; index++) {
			aiMesh* mesh = scene->mMeshes[node->mMeshes[index]];

			ProcessMesh(mesh, scene, renderer);
		}

		// process the current node children
		for (unsigned int index = 0; index < node->mNumChildren; index++) {
			// the children are stored in node->mChildren, this is recursive so every node in the tree gets processed
			ProcessNode(node->mChildren[index], scene, renderer);
		}
	}

	void Model::ProcessMesh(aiMesh* mesh, const aiScene* scene, const Renderer& renderer) {
		// get model vertex attributes
		std::vector<Vertex> vertices;
		vertices.reserve(mesh->mNumVertices);

		for (unsigned int index = 0; index < mesh->mNumVertices; index++) {
			Vertex vertex;

			// todo: set vertex.position from mesh->mVertices[i] (x, y, z)
			// a mesh always has positions, so no null check is needed
			vertex.position = glm::vec3{ mesh->mVertices[index].x, mesh->mVertices[index].y, mesh->mVertices[index].z };
			// texcoords are optional, use (0, 0) if the mesh doesn't have them
			vertex.uv = (mesh->mTextureCoords[0])
				? glm::vec2{ mesh->mTextureCoords[0][index].x, mesh->mTextureCoords[0][index].y }
				: glm::vec2{ 0, 0 };

			// todo: set vertex.normal from mesh->mNormals[i] (x, y, z)
			// normals are optional, use (0, 0, 0) if mesh->mNormals is null (see texcoord above)
			vertex.normal = (mesh->mNormals)
				? glm::vec3{ mesh->mNormals[index].x, mesh->mNormals[index].y, mesh->mNormals[index].z}
				: glm::vec3{ 0, 0, 0 };

			// todo: set vertex.tangent from mesh->mTangents[i] (x, y, z)
			// tangents are optional, use (0, 0, 0) if mesh->mTangents is null (see texcoord above)
			vertex.tangent = (mesh->mTangents)
				? glm::vec3{ mesh->mTangents[index].x, mesh->mTangents[index].y, mesh->mTangents[index].z }
				: glm::vec3{ 0, 0, 0 };

			vertices.push_back(vertex);
		}

		// get model indices
		// each face is a triangle (aiProcess_Triangulate), each face stores the indices of its vertices
		std::vector<uint32_t> indices;
		indices.reserve(mesh->mNumFaces * 3);

		for (unsigned int outIndex = 0; outIndex < mesh->mNumFaces; outIndex++) {
			const aiFace& face = mesh->mFaces[outIndex];
			for (unsigned int inIndex = 0; inIndex < face.mNumIndices; inIndex++) {
				indices.push_back(face.mIndices[inIndex]);
				// todo: add the face index face.mIndices[j] to indices
			}
		}

		// create the vertex buffer (uploads to the gpu)
		Mesh newMesh;
		newMesh.vertexBuffer = std::make_unique<VertexBuffer>();
		if (!newMesh.vertexBuffer->Create(vertices, renderer)) {
			std::cerr << "Could not create vertex buffer for mesh " << mesh->mName.C_Str() << std::endl;

			return;
		}

		// create the index buffer (uploads to the gpu)
		newMesh.indexBuffer = std::make_unique<IndexBuffer>();
		if (!newMesh.indexBuffer->Create(indices, renderer)) {
			std::cerr << "Could not create index buffer for mesh " << mesh->mName.C_Str() << std::endl;

			return;
		}
		
		newMesh.materialIndex = mesh->mMaterialIndex;
		// todo: add newMesh to m_meshes
		m_meshes.push_back(std::move(newMesh));
		// Mesh holds unique_ptrs so it can't be copied, use std::move(newMesh)
	}

	void Model::LoadMaterials(const aiScene* scene, const std::string& directory, const Renderer& renderer) {
		// every imported material starts from the standard phong material
		auto material = Resources().Get<Material>(DEFAULT_MATERIAL, renderer);

		std::cout << "Loading " << scene->mNumMaterials << " material(s)" << std::endl;

		m_materials.reserve(scene->mNumMaterials);
		for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
			const aiMaterial* source = scene->mMaterials[i];
			MaterialInstance& instance = m_materials.emplace_back(material);

			// base color: gltf uses BASE_COLOR, older formats (obj, fbx) use DIFFUSE
			aiColor4D color;
			if (source->Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS ||
				source->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS) {
				instance.GetData().baseColor = glm::vec4{ color.r, color.g, color.b, color.a };
			}

			// shininess varies a lot between exporters, ignore zero
			float shininess;
			if (source->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 0.0f) {
				instance.GetData().shininess = shininess;
			}

			// base texture
			aiString path;
			if (source->GetTexture(aiTextureType_BASE_COLOR, 0, &path) == AI_SUCCESS ||
				source->GetTexture(aiTextureType_DIFFUSE, 0, &path) == AI_SUCCESS) {
				// embedded textures (glb, some fbx) use paths like "*0" and aren't loaded from disk yet
				if (path.C_Str()[0] == '*') {
					std::cerr << "Embedded textures not supported yet: " << path.C_Str() << std::endl;
				}
				else {
					std::string temp = directory + path.C_Str();
					auto texture = Resources().Get<Texture>(temp, G_Engine().GetRenderer());
					if (!instance.SetTexture("baseMap", texture)) {
						std::cerr << "Material has no base_map slot for texture: " << path.C_Str() << std::endl;
					}
				}
			}

			// Specular
			if (source->GetTexture(aiTextureType_SPECULAR, 0, &path) == AI_SUCCESS) {
				// embedded textures (glb, some fbx) use paths like "*0" and aren't loaded from disk yet
				if (path.C_Str()[0] == '*') {
					std::cerr << "Embedded textures not supported yet: " << path.C_Str() << std::endl;
				}
				else {
					std::string temp = directory + path.C_Str();
					auto texture = Resources().Get<Texture>(temp, G_Engine().GetRenderer());
					if (!instance.SetTexture("specularMap", texture)) {
						std::cerr << "Material has no specularMap slot for texture: " << path.C_Str() << std::endl;
					}
				}
			}

			// Emissive
			if (source->GetTexture(aiTextureType_EMISSION_COLOR, 0, &path) == AI_SUCCESS ||
				source->GetTexture(aiTextureType_EMISSIVE, 0, &path) == AI_SUCCESS) {
				// embedded textures (glb, some fbx) use paths like "*0" and aren't loaded from disk yet
				if (path.C_Str()[0] == '*') {
					std::cerr << "Embedded textures not supported yet: " << path.C_Str() << std::endl;
				}
				else {
					std::string temp = directory + path.C_Str();
					auto texture = Resources().Get<Texture>(temp, G_Engine().GetRenderer());
					if (!instance.SetTexture("emissiveMap", texture)) {
						std::cerr << "Material has no emissiveMap slot for texture: " << path.C_Str() << std::endl;
					}
				}
			}

			// Normal texture
			if (source->GetTexture(aiTextureType_NORMAL_CAMERA, 0, &path) == AI_SUCCESS ||
				source->GetTexture(aiTextureType_NORMALS, 0, &path) == AI_SUCCESS) {
				// embedded textures (glb, some fbx) use paths like "*0" and aren't loaded from disk yet
				if (path.C_Str()[0] == '*') {
					std::cerr << "Embedded textures not supported yet: " << path.C_Str() << std::endl;
				}
				else {
					std::string temp = directory + path.C_Str();
					auto texture = Resources().Get<Texture>(temp, G_Engine().GetRenderer());
					if (!instance.SetTexture("normalMap", texture)) {
						std::cerr << "Material has no normalMap slot for texture: " << path.C_Str() << std::endl;
					}
				}
			}

			// print what was loaded for this slot
			aiString name;
			source->Get(AI_MATKEY_NAME, name);

			instance.SetName(name.C_Str());

			const MaterialData& data = instance.GetData();
			std::cout << "  [" << i << "] " << name.C_Str()
				<< " | color: " << data.baseColor.r << ", " << data.baseColor.g << ", " << data.baseColor.b << ", " << data.baseColor.a
				<< " | shininess: " << data.shininess
				<< " | texture: " << (path.length > 0 ? path.C_Str() : "none")
				<< std::endl;
		}
	}

	void Model::UpdateGui() {
		Resource::UpdateGui();

		ImGui::TextColored({ 0, 1, 0, 1 }, "Meshes");
		ImGui::Separator();
		for (short index = 0; index < m_meshes.size(); index++) {
			ImGui::Text("Mesh [%d]: Material[%d]", index, m_meshes[index].materialIndex);
		}

		ImGui::TextColored({ 0, 1, 0, 1 }, "Materials");
		ImGui::Separator();
		for (short index = 0; index < m_materials.size(); index++) {
			ImGui::Text("Material [%d]: %s", index, m_materials[index].GetName().c_str());
		}
	}
}
