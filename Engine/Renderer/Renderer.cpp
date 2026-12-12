#include "pch.h"

#include "Model.h"
#include "Texture.h"
#include "Pipeline.h"
#include "Renderer.h"
#include "IndexBuffer.h"
#include "VertexBuffer.h"
#include "MaterialInstance.h"

#include "Math/Transform.h"

namespace ChiefEngine {
    /// <summary>
    /// 
    /// </summary>
    /// <param name="name"></param>
    /// <param name="windowWidth"></param>
    /// <param name="windowHeight"></param>
    /// <returns></returns>
    bool Renderer::Initialize(const char* name, short windowWidth, short windowHeight) {
        m_window_size.x = windowWidth;
        m_window_size.y = windowHeight;

        if (!SDL_Init(SDL_INIT_VIDEO)) {
            std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
            return false;
        }

        if (!TTF_Init()) {
            std::cerr << "TTF_Init Error: " << SDL_GetError() << std::endl;
            return false;
        }

        m_window = SDL_CreateWindow(name, windowWidth, windowHeight, 0);
        if (m_window == nullptr) {
            std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
            SDL_Quit();
            return false;
        }

        SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL;
        m_gpuDevice = SDL_CreateGPUDevice(formats, true, "vulkan");
        if (!m_gpuDevice) {
            std::cerr << "Failed to create GPU Device: " << SDL_GetError() << std::endl;
            SDL_DestroyWindow(m_window);
            SDL_Quit();
            return false;
        }

        SDL_ClaimWindowForGPUDevice(m_gpuDevice, m_window);

        std::cout << "GPU Driver: " << SDL_GetGPUDeviceDriver(m_gpuDevice) << std::endl;

        CreateDepthBuffer();

        return true;
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="red"></param>
    /// <param name="green"></param>
    /// <param name="blue"></param>
    /// <param name="alpha"></param>
    void Renderer::SetColor(Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha) const {
        SDL_SetRenderDrawColor(m_renderer, red, green, blue, alpha);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="red"></param>
    /// <param name="green"></param>
    /// <param name="blue"></param>
    /// <param name="alpha"></param>
    void Renderer::SetColorFloat(float red, float green, float blue, float alpha) const {
        SDL_SetRenderDrawColorFloat(m_renderer, red, green, blue, alpha);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="color"></param>
    /// <param name="alpha"></param>
    void Renderer::SetColorVector(glm::vec3 color, float alpha) const {
        SDL_SetRenderDrawColorFloat(m_renderer, color.r, color.g, color.b, alpha);
    }

    /// <summary>
    /// 
    /// </summary>
    void Renderer::Clear() const {
        SDL_RenderClear(m_renderer);
    }

    /// <summary>
    /// 
    /// </summary>
    void Renderer::Present() const {
        SDL_RenderPresent(m_renderer);
    }

    bool Renderer::BeginFrame() {
        m_commandBuffer = SDL_AcquireGPUCommandBuffer(m_gpuDevice);
        if (!m_commandBuffer) {
            std::cerr << "Could not acquire command buffer: " << SDL_GetError() << std::endl;
            return false;
        }

        m_swapchainTexture = nullptr;

        if (!SDL_WaitAndAcquireGPUSwapchainTexture(m_commandBuffer, m_window, &m_swapchainTexture, nullptr, nullptr)) {
            std::cerr << "Could not acquire swapchain texture: " << SDL_GetError() << std::endl;
            return false;
        }

        if (!m_swapchainTexture) {
            SDL_SubmitGPUCommandBuffer(m_commandBuffer);
            return false;
        }

        return true;
    }

    bool Renderer::EndFrame() {
        EndRenderPass();

        if (!SDL_SubmitGPUCommandBuffer(m_commandBuffer)) {
            std::cerr << "Could not submit command buffer: " << SDL_GetError() << std::endl;
            return false;
        }

        m_commandBuffer = nullptr;
        m_swapchainTexture = nullptr;

        return true;
    }

    void Renderer::BeginRenderPass() {
        if (m_swapchainTexture != nullptr) {
            // configure the color target attachments (This handles clearing the screen)
            SDL_GPUColorTargetInfo color_target_info{};
            color_target_info.texture = m_swapchainTexture;
            color_target_info.clear_color = SDL_FColor{ m_clearColor.r, m_clearColor.g, m_clearColor.b, 1.0f };
            color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target_info.store_op = SDL_GPU_STOREOP_STORE;

            // configure the depth target (This handles the depth sorting)
            SDL_GPUDepthStencilTargetInfo depthTargetInfo = {};
            depthTargetInfo.texture = m_depthTexture;
            depthTargetInfo.clear_depth = 1.0f;
            depthTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
            depthTargetInfo.store_op = SDL_GPU_STOREOP_DONT_CARE;
            depthTargetInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
            depthTargetInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

            m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &color_target_info, 1, &depthTargetInfo);
        }
    }

    void Renderer::BeginRenderPass(Texture& colorTexture, Texture& depthTexture) {
        if (m_swapchainTexture != nullptr) {
            // configure the color target attachments (This handles clearing the screen)
            SDL_GPUColorTargetInfo color_target_info{};
            color_target_info.texture = colorTexture.GetGPUTexture();
            color_target_info.clear_color = SDL_FColor{ m_clearColor.r, m_clearColor.g, m_clearColor.b, 1.0f };
            color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target_info.store_op = SDL_GPU_STOREOP_STORE;

            // configure the depth target (This handles the depth sorting)
            SDL_GPUDepthStencilTargetInfo depthTargetInfo = {};
            depthTargetInfo.texture = depthTexture.GetGPUTexture();
            depthTargetInfo.clear_depth = 1.0f;
            depthTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
            depthTargetInfo.store_op = SDL_GPU_STOREOP_DONT_CARE;
            depthTargetInfo.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
            depthTargetInfo.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

            m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &color_target_info, 1, &depthTargetInfo);
        }
    }


    void Renderer::EndRenderPass() {
        if (m_renderPass) {
            SDL_EndGPURenderPass(m_renderPass);
            m_renderPass = nullptr;
        }
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="x"></param>
    /// <param name="y"></param>
    void Renderer::DrawPoint(float x, float y) const {
        SDL_RenderPoint(m_renderer, x, y);
    }

    /// <summary>
    /// 
    /// </summary>
    void Renderer::ShutDown() const {
        TTF_Quit();
        SDL_DestroyRenderer(m_renderer);
        SDL_DestroyWindow(m_window);
        SDL_Quit();
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="rectangle"></param>
    void Renderer::DrawRect(const SDL_FRect* rectangle) const {
        SDL_RenderRect(m_renderer, rectangle);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="rectangle"></param>
    void Renderer::DrawFillRect(const SDL_FRect* rectangle) const {
        SDL_RenderFillRect(m_renderer, rectangle);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="x"></param>
    /// <param name="y"></param>
    /// <param name="w"></param>
    /// <param name="h"></param>
    void Renderer::DrawFillRect(float x, float y, float w, float h) const {
        SDL_FRect rectangle{ x, y, w, h };
        SDL_RenderFillRect(m_renderer, &rectangle);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="x1"></param>
    /// <param name="y1"></param>
    /// <param name="x2"></param>
    /// <param name="y2"></param>
    void Renderer::DrawLine(float x1, float y1, float x2, float y2) const {
        SDL_RenderLine(m_renderer, x1, y1, x2, y2);
    }

    /// <summary>
    /// 
    /// </summary>
    /// <param name="x"></param>
    /// <param name="y"></param>
    /// <param name="string"></param>
    void Renderer::DrawText(float x, float y, std::string string) const {
        SDL_RenderDebugText(m_renderer, x, y, string.c_str());
    }

    void Renderer::SetFragmentTexture(uint32_t slot, const Texture& texture) {
        SDL_GPUTextureSamplerBinding binding {
            .texture = texture.m_gpuTexture,
            .sampler = texture.m_gpuSampler
        };

        SDL_BindGPUFragmentSamplers(m_renderPass, slot, &binding, 1);
    }

    void Renderer::SetPipeline(const Pipeline& pipeline) const {
        // bind the pipeline to the current render pass with SDL_BindGPUGraphicsPipeline(renderPass, gpuPipeline)
        // the pipeline sets the shaders and render settings used by the draw calls that follow
        // use pipeline.GetGPUPipeline() to get the sdl pipeline
        SDL_BindGPUGraphicsPipeline(m_renderPass, pipeline.m_gpuPipeline);
    }

    void Renderer::SetVertexBuffer(const VertexBuffer& vertexBuffer) const {
        // describe which buffer to bind and where to start reading from
        SDL_GPUBufferBinding binding {
            .buffer = vertexBuffer.m_gpuBuffer, // todo: the vertex buffer's gpu buffer
            .offset = 0  // start reading at the beginning of the buffer
        };

        // bind the vertex buffer to the current render pass with SDL_BindGPUVertexBuffers()
        // the draw calls that follow read their vertices from this buffer
        // parameters:
        //   render pass   - the current render pass (m_renderPass)
        //   first slot    - 0, matches the buffer slot set in Pipeline::AddVertexBuffer()
        //   bindings      - pointer to the binding above
        //   binding count - 1, we are binding one buffer
        SDL_BindGPUVertexBuffers( m_renderPass, 0, &binding, 1);
    }

    void Renderer::SetIndexBuffer(const IndexBuffer& indexBuffer) const {
        // describe which buffer to bind and where to start reading from
        SDL_GPUBufferBinding binding{
            .buffer = indexBuffer.m_gpuBuffer, // todo: the vertex buffer's gpu buffer
            .offset = 0  // start reading at the beginning of the buffer
        };

        // bind the vertex buffer to the current render pass with SDL_BindGPUVertexBuffers()
        // the draw calls that follow read their vertices from this buffer
        // parameters:
        //   render pass   - the current render pass (m_renderPass)
        //   first slot    - 0, matches the buffer slot set in Pipeline::AddVertexBuffer()
        //   bindings      - pointer to the binding above
        //   binding count - 1, we are binding one buffer
        SDL_BindGPUIndexBuffer(m_renderPass, &binding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
    }

    void Renderer::Draw(uint32_t vertexCount) {
        // draw using the currently bound pipeline and vertex buffer with SDL_DrawGPUPrimitives()
        // parameters:
        //   render pass    - the current render pass (m_renderPass)
        //   vertex count   - the number of vertices to draw (vertexCount)
        //   instance count - 1, draw one copy (more than 1 is used for instancing)
        //   first vertex   - 0, start at the first vertex in the buffer
        //   first instance - 0, start at the first instance
        SDL_DrawGPUPrimitives(m_renderPass, vertexCount, 1, 0, 0);
    }

    void Renderer::DrawIndex(const IndexBuffer& indexBuffer) const {
        SDL_DrawGPUIndexedPrimitives(m_renderPass, indexBuffer.GetIndexCount(), 1, 0, 0, 0);
    }

    void Renderer::SetVertexUniform(UniformSlot slot, const void* data, uint32_t size) const {
        SDL_PushGPUVertexUniformData(m_commandBuffer, static_cast<uint32_t>(slot), data, size);
    }

    void Renderer::SetFragmentUniform(UniformSlot slot, const void* data, uint32_t size) const {
        SDL_PushGPUFragmentUniformData(m_commandBuffer, static_cast<uint32_t>(slot), data, size);
    }

    void Renderer::SetMaterial(const MaterialInstance& materialInstance) const {
        SetPipeline(materialInstance.GetMaterial().GetPipeline());
        materialInstance.Bind(m_commandBuffer, m_renderPass);
    }

    void Renderer::CreateDepthBuffer() {
        SDL_GPUTextureCreateInfo depthInfo {
            .type = SDL_GPU_TEXTURETYPE_2D
            ,.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT
            ,.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
            ,.width = static_cast<uint32_t>(m_window_size.x)
            ,.height = static_cast<uint32_t>(m_window_size.y)
            ,.layer_count_or_depth = 1
            ,.num_levels = 1
            ,.sample_count = SDL_GPU_SAMPLECOUNT_1
        };

        m_depthTexture = SDL_CreateGPUTexture(m_gpuDevice, &depthInfo);
    }
}
