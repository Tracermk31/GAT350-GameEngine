#include "pch.h"

#include "Engine.h"
#include "CameraComponent.h"

#include "Core/Factory.h"

#include "Framework/Actor.h"

namespace ChiefEngine {
	FACTORY_REGISTER(CameraComponent)

	void CameraComponent::Start() {
		if (m_aspectRatio == 0.0f) {
			m_aspectRatio = G_Engine().GetRenderer().getWindowWidth() / G_Engine().GetRenderer().getWindowHeight();
		}
		m_forward = m_owner->GetTransform().Forward();
	}

	void CameraComponent::Update(float dt) {
		m_forward = m_owner->GetTransform().Forward();

		m_view = glm::lookAtRH(m_owner->GetTransform().position, m_owner->GetTransform().position + m_forward, glm::vec3{ 0.0f, 1.0f, 0.0f });
		
		if (m_projectionType == ProjectionType::PERSPECTIVE) {
			m_projection = glm::perspectiveRH_ZO(glm::radians(m_fov), m_aspectRatio, m_nearPlane, m_farPlane);
		}
		else if (m_projectionType == ProjectionType::ORTHOGRAPHIC) {
			float halfHeight = m_size * 0.5f;
			float halfWidth = halfHeight * m_aspectRatio;

			m_projection = glm::orthoRH_ZO(-halfWidth, halfWidth, -halfHeight, halfHeight, m_nearPlane, m_farPlane);
		}
	}

	void CameraComponent::UpdateGui() {
		ImGui::Combo("Projection", (int*)&m_projectionType, "Perspective\0Orthographic\0");

		if (m_projectionType == ProjectionType::PERSPECTIVE) {
			ImGui::DragFloat("FoV", &m_fov, 0.1f);
		} else if (m_projectionType == ProjectionType::ORTHOGRAPHIC) {
			ImGui::DragFloat("Box Size", &m_size, 0.1f);
		}

		ImGui::DragFloat("Near Plane ", &m_nearPlane, 0.1f);
		ImGui::DragFloat("Far Plane", &m_farPlane, 0.1f);
		ImGui::DragFloat("Aspect Ratio", &m_aspectRatio, 0.1f);
	}

	void CameraComponent::Read(const JSON::value_t& value) {
		Component::Read(value);
		JSON_READ_MEMBER(value, "fov", m_fov);
		JSON_READ_MEMBER(value, "farPlane", m_farPlane);
		JSON_READ_MEMBER(value, "nearPlane", m_nearPlane);
		JSON_READ_MEMBER(value, "aspectRatio", m_aspectRatio);

	}
}