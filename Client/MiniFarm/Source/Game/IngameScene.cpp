#include "PCH.h"
#include "IngameScene.h"
#include "SceneManager.h"
#include "UIRenderer.h"
#include "TextRenderer.h"
#include "ObjectLoader.h"
#include "Shop.h"
#include "Shader.h"
#include "ExitScene.h"
#include "WaterParticleSystem.h"
#include "Collider.h"
#include "OtherPlayer.h"
#include "Crow.h"
#include "InputManager.h"
#include "NetworkClient.h"
#include "TitleScene.h"
#include "../../../../Shared/Protocol.h"

void IngameScene::Init()
{
	SetClearColor(glm::vec3(1, 1, 1));

	m_objects.clear();
	m_camera.Init();
	auto player = std::make_shared<Player>(m_wallet);
	m_player = player.get();
	AddObject(player);
	m_moveStates.clear();
	m_OtherPlayers.clear();
	m_pendingEquipment.clear();
	m_shopCount = 0;

	auto staticObjs = ObjectLoader::LoadStaticObjects("Data/static_props_pos.json");

	for (auto& obj : staticObjs)
		AddObject(obj);

	WaterParticleSystem::Init();
}

void IngameScene::Update(int dt)
{
	auto& network = SceneManager::GetNetworkClient();

	if (m_player->IsOnBoat())
	{
		SceneManager::GetNetworkClient().Disconnect();
		SceneManager::SetScene(std::make_unique<ExitScene>());
		return;
	}

	if (!network.IsConnected())
	{
		auto title = std::make_unique<TitleScene>();
		title->SetConnectionMessage("Connection to server lost");
		SceneManager::SetScene(std::move(title));
		return;
	}

	for (auto& obj : m_objects)
	{
		if (!m_valid) return;
		obj->Update(dt);
	}

	UpdateDayNightCycle();
	SetClearColor(m_BackGroundColor);
	WaterParticleSystem::Update(static_cast<float>(dt));
}

void IngameScene::Draw()
{
	SetupCameraAndLight();
	DrawWorld();
	Shader& mainShader = SceneManager::GetMainShader();
	WaterParticleSystem::Draw(&mainShader);
	DrawUI();
}

void IngameScene::DrawWorld()
{
	for (auto& obj : m_objects)
	{
		obj->DebugDraw();
		obj->Draw();
	}
}

void IngameScene::DrawUI()
{
	for (auto& crop : m_crops)
		crop->DrawBar();

	if (m_player->IsShopping() || m_player->IsEscaping())
	{
		UIRenderer::DrawMessage(m_player->GetSysMsg());
	}
	else if (m_player->HasInteractTarget())
	{
		UIRenderer::DrawCenter(TextureLoader::Load("Assets/ui_board_black_thin.png"), { 0.5f,0.6f }, 0.6f, { 1,1,1,0.6 });
		TextRenderer::Draw("Press [E] to interact", WINDOW_W / 2, WINDOW_H / 2 + 50, 2, { 0,1,0.2 });
	}

	m_player->GetInventory().DrawUI();

	const std::string goldText = m_serverWalletBalance >= 0 ? std::to_string(m_serverWalletBalance): "-";
	UIRenderer::Draw(TextureLoader::Load("Assets/ui_goldbar.png"), { 0.01f,0.9f }, 0.25f);
	TextRenderer::Draw(goldText, 80, WINDOW_H - 35, 2, glm::vec3(0.f));

	float timeValue = m_serverDayTime;
	int hour = (int)timeValue;
	int minute = (int)((timeValue - hour) * 60.f);
	std::string ampm = (hour < 12) ? "AM" : "PM";
	UIRenderer::DrawCenter(TextureLoader::Load("Assets/ui_timebar.png"), { 0.8f,0.92f }, 0.25f, { 1,1,1,1 });
	TextRenderer::Draw(std::format("{:02d}:{:02d} {}", hour, minute, ampm), WINDOW_W - 85, WINDOW_H - 40, 1.3f, { 0,0,0 });
}

