#include "PCH.h"
#include "SceneManager.h"
#include "IngameScene.h"
#include "TitleScene.h"
#include "InputManager.h"
#include "NetworkClient.h"
#include "DebugDrawer.h"
#ifdef _DEBUG
#include "Common/GameConfig.h"
#include "Shared/Protocol.h"
#endif

std::unique_ptr<Scene> SceneManager::s_currentScene = nullptr;
int SceneManager::s_prevTime = 0;
Shader SceneManager::s_mainShader;
NetworkClient* SceneManager::s_networkClient = nullptr;

void SceneManager::Init(NetworkClient* networkClient)
{
	s_networkClient = networkClient;

	SetScene(std::make_unique<TitleScene>());
	s_mainShader.Init("Shaders/main.vert", "Shaders/main.frag");
	DebugDrawer::Init(&s_mainShader);
}

NetworkClient& SceneManager::GetNetworkClient()
{
	return *s_networkClient;
}

void SceneManager::Update(int)
{
	int now = glutGet(GLUT_ELAPSED_TIME);
	int dt = now - s_prevTime;
	s_prevTime = now;

	if (dt < 0) dt = 0;

	if (s_networkClient)
		s_networkClient->Update();

	if (s_currentScene && s_currentScene->IsValid())
		s_currentScene->Update(dt);

	glutPostRedisplay();
	glutTimerFunc(FRAME_TIME_MS, SceneManager::Update, 0);
}

void SceneManager::Draw()
{
	glm::vec3 color = s_currentScene ? s_currentScene->GetClearColor() : glm::vec3(0.f);
	glClearColor(color.r, color.g, color.b, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	if (s_currentScene && s_currentScene->IsValid())
		s_currentScene->Draw();

	glutSwapBuffers();
}

void SceneManager::Reshape(int w, int h)
{
	glViewport(0, 0, w, h);
}

void SceneManager::SetScene(std::unique_ptr<Scene> newScene)
{
	InputManager::Clear();
	if (s_currentScene && s_currentScene->IsValid())
		s_currentScene->SetValid(false);
	 
	s_currentScene = std::move(newScene);

	if (s_currentScene)
	{
		s_currentScene->Init();
		s_currentScene->SetValid(true);
	}
	s_prevTime = glutGet(GLUT_ELAPSED_TIME);

	glUseProgram(0);
	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);

	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}

Camera& SceneManager::GetCamera()
{
	return s_currentScene->GetCamera();
}

void SceneManager::OnKeyDown(char key)
{
	if (auto* title = dynamic_cast<TitleScene*>(s_currentScene.get()))
		title->OnKeyDown(static_cast<unsigned char>(key));

	switch (key)
	{
	case 't':
	{
		InputManager::SetUIMode(!InputManager::IsUIMode());
		break;
	}
	case 'p':
	{
		// 충돌 박스 표시 켜기/끄기
		DebugDrawer::Toggle();
		break;
	}
#ifdef _DEBUG
	case 'c':
	case 'v':
	{
		auto* ingame = dynamic_cast<IngameScene*>(s_currentScene.get());
		if (ingame == nullptr || !InputManager::IsKeyPressed(key))
			break;

		if (!GameConfig::ServerFarmingEnabled)
		{
			if (key == 'c')
				ingame->TestAddMoney(GameConfig::ESCAPE_GOLD);
			break;
		}

		const DebugWalletAction action = key == 'c' ? DebugWalletAction::Add : DebugWalletAction::Spend;
		if (!GetNetworkClient().SendDebugWalletChangeRequest(action))
			LOG_E("Debug wallet request send failed.");
		break;
	}
#endif
	case 27:
	{
		if (s_networkClient)
			s_networkClient->Disconnect();

		exit(0); //ESC
	}
	}
}

Shader& SceneManager::GetMainShader()
{
	return s_mainShader;
}

std::vector<std::shared_ptr<GameObject>>& SceneManager::GetObjects()
{
	return s_currentScene->GetObjects();
}