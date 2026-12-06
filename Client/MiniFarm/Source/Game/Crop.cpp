#include "PCH.h"
#include "Crop.h"
#include "DataTable.h"
#include "Model.h"
#include "Player.h"
#include "UIRenderer.h"
#include "TextureLoader.h"
#include "SceneManager.h"
#include "NetworkClient.h"


Crop::Crop(const glm::vec3& pos, const glm::vec3& rot, const glm::vec3& scale,
	const std::string& model, const std::string& texture)
	: InteractableObject(pos, rot, scale)
{
	m_model = ModelCache::Get(model, texture);
}

bool Crop::ApplyServerState(const CropState& state)
{
    // 작물 종류와 모델 범위를 확인한 뒤 적용해야 잘못된 인덱스 접근을 막을 수 있다.
    if (state.id != EItemID::Empty && state.id != EItemID::Tilled
        && state.id != EItemID::Carrot && state.id != EItemID::Cabbage)
        return false;

    const CropData* data = DataTable::GetCrop(state.id);
    if (data == nullptr || state.level < 0
        || static_cast<std::size_t>(state.level) >= data->stageTypes.size()
        || static_cast<std::size_t>(state.level) >= data->waterStages.size())
        return false;

    if (!std::isfinite(state.water) || state.water < 0.f
        || !std::isfinite(state.growTime) || state.growTime < 0.f
        || !std::isfinite(state.requiredGrowTime) || state.requiredGrowTime <= 0.f)
        return false;

    if (DataTable::GetObjectInfo(data->stageTypes[state.level]) == nullptr)
        return false;

    m_receivedInitialState = true;
    const bool modelChanged = m_state.id != state.id || m_state.level != state.level;
    m_state = state; // ResetState를 사용하면 수신한 물과 성장 시간이 사라진다.
    if (modelChanged) {
        RefreshModelFromState();
        LOG_D("Field state applied: objectId=%d, cropId=%d, level=%d",
            m_netId, static_cast<int>(m_state.id), m_state.level);
    }
    return true;
}

void Crop::RefreshModelFromState()
{
	const CropData* data = DataTable::GetCrop(m_state.id);
	if (!data || m_state.level < 0
        || static_cast<std::size_t>(m_state.level) >= data->stageTypes.size())
		return;

	const std::string& typeName = data->stageTypes[m_state.level];
	const ObjectInfo* info = DataTable::GetObjectInfo(typeName);

	if (info)
		m_model = ModelCache::Get(info->modelPath, info->texturePath);
}

void Crop::Update(int)
{
    // 밭 상태는 서버가 보내 주고 밭은 움직이지 않으므로 매 프레임 할 일이 없다
}


void Crop::OnInteract(Player* player)
{
    if (player == nullptr)
        return;

    // 서버에 등록되지 않았거나 초기 상태를 아직 못 받은 밭은 요청하지 않는다
    if (m_netId < 0 || !m_receivedInitialState)
    {
        LOG_D("Field request skipped: initial server state is not ready (objectId=%d)", m_netId);
        return;
    }

    // 밭갈이·파종·물주기·수확은 서버가 판정하고 결과를 보내 준다
    auto& network = SceneManager::GetNetworkClient();
    const bool sent = network.SendInteractFieldRequest(m_netId);
    if (!sent)
    {
        LOG_E("Field request send failed: objectId=%d", m_netId);
        network.Disconnect();
        return;
    }

    LOG_D("Field request sent: objectId=%d (awaiting server state)", m_netId);
}

float Crop::GetWaterProgress() const
{
	const CropData* data = DataTable::GetCrop(m_state.id);
	if (!data) return 0.f;

	float required = data->waterStages[m_state.level];
	return std::clamp(m_state.water / required, 0.f, 1.f);
}

float Crop::GetGrowProgress() const
{
	return std::clamp(m_state.growTime / m_state.requiredGrowTime, 0.f, 1.f);
}

void Crop::DrawBar()
{
	if (m_state.id == EItemID::Empty || m_state.id == EItemID::Tilled)
		return;
	
	const CropData* data = DataTable::GetCrop(m_state.id);
	if (!data) return;

	int maxLevel = (int)data->stageTypes.size() - 1;
	if (m_state.level >= maxLevel)
		return;

	float waterP = GetWaterProgress();
	float growP = GetGrowProgress();

	glm::vec3 worldPos = m_pos + glm::vec3(0, 3.0f, 0);

	glm::mat4 view = SceneManager::GetCamera().GetView();
	glm::mat4 proj = SceneManager::GetCamera().GetProj(WINDOW_W / (float)WINDOW_H);

	glm::vec4 clip = proj * view * glm::vec4(worldPos, 1.0f);
	if (clip.w <= 0.f)
		return;
	glm::vec3 ndc = glm::vec3(clip) / clip.w;

	glm::vec2 uiPos = { ndc.x * 0.5f + 0.5f, ndc.y * 0.5f + 0.5f };

	glm::vec2 fillPos = uiPos - glm::vec2(0.05f, 0.0f);

	TextureInfo bg = TextureLoader::Load("Assets/ui_bar_bg.png");
	TextureInfo fill = (m_state.id == EItemID::Carrot)
		? TextureLoader::Load("Assets/ui_bar_carrot.png")
		: TextureLoader::Load("Assets/ui_bar_cabbage.png");

	UIRenderer::Draw(bg, fillPos, 0.1f, { 0.6f,0.6f,0.6f,1 });

	UIRenderer::DrawFill(bg, fillPos, 0.1f, waterP, { 1,1,1,1 });
	UIRenderer::DrawFill(fill, fillPos, 0.1f, growP, { 1,1,1,1 });

}