void IngameScene::SetupCameraAndLight()
{
	Shader* shader = &SceneManager::GetMainShader();
	shader->Use();
	shader->SetView(m_camera.GetView());
	shader->SetProj(m_camera.GetProj((float)WINDOW_W / WINDOW_H));

	shader->SetLightPos(m_sunPos);
	shader->SetLightColor(m_sunColor);
	shader->SetVec3(m_moonPos, "uMoonPos");
	shader->SetVec3(m_moonColor, "uMoonColor");
	shader->SetViewPos(m_camera.eye);

	shader->SetModel(glm::mat4(1.0f));
}

void IngameScene::UpdateDayNightCycle()
{
	float dayTime = m_serverDayTime;
	const float PI = 3.14159265f;

	float rotationAngle = ((dayTime - 6.f) / 24.f) * 2.f * PI;

	m_sunPos.x = cos(rotationAngle) * LIGHT_WIDTH;
	m_sunPos.y = sin(rotationAngle) * LIGHT_HEIGHT;
	m_sunPos.z = 0.f;

	m_moonPos.x = cos(rotationAngle + PI) * LIGHT_WIDTH;
	m_moonPos.y = sin(rotationAngle + PI) * LIGHT_HEIGHT;
	m_moonPos.z = 0.f;

	float sunHeight = m_sunPos.y / LIGHT_HEIGHT;

	if (sunHeight > 0.1f)
	{
		float t = glm::clamp((sunHeight - 0.1f) / 0.2f, 0.f, 1.f);
		m_sunColor = glm::mix(glm::vec3(1.f, 0.6f, 0.3f), glm::vec3(1.f, 0.95f, 0.8f), t);
		m_moonColor = glm::vec3(0.1f, 0.1f, 0.2f);
		m_BackGroundColor = glm::mix(glm::vec3(0.4f, 0.4f, 0.6f), glm::vec3(0.5f, 0.8f, 1.f), t);
	}
	else if (sunHeight > -0.1f)
	{
		float t = (sunHeight + 0.1f) / 0.2f;
		m_sunColor = glm::mix(glm::vec3(0.3f, 0.2f, 0.3f), glm::vec3(1.f, 0.6f, 0.3f), t);
		m_moonColor = glm::mix(glm::vec3(0.4f, 0.5f, 0.7f), glm::vec3(0.1f, 0.1f, 0.2f), t);
		m_BackGroundColor = glm::mix(glm::vec3(0.1f, 0.1f, 0.2f), glm::vec3(0.4f, 0.4f, 0.6f), t);
	}
	else
	{
		float t = glm::clamp((-sunHeight - 0.1f) / 0.2f, 0.f, 1.f);
		m_sunColor = glm::vec3(0.1f, 0.1f, 0.1f);
		m_moonColor = glm::mix(glm::vec3(0.3f, 0.4f, 0.5f), glm::vec3(0.4f, 0.5f, 0.7f), t);
		m_BackGroundColor = glm::mix(glm::vec3(0.1f, 0.1f, 0.2f), glm::vec3(0.05f, 0.05f, 0.15f), t);
	}
}

void IngameScene::TestAddMoney(int amount)
{
	m_wallet.AddMoney(amount);
}

void IngameScene::ApplyServerWalletBalance(int balance)
{
	m_serverWalletBalance = balance;
	LOG_D("[Wallet received] playerId=%d, balance=%d", m_playerId, m_serverWalletBalance);
}

void IngameScene::ApplyLoginInfo(const S2C_LOGIN_INFO_PACKET& info)
{
	m_playerId = info.playerId;

	ApplyInventoryCounts(info.counts);

	m_player->m_pos = { info.x, info.y, info.z };
	m_player->m_rot.y = info.yaw;

	if (m_player->m_collider)
		m_player->m_collider->UpdatePos(m_player->m_pos);

	// 현재 Camera.cpp의 카메라·몸 방향 관계에 맞춤
	m_camera.yaw = 180.f - info.yaw;
	m_camera.FollowTarget(m_player->m_pos);
}

void IngameScene::ApplyInventoryCounts(const InventoryCounts& counts)
{
	// Clear the old totals so a zero count also removes the previous amount.
	InventoryCore& inventory = m_player->GetInventory().Core();
	inventory = InventoryCore{};
	if (counts.carrotSeedCount > 0)
		inventory.AddItem(EItemID::SeedCarrot, counts.carrotSeedCount);
	if (counts.cabbageSeedCount > 0)
		inventory.AddItem(EItemID::SeedCabbage, counts.cabbageSeedCount);
	if (counts.carrotCount > 0)
		inventory.AddItem(EItemID::Carrot, counts.carrotCount);
	if (counts.cabbageCount > 0)
		inventory.AddItem(EItemID::Cabbage, counts.cabbageCount);
}

