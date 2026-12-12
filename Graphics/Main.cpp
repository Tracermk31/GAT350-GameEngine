#define GLM_ENABLE_EXPERIMENTAL

#include "Assets.h"
#include "Engine.h"

#include <memory>

#define POST_PROCESS
//#define RENDER_TO_TEXTURE

using namespace ChiefEngine;

const float SCREEN_WIDTH = 2560.0f;
const float SCREEN_HEIGHT = 1600.0f;

int main() {
    SetWorkingDirectory("Assets");

    // INITIALIZATION
    G_Engine().Initialize(SCREEN_WIDTH, SCREEN_HEIGHT);

    Renderer& renderer = G_Engine().GetRenderer();
    Editor& editor = G_Engine().GetEditor();

    auto colorTexture = std::make_shared<Texture>();
    colorTexture->Create((uint32_t)renderer.getWindowWidth(), (uint32_t)renderer.getWindowHeight(), SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, G_Engine().GetRenderer());

    Resources().AddResource("renderTexture", colorTexture);

    auto depthTexture = std::make_shared<Texture>();
    depthTexture->Create((uint32_t)renderer.getWindowWidth(), (uint32_t)renderer.getWindowHeight(), SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, G_Engine().GetRenderer());

    Scene scene;
    scene.Load("Scenes/Scene.json");

    // MAIN LOOP

    SDL_Event event;
    bool running = true;
    while (running) {

        // UPDATE

        while (SDL_PollEvent(&event)) {
            editor.ProcessEvent(event);
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
                running = false;
            }
        }

        // ENGINE
        G_Engine().Update();
        float dt = G_Engine().GetTime().getDeltaTime();

        // SCENE
        scene.Update(dt);

        // EDITOR
        editor.BeginFrame();
        editor.Update(scene);

        // RENDER        
#ifdef RENDER_TO_TEXTURE
        if (renderer.BeginFrame()) {
            // Render To Texture
            scene.GetActorByName("PlayerCamera")->SetActive(false);
            scene.GetActorByName("CameraA")->SetActive(true);
            scene.GetActorByName("Ground")->SetActive(false);

            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            // Render To Screen
            scene.GetActorByName("PlayerCamera")->SetActive(true);
            scene.GetActorByName("CameraA")->SetActive(false);
            scene.GetActorByName("Ground")->SetActive(true);

            renderer.BeginRenderPass();
            scene.Draw(renderer);
            renderer.EndRenderPass();

            editor.Draw(renderer);
            renderer.EndFrame();
        }
#elif defined(POST_PROCESS)
        if (renderer.BeginFrame()) {
            // Render To Texture
            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            // Render To Screen
            renderer.BeginRenderPass();
            scene.GetActorByName("Fullscreen")->Draw(renderer);
            renderer.EndRenderPass();

            editor.Draw(renderer);
            renderer.EndFrame();
        }
#else
        if (renderer.BeginFrame()) {
            renderer.BeginRenderPass();

            scene.Draw(renderer);

            renderer.EndRenderPass();
            editor.Draw(renderer);

            renderer.EndFrame();
        }
#endif
    }

    // SHUTDOWN
    G_Engine().Shutdown();

    return 0;
}
