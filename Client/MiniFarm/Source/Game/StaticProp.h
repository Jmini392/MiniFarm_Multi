#pragma once
#include "GameObject.h"


class StaticProp : public GameObject
{
public:
	StaticProp(const glm::vec3& pos, const glm::vec3& rot, const glm::vec3& scale,
		const std::string& model, const std::string& texture)
		: GameObject(pos, rot, scale)
	{
		m_model = ModelCache::Get(model, texture);
	}
};