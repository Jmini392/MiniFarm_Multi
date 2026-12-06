#pragma once
#include "InteractableObject.h"
#include "Common/CropState.h"
#include "Common/GameConfig.h"

class Crop : public InteractableObject
{
private:
    CropState m_state;
    bool m_receivedInitialState = false;
    void RefreshModelFromState();
    bool IsServerManaged() const { return GameConfig::ServerFarmingEnabled && m_netId >= 0; }
public:
    Crop(const glm::vec3& pos, const glm::vec3& rot, const glm::vec3& scale,
        const std::string& model, const std::string& texture);

    // 서버에서 받은 상태 전체를 물·성장 시간까지 그대로 적용한다
    bool ApplyServerState(const CropState& state);
    void Update(int dt) override;
    virtual void OnInteract(Player* player) override;

    float GetWaterProgress() const;
    float GetGrowProgress() const;
    void DrawBar();
};