bool IngameScene::AddWorldObject(const S2C_ADD_OBJECT_PACKET& packet)
{
	static const char* const TYPE_NAMES[] = { "Field", "House", "Boat" };
	constexpr unsigned char OBJECT_TYPE_CROW = 3;
	if (packet.objectType > OBJECT_TYPE_CROW || packet.objectId < 0)
		return false;

	for (int i = 0; i < 3; i++)
	{
		if (!std::isfinite(packet.pos[i]) || !std::isfinite(packet.rot[i]) || !std::isfinite(packet.scale[i]))
			return false;
	}

	for (auto& obj : m_objects)
	{
		if (obj->m_netId == packet.objectId)
			return false;
	}

	// 까마귀는 Crow 모델로 보여준다. 위치는 월드 좌표 그대로이다.
	if (packet.objectType == OBJECT_TYPE_CROW)
	{
		auto crow = std::make_shared<Crow>(
			packet.objectId, glm::vec3(packet.pos[0], packet.pos[1], packet.pos[2]), packet.rot[1],
			glm::vec3(packet.scale[0], packet.scale[1], packet.scale[2]));
		AddObject(crow);
		return true;
	}

	auto obj = ObjectLoader::CreateInteractable(
		TYPE_NAMES[packet.objectType],
		{ packet.pos[0], packet.pos[1], packet.pos[2] },
		{ packet.rot[0], packet.rot[1], packet.rot[2] },
		{ packet.scale[0], packet.scale[1], packet.scale[2] });
	if (!obj)
		return false;

	obj->m_netId = packet.objectId;

	if (auto crop = std::dynamic_pointer_cast<Crop>(obj))
		m_crops.push_back(crop);
	else if (auto shop = std::dynamic_pointer_cast<Shop>(obj))
	{
		// The server sends shops in map order: carrot, then cabbage.
		shop->SetCropType(m_shopCount == 0 ? EItemID::Carrot : EItemID::Cabbage);
		++m_shopCount;
	}

	AddObject(obj);
	return true;
}

bool IngameScene::ApplyMoveObject(const S2C_MOVE_OBJECT_PACKET& packet)
{
	if (packet.objectId < 0)
		return false;

	if (!std::isfinite(packet.x) || !std::isfinite(packet.y) || !std::isfinite(packet.z) || !std::isfinite(packet.yaw))
		return false;

	if (packet.isMoving > 1 || packet.isAirborne > 1)
		return false;

	// 내 플레이어는 로컬에서 이동을 계산한다.
	if (packet.objectId == m_playerId)
		return true;

	// 까마귀는 서버가 움직이는 객체라 다른 플레이어로 만들지 않고 위치만 옮긴다
	if (m_OtherPlayers.find(packet.objectId) == m_OtherPlayers.end())
	{
		for (auto& obj : m_objects)
		{
			if (obj->m_netId != packet.objectId)
				continue;
			auto crow = std::dynamic_pointer_cast<Crow>(obj);
			if (!crow)
				return false;
			crow->SetMoveTarget({ packet.x, packet.y, packet.z }, packet.yaw, packet.isMoving != 0);
			return true;
		}
	}

	MoveState& state = m_moveStates[packet.objectId];

	state.position = { packet.x, packet.y, packet.z };
	state.yaw = packet.yaw;
	state.isMoving = packet.isMoving != 0;
	state.isAirborne = packet.isAirborne != 0;

	// LOG("다른 객체 이동 수신: ID=%d, 위치=(%.1f, %.1f, %.1f)", (int)packet.objectId, state.position.x, state.position.y, state.position.z);

	auto it = m_OtherPlayers.find(packet.objectId);

	// 처음 받은 플레이어라면 객체를 생성한다.
	if (it == m_OtherPlayers.end())
	{
		auto otherplayer = std::make_shared<OtherPlayer>(packet.objectId,m_wallet);

		// 이동보다 먼저 받은 장비가 있다면 생성 시 적용한다.
		auto pending = m_pendingEquipment.find(packet.objectId);
		if (pending != m_pendingEquipment.end())
		{
			otherplayer->SetEquippedTool(pending->second);
			m_pendingEquipment.erase(pending);
		}

		it = m_OtherPlayers.emplace(packet.objectId, otherplayer).first;

		AddObject(otherplayer);

		LOG("상대 플레이어 생성: ID=%d", (int)packet.objectId);
	}

	// 받은 좌표와 방향을 화면에 표시할 객체에 적용한다.
	OtherPlayer& otherplayer = *it->second;

	otherplayer.SetMoveTarget(state.position, state.yaw, state.isMoving, state.isAirborne);

	return true;
}

