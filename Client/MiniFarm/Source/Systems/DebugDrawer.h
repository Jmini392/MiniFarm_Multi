#pragma once

class Shader;
class DebugDrawer
{
public:
    static void Init(Shader* shader);
    static void Toggle() { s_enabled = !s_enabled; }
    static void DrawBox(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color);
private:
    static Shader* s_shader;
    static bool s_enabled;
};
