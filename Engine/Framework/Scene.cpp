#include "pch.h"

#include "Scene.h"
#include "Engine.h"

#include "Components/LightComponent.h"
#include "Components/CameraComponent.h"

#include "Core/Factory.h"

#include "Renderer/Renderer.h"

#include <SDL3/sdl.h>

namespace ChiefEngine {
	/// <summary>
	/// 
	/// </summary>
	/// <param name="actor"></param>
	void Scene::AddActor(std::unique_ptr <Actor> actor) {
		actor->m_scene = this;
		m_pendingActors.push_back(std::move(actor));
	}

	/// <summary>
	/// 
	/// </summary>
	/// <param name="dt"></param>
	/// <param name="maxX"></param>
	/// <param name="maxY"></param>
	void Scene::Update(float dt) {
		for (auto& actor : m_actors) {
			actor->Update(dt);
		}

		for (auto& actor : m_actors) {
			if (actor->m_destroyed) {
				actor->OnDestroy();
			}
		}

		std::erase_if(m_actors, [](auto& actor) { return actor->m_destroyed; });

		for (auto& actor : m_pendingActors) {
			actor->Start();
			m_actors.push_back(std::move(actor));
		}
		m_pendingActors.clear();
	}

	/// <summary>
	/// 
	/// </summary>
	/// <param name="renderer"></param>
	void Scene::Draw(const Renderer& renderer) {
		FrameUniform frameUniform{};

		frameUniform.time = G_Engine().GetTime().getTime();

		auto cameras = GetActorsByTag("Camera");
		for (auto& camera : cameras) {
			if (!camera->IsActive()) {
				continue;
			}

			auto cameraComponent = camera->GetComponent<CameraComponent>();
			if (cameraComponent) {
				frameUniform.cameraPosition = camera->GetTransform().position;
				frameUniform.view = cameraComponent->GetView();
				frameUniform.projection = cameraComponent->GetProjection();
				frameUniform.viewProjection = frameUniform.projection * frameUniform.view;

				renderer.SetVertexUniform(UniformSlot::FRAME, &frameUniform, sizeof(frameUniform));
				renderer.SetFragmentUniform(UniformSlot::FRAME, &frameUniform, sizeof(frameUniform));

				break;
			}
		}

		LightUniform lightUniform{};
		lightUniform.ambient = m_ambientLight;

		auto lights = GetActorsByTag("Light");
		for (auto light : lights) {
			if (!light->IsActive()) {
				continue;
			}
			auto lightComponent = light->GetComponent<LightComponent>();
			if (lightComponent && lightComponent->IsActive()) {
				lightUniform.lights[lightUniform.numLights++] = lightComponent->GetLightData();
			}
		}

		renderer.SetVertexUniform(UniformSlot::LIGHT, &lightUniform, sizeof(lightUniform));
		renderer.SetFragmentUniform(UniformSlot::LIGHT, &lightUniform, sizeof(lightUniform));

		for (const auto& actor : m_actors) {
			if (actor && actor->IsActive()) {
				actor->Draw(renderer);
			}
		}
	}

	/// <summary>
	/// 
	/// </summary>
	void Scene::DeleteActors(bool force) {
		if (force) {
			m_actors.clear();
		}
		else {
			std::erase_if(m_actors, [](auto& actor) { return !actor->IsPersistent(); });
		}
	}

	/// <summary>
	/// 
	/// </summary>
	/// <param name="sceneName"></param>
	/// <returns></returns>
	bool Scene::Load(const std::string& sceneName) {
		JSON::document_t document;
		if (JSON::Load(sceneName, document)) {
			if (JSON_HAS_BY_NAME(document, "actors")) {
				for (auto& actorValue : JSON_GET_BY_NAME(document, "actors").GetArray()) {
					std::string type;
					JSON_READ_BY_DATA(actorValue, type);

					auto actor = Factory::Instance().Create<Actor>(type);
					actor->Read(actorValue);

					bool prototype = false;
					JSON_READ_BY_DATA(actorValue, prototype);

					if (prototype) {
						std::string name;
						JSON_READ_BY_DATA(actorValue, name);
						Factory::Instance().RegisterPrototype<Actor>(name, std::move(actor));
					}
					else {
						AddActor(std::move(actor));
					}
				}
			}
			return true;
		}
		else {
			return false;
		}
	}

	void Scene::UpdateGui() {
		ImGui::ColorEdit3("Ambient Light", glm::value_ptr(m_ambientLight));

		glm::vec3 clearColor = G_Engine().GetRenderer().GetClearColor();
		ImGui::ColorEdit3("Clear Color", glm::value_ptr(clearColor));
		G_Engine().GetRenderer().SetClearColor(clearColor);
	}
}