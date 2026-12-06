#pragma once
class Collider
{
public:
	virtual ~Collider() = default;

	virtual void InitTransform(const glm::vec3& pos, const glm::vec3& scale, const glm::vec3& rot) = 0;
	virtual void UpdatePos(const glm::vec3& pos) = 0;
	virtual void DrawDebug() {}
	virtual bool Intersects(const Collider* other) const = 0;
};
