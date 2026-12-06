#pragma once

inline glm::mat4 Translate(const glm::vec3& t)
{
	return glm::translate(glm::mat4(1.0f), t);
}

inline glm::mat4 Rotate(float deg, const glm::vec3& axis)
{
	return glm::rotate(glm::mat4(1.0f), glm::radians(deg), axis);
}

inline glm::mat4 Scale(const glm::vec3& s)
{
	return glm::scale(glm::mat4(1.0f), s);
}