bool IngameScene::ApplyEquipObject(const S2C_EQUIP_OBJECT_PACKET& packet)
{
	if (packet.objectId <= 0)
		return false;

	const EItemID item = static_cast<EItemID>(packet.itemId);
	switch (item)
	{
	case EItemID::Empty:
	case EItemID::Hoe:
	case EItemID::WateringCan:
	case EItemID::Sickle:
	case EItemID::SeedCarrot:
	case EItemID::SeedCabbage:
		break;
	default:
		return false;
	}

	// 내 장비는 로컬 입력으로 이미 반영되어 있다.
	if (packet.objectId == m_playerId)
		return true;

	auto it = m_OtherPlayers.find(packet.objectId);
	if (it == m_OtherPlayers.end())
	{
		// 상대는 첫 이동 패킷으로 생성된다. 마지막으로 받은 장비만 보관한다.
		m_pendingEquipment[packet.objectId] = item;
		return true;
	}

	OtherPlayer& otherplayer = *it->second;
	otherplayer.SetEquippedTool(item);
	return true;
}

bool IngameScene::ApplyFieldUpdate(const S2C_FIELD_UPDATE_PACKET& packet)
{
    if (packet.objectId < 0)
        return false;

    for (const auto& crop : m_crops)
    {
        if (crop->m_netId != packet.objectId)
            continue;

        CropState state;
        state.id = static_cast<EItemID>(packet.cropId);
        state.level = packet.level;
        state.water = packet.water;
        state.growTime = packet.growTime;
        state.requiredGrowTime = packet.requiredGrowTime;
        return crop->ApplyServerState(state);
    }

    // 아직 생성되지 않은 밭이나 밭이 아닌 객체의 ID는 거부한다.
    return false;
}

void IngameScene::PlayWateringEffect(int playerId, int fieldId)
{
    const auto field = std::find_if(m_crops.begin(), m_crops.end(),
        [fieldId](const std::shared_ptr<Crop>& crop) { return crop->m_netId == fieldId; });
    if (field == m_crops.end())
        return;

    WaterParticleSystem::Watering((*field)->m_pos);

    Player* player = m_player;
    if (playerId != m_playerId)
    {
        const auto other = m_OtherPlayers.find(playerId);
        if (other == m_OtherPlayers.end())
            return;
        player = other->second.get();
    }
    player->StartWateringAnimation();
}

void IngameScene::RemoveWorldObject(int objectId)
{
	if (objectId < 0)
		return;

	m_OtherPlayers.erase(objectId);
	m_moveStates.erase(objectId);
	m_pendingEquipment.erase(objectId);

	auto it = std::find_if(m_objects.begin(), m_objects.end(),
		[objectId](const std::shared_ptr<GameObject>& obj) { return obj->m_netId == objectId; });
	if (it == m_objects.end())
		return;

	m_crops.erase(std::remove_if(m_crops.begin(), m_crops.end(),
		[&it](const std::shared_ptr<Crop>& crop) { return crop.get() == it->get(); }), m_crops.end());
	m_objects.erase(it);
}

void IngameScene::ApplyTimeSync(float dayTime)
{
	m_serverDayTime = dayTime;
}

void IngameScene::ApplyEscapeResult(bool success)
{
	if (success)
	{
		m_player->SetOnBoat(true);
		return;
	}

	m_player->SetSysMsg("You need 10,000G\n to escape.\nOK[Space]");
	m_player->SetEscaping(true);
	InputManager::SetUIMode(true);
}