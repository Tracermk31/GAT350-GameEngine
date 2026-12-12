#pragma once

#include "Uniforms.h"
#include "Light.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace ChiefEngine {
	class Texture;
	class IndexBuffer;
	class VertexBuffer;

	class Renderer {
		public:
			/// <summary>
			/// 
			/// </summary>
			/// <returns></returns>
			inline SDL_Window* GetWindow() { return this->m_window;}
			/// <summary>
			/// 
			/// </summary>
			/// <returns></returns>
			inline SDL_Renderer* GetRenderer() { return this->m_renderer;}

			bool Initialize(const char* name, short windowWidth, short windowHeight);
			void ShutDown() const;

			void Clear() const;
			void Present() const;

			bool BeginFrame();
			bool EndFrame();

			void BeginRenderPass();
			void BeginRenderPass(Texture& colorTexture, Texture& depthTexture);
			void EndRenderPass();

			void SetColor(Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha = 255) const;
			void SetColorFloat(float red, float green, float blue, float alpha = 1.0f) const;
			void SetColorVector(glm::vec3 color, float alpha = 1.0f) const;

			void DrawPoint(float x, float y) const;
			void DrawLine(float x1, float y1, float x2, float y2) const;

			void DrawFillRect(float x, float y, float w, float h) const;
			void DrawFillRect(const SDL_FRect* rectangle) const;
			void DrawRect(const SDL_FRect* rectangle) const;

			void DrawText(float x, float y, std::string string) const;
			
			/// <summary>
			/// 
			/// </summary>
			/// <returns></returns>
			float getWindowWidth() const { return m_window_size.x; }
			/// <summary>
			/// 
			/// </summary>
			/// <returns></returns>
			float getWindowHeight() const { return m_window_size.y; }

			SDL_Window* GetWindow() const { return m_window; }
			SDL_GPUDevice* GetGPUDevice() const { return m_gpuDevice; }
			SDL_GPUTexture* GetGPUTexture() const { return m_depthTexture; }
			SDL_GPUTexture* GetGPUSwapchainTexture() const { return m_swapchainTexture; }
			SDL_GPUCommandBuffer* GetGPUCommandBuffer() const { return m_commandBuffer; }

			void SetPipeline(const class Pipeline& pipeline) const;
			void SetIndexBuffer(const IndexBuffer& indexBuffer) const;
			void SetVertexBuffer(const VertexBuffer& vertexBuffer) const;

			void Draw(uint32_t vertexCount);
			void DrawIndex(const IndexBuffer& indexBuffer) const;

			void SetVertexUniform(UniformSlot slot, const void* data, uint32_t size) const;
			void SetFragmentUniform(UniformSlot slot, const void* data, uint32_t size) const;

			void SetFragmentTexture(uint32_t slot, const Texture& texture);

			void SetMaterial(const class MaterialInstance& materialInstance) const;

			void CreateDepthBuffer();

			void SetClearColor(const glm::vec3& clearColor) { m_clearColor = clearColor; }
			const glm::vec3& GetClearColor() const { return m_clearColor; }

			friend Texture;
			friend class Shader;
			friend VertexBuffer;
			friend IndexBuffer;
		private:
			SDL_Window* m_window = nullptr;
			SDL_Renderer* m_renderer = nullptr;

			SDL_GPUDevice* m_gpuDevice = nullptr;
			SDL_GPURenderPass* m_renderPass = nullptr;
			SDL_GPUCommandBuffer* m_commandBuffer = nullptr;
			SDL_GPUTexture* m_depthTexture = nullptr;
			SDL_GPUTexture* m_swapchainTexture = nullptr;

			glm::vec2 m_window_size { 0.0f };

			glm::vec3 m_clearColor{0.0f};
	};
}