#include "pch.h"

#include "Texture.h"
#include "Uniforms.h"
#include "MaterialInstance.h"

#include "Core/Factory.h"
#include "Resources/ResourceManager.h"

#include "Serialization/Json.h"

#include "glm/gtc/type_ptr.hpp"

namespace ChiefEngine {
	MaterialInstance::MaterialInstance(const resource_t<Material> material) {
		Initialize(material);
	}

	void MaterialInstance::Initialize(const resource_t<Material>& material) {
		m_material = material;
		m_data = m_material->GetDefaults();
		m_textures.assign(m_material->GetTextureSlotCount(), nullptr);
	}

	bool MaterialInstance::Load(const std::string& filename, const Renderer& renderer) {
		JSON::document_t document;
		if (!JSON::Load(filename, document))
		{
			std::cerr << "Could not load MaterialInstance: " << filename << std::endl;
			return false;
		}

		// make sure this is an instance file, not a material template
		std::string type;
		JSON_READ_BY_DATA(document, type);
		if (type != "MaterialInstance") {
			std::cerr << "Not a material instance file (type: \"" << type << "\"): " << filename << std::endl;
			return false;
		}

		// the material comes first, all values start from its defaults
		std::string materialName;
		JSON_READ_MEMBER(document, "material", materialName);
		auto material = Resources().Get<Material>(materialName, renderer);
		if (!material) {
			std::cerr << "Could not load Material \"" << materialName << "\" for instance: " << filename << std::endl;
			return false;
		}
		Initialize(material);

		// only values present in the file override the defaults
		JSON_READ_MEMBER(document, "baseColor", m_data.baseColor);
		JSON_READ_MEMBER(document, "specularColor", m_data.specularColor);
		JSON_READ_MEMBER(document, "emissiveColor", m_data.emissiveColor);
		JSON_READ_MEMBER(document, "tiling", m_data.tiling);
		JSON_READ_MEMBER(document, "offset", m_data.offset);
		JSON_READ_MEMBER(document, "shininess", m_data.shininess);
		JSON_READ_MEMBER(document, "indexOfRefraction", m_data.floatParamaters[0]);
		JSON_READ_MEMBER(document, "interpolation", m_data.floatParamaters[1]);
		JSON_READ_MEMBER(document, "brightness", m_data.floatParamaters[2]);

		// textures by slot name: "textures": { "base_map": "textures/brick.png" }
		if (JSON_HAS_BY_NAME(document, "textures")) {
			for (const auto& entry : JSON_GET_BY_NAME(document, "textures").GetObject())
			{
				std::string slot = entry.name.GetString();
				std::string path = entry.value.GetString();

				auto texture = Resources().Get<Texture>(path, renderer);
				if (!texture)
				{
					std::cerr << "Could not load texture \"" << path << "\" for instance: " << filename << std::endl;
					continue;
				}

				if (!SetTexture(slot, texture))
				{
					std::cerr << "Material has no texture slot \"" << slot << "\" in instance: " << filename << std::endl;
				}
			}
		}

		return true;
	}

	void MaterialInstance::Bind(SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass) const {
		// empty slots fall back to a default texture so the shader can always sample
		std::vector<SDL_GPUTextureSamplerBinding> bindings;
		bindings.reserve(m_textures.size());
		for (short slot = 0; slot < m_textures.size(); slot++) {
			const auto& texture = m_textures[slot];
			const Texture& source = texture ? *texture : *m_material->GetDefaultTexture(slot);

			bindings.push_back({ source.GetGPUTexture(), source.GetGPUSampler() });
		}

		if (!bindings.empty()) {
			SDL_BindGPUFragmentSamplers(renderPass, 0, bindings.data(), (uint32_t)bindings.size());
		}

		// same struct to both stages, each uses the fields it needs
		SDL_PushGPUVertexUniformData(commandBuffer, (uint32_t)UniformSlot::MATERIAL, &m_data, sizeof(m_data));
		SDL_PushGPUFragmentUniformData(commandBuffer, (uint32_t)UniformSlot::MATERIAL, &m_data, sizeof(m_data));
	}

	void MaterialInstance::SetTexture(size_t slot, resource_t<Texture> texture) {
		if (slot < m_textures.size()) m_textures[slot] = std::move(texture);
	}

	bool MaterialInstance::SetTexture(const std::string& name, resource_t<Texture> texture) {
		int slot = m_material->GetTextureSlot(name);
		if (slot < 0) return false;

		m_textures[slot] = texture;
		return true;
	}

	void MaterialInstance::UpdateGui() {
		ImGui::TextColored({ 0, 1, 0, 1 }, "Color Settings");
		ImGui::Separator();
		ImGui::ColorEdit4("Base Color", glm::value_ptr(m_data.baseColor));
		ImGui::ColorEdit3("Specular Color", glm::value_ptr(m_data.specularColor));
		ImGui::ColorEdit3("Emissive Color", glm::value_ptr(m_data.emissiveColor));

		ImGui::TextColored({ 0, 1, 0, 1 }, "UV Settings");
		ImGui::Separator();
		ImGui::SliderFloat("Normal Strength", &m_data.normalStrength, 0, 10);
		ImGui::SliderFloat("Shininess", &m_data.shininess, 2, 256);
		ImGui::DragFloat2("Tiling", glm::value_ptr(m_data.tiling), 2, 256);
		ImGui::DragFloat2("Offset", glm::value_ptr(m_data.offset), 2, 256);

		ImGui::SliderFloat("Index of Refraction", &m_data.floatParamaters[0], 1.0f, 5);
		ImGui::SliderFloat("Interpolation", &m_data.floatParamaters[1], 0, 1.0f);
		ImGui::SliderFloat("Brightness", &m_data.floatParamaters[2], 0.0f, 10);

		ImGui::TextColored({ 0, 1, 0, 1 }, "Post Process Settings");
		ImGui::Separator();
		ImGui::CheckboxFlags("Grayscale", &m_data.intParameters[0], (uint32_t)PostProcess::GRAYSCALE);
		ImGui::CheckboxFlags("Invert", &m_data.intParameters[0], (uint32_t)PostProcess::INVERT);
		ImGui::CheckboxFlags("Tint", &m_data.intParameters[0], (uint32_t)PostProcess::TINT);
		ImGui::CheckboxFlags("Grain", &m_data.intParameters[0], (uint32_t)PostProcess::GRAIN);
		ImGui::CheckboxFlags("Scanline", &m_data.intParameters[0], (uint32_t)PostProcess::SCANLINE);
		ImGui::CheckboxFlags("Vignette", &m_data.intParameters[0], (uint32_t)PostProcess::VIGNETTE);
		ImGui::CheckboxFlags("Posterize", &m_data.intParameters[0], (uint32_t)PostProcess::POSTERIZE);
		ImGui::CheckboxFlags("Pixelate", &m_data.intParameters[0], (uint32_t)PostProcess::PIXELATE);
		ImGui::CheckboxFlags("Wave", &m_data.intParameters[0], (uint32_t)PostProcess::WAVE);

		ImGui::TextColored({ 0, 1, 0, 1 }, "Textures");
		for (auto& texture : m_textures) {
			if (texture) {
				ImGui::Separator();	
				texture->UpdateGui();
			}
		}
	}
}