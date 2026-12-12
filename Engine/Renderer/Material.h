#pragma once

#include "Shader.h"
#include "Pipeline.h"

#include "Resources/Resource.h"

#include <glm/glm.hpp>

namespace ChiefEngine {
	enum class PostProcess {
		GRAYSCALE = (1 << 0),
		INVERT = (1 << 1),
		TINT = (1 << 2),
		GRAIN = (1 << 3),
		SCANLINE = (1 << 4),
		VIGNETTE = (1 << 5),
		POSTERIZE = (1 << 6),
		PIXELATE = (1 << 7),
		WAVE = (1 << 8)
	};

	enum class MaterialType {
		LIT,
		UNLIT,
		POSTPROCESS,
		SKYBOX,
		REFLECTION,
		REFRACTION
	};

	class Texture;

	struct MaterialData {
		glm::vec4 baseColor{ 1.0f };

		glm::vec3 specularColor{ 1.0f };
		float shininess = 32.0f;

		glm::vec3 emissiveColor{ 0.0f };
		float normalStrength{ 1.0f };

		glm::vec2 tiling{ 1.0f };
		glm::vec2 offset{ 0.0f };

		// Index of Refraction, Interpolation, Brightness
		glm::vec4 floatParamaters{ 1.0f, 0.5f, 1.0f, 1.0f };

		// PostProcess Effects, Levels
		glm::uvec4 intParameters{ 0 };
	};

	class Material : public Resource {
	public:
		bool Load(const std::string& filename, const class Renderer& renderer);

		const MaterialData& GetDefaults() const { return m_defaults; }

		size_t GetTextureSlotCount() const { return m_textureSlots.size(); }
		int GetTextureSlot(const std::string& name) const;

		const Pipeline& GetPipeline() const { return m_pipeline; }

		const resource_t<Texture>& GetDefaultTexture(size_t slot) const { return m_defaultTextures.at(slot); }
		const std::vector<resource_t<Texture>>& GetDefaultTextures() const { return m_defaultTextures; }

		MaterialType GetMaterialType() const { return m_materialType; }

		void UpdateGui() override;

	private:
		resource_t<Shader> m_vertexShader;
		resource_t<Shader> m_fragmentShader;
		Pipeline m_pipeline;

		MaterialData m_defaults;
		std::vector<std::string> m_textureSlots;
		std::vector<resource_t<Texture>> m_defaultTextures;

		MaterialType m_materialType = MaterialType::LIT;
	};
}