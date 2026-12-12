#include "pch.h"

#include "Model.h"
#include "Texture.h"
#include "Material.h"
#include "Renderer.h"

#include "Core/File.h"

#include "Serialization/Json.h"

#include "Resources/ResourceManager.h"

namespace ChiefEngine {
	bool Material::Load(const std::string& filename, const class Renderer& renderer) {
		JSON::document_t document;
		if (!JSON::Load(filename, document)) {
			std::cerr << "Could not load Material: " << filename << std::endl;
			return false;
		}

		// make sure this is a material template, not an instance
		std::string type;
		JSON_READ_BY_DATA(document, type);
		if (type != "material") {
			std::cerr << "Not a material file (type: \"" << type << "\"): " << filename << std::endl;
			return false;
		}

		JSON_READ_MEMBER(document, "baseColor", m_defaults.baseColor);
		JSON_READ_MEMBER(document, "specularColor", m_defaults.specularColor);
		JSON_READ_MEMBER(document, "emissiveColor", m_defaults.emissiveColor);
		JSON_READ_MEMBER(document, "tiling", m_defaults.tiling);
		JSON_READ_MEMBER(document, "offset", m_defaults.offset);
		JSON_READ_MEMBER(document, "shininess", m_defaults.shininess);
		JSON_READ_MEMBER(document, "indexOfRefraction", m_defaults.floatParamaters[0]);
		JSON_READ_MEMBER(document, "interpolation", m_defaults.floatParamaters[1]);
		JSON_READ_MEMBER(document, "brightness", m_defaults.floatParamaters[2]);

		// texture slots in sampler order, slot 0 = register(t0, space2)
		JSON_READ_MEMBER(document, "textures", m_textureSlots);

		for (const auto& textureSlot : m_textureSlots) {
			auto texture = (textureSlot == "normalMap") ? 
				Resources().Get<Texture>("Textures/defaultNormal.png", renderer) : 
				Resources().Get<Texture>("Textures/default.png", renderer);

			if (!texture) {
				std::cerr << "Could not load default texture for Material: " << filename << std::endl;
				return false;
			}

			m_defaultTextures.push_back(texture);
		}

		// shaders
		std::string vertexShaderName;
		JSON_READ_MEMBER(document, "vertexShader", vertexShaderName);
		if (!vertexShaderName.empty()) 
			m_vertexShader = Resources().Get<Shader>(vertexShaderName, renderer);

		std::string fragmentShaderName;
		JSON_READ_MEMBER(document, "fragmentShader", fragmentShaderName);
		if (!fragmentShaderName.empty())
			m_fragmentShader = Resources().Get<Shader>(fragmentShaderName, renderer);

		if (!m_vertexShader || !m_fragmentShader) {
			std::cerr << "Could not load Material shaders: " << filename << std::endl;
			return false;
		}

		m_pipeline.AddVertexBuffer(sizeof(Model::Vertex));
		m_pipeline.AddVertexAttribute(0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Model::Vertex, position));
		m_pipeline.AddVertexAttribute(1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Model::Vertex, uv));
		m_pipeline.AddVertexAttribute(2, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Model::Vertex, normal));
		m_pipeline.AddVertexAttribute(3, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Model::Vertex, tangent));

		if (JSON_HAS_BY_NAME(document, "pipeline")) {
			m_pipeline.Read(JSON_GET_BY_NAME(document, "pipeline"));
		}

		if (!m_pipeline.Create(*m_vertexShader, *m_fragmentShader, renderer.GetGPUDevice(), renderer.GetWindow())) {
			std::cerr << "Could not create pipeline for Material: " << filename << std::endl;
			return false;
		}

		return true;
	}

	int Material::GetTextureSlot(const std::string& name) const {
		auto it = std::find(m_textureSlots.begin(), m_textureSlots.end(), name);
		return (it != m_textureSlots.end()) ? (int)std::distance(m_textureSlots.begin(), it) : -1;
	}

	void Material::UpdateGui() {
		ImGui::TextColored({ 0, 1, 0, 1 }, "Shaders");
		ImGui::Separator();
		ImGui::Text("Vertex Shader: %s", m_vertexShader->GetName().c_str());
		ImGui::Text("Fragment Shader: %s", m_fragmentShader->GetName().c_str());

		ImGui::TextColored({ 0, 1, 0, 1 }, "Texture Slots");
		ImGui::Separator();
		for (short index = 0; index < m_textureSlots.size(); index++) {
			ImGui::Text("Material [%d]: %s", index, m_textureSlots[index].c_str());
		}
	}
}