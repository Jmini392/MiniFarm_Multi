#include "PCH.h"
#include "DebugDrawer.h"
#include "Shader.h"

Shader* DebugDrawer::s_shader = nullptr;
bool DebugDrawer::s_enabled = false;

void DebugDrawer::Init(Shader* shader)
{
	s_shader = shader;
}

void DebugDrawer::DrawBox(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color)
{
    if (!s_shader || !s_enabled) return;

    s_shader->BeginDebugDraw(color);

    glBegin(GL_LINE_LOOP);
    glVertex3f(min.x, min.y, min.z);
    glVertex3f(max.x, min.y, min.z);
    glVertex3f(max.x, min.y, max.z);
    glVertex3f(min.x, min.y, max.z);
    glEnd();

    glBegin(GL_LINE_LOOP);
    glVertex3f(min.x, max.y, min.z);
    glVertex3f(max.x, max.y, min.z);
    glVertex3f(max.x, max.y, max.z);
    glVertex3f(min.x, max.y, max.z);
    glEnd();

    glBegin(GL_LINES);
    glVertex3f(min.x, min.y, min.z); glVertex3f(min.x, max.y, min.z);
    glVertex3f(max.x, min.y, min.z); glVertex3f(max.x, max.y, min.z);
    glVertex3f(max.x, min.y, max.z); glVertex3f(max.x, max.y, max.z);
    glVertex3f(min.x, min.y, max.z); glVertex3f(min.x, max.y, max.z);
    glEnd();

    s_shader->EndDebugDraw();
}
