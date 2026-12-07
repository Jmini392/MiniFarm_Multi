#include "PCH.h"
#include "ObjectLoader.h"
#include "ObjectFactory.h"
#include "DataTable.h"
#include "GameObject.h"

bool ObjectLoader::LoadJson(const std::string& path, rapidjson::Document& doc)
{
	std::string json = LoadFile(path);
	if (json.empty()) return false;

	doc.Parse(json.c_str());
	if (!doc.IsObject() || !doc.HasMember("objects"))
		return false;

	return true;
}

glm::vec3 ObjectLoader::ReadVec3(const rapidjson::Value& v)
{
	return glm::vec3(v[0].GetFloat(), v[1].GetFloat(), v[2].GetFloat());
}

void ObjectLoader::FlipCoord(glm::vec3& pos, glm::vec3& rot)
{
	pos.x = -pos.x;
	rot.y = -rot.y;
}

std::vector<std::shared_ptr<GameObject>> ObjectLoader::LoadStaticObjects(const std::string& path)
{
	std::vector<std::shared_ptr<GameObject>> results;

	rapidjson::Document doc;
	if (!LoadJson(path, doc)) {
		LOG_E("JSON load fail: %s", path.c_str());
		return results;
	}

	auto arr = doc["objects"].GetArray();
	for (auto& obj : arr)
	{
		std::string type = obj["type"].GetString();
		glm::vec3 pos = ReadVec3(obj["pos"]);
		glm::vec3 rot = ReadVec3(obj["rot"]);
		glm::vec3 scale(1.0f);

		FlipCoord(pos, rot);

		auto info = DataTable::GetObjectInfo(type);
		if (!info) continue;

		auto inst = ObjectFactory::Create(type, pos, rot, scale, info);
		inst->m_name = type;
		inst->Init();

		results.push_back(inst);
	}

	return results;
}

std::shared_ptr<GameObject> ObjectLoader::CreateInteractable(const std::string& type, glm::vec3 pos, glm::vec3 rot, const glm::vec3& scale)
{
	FlipCoord(pos, rot);

	auto info = DataTable::GetObjectInfo((type == "Field") ? "Thick_Ground" : type);
	if (!info) return nullptr;

	auto inst = ObjectFactory::Create(type, pos, rot, scale, info);
	inst->m_name = type;
	inst->Init();
	return inst;
}

std::vector<std::shared_ptr<GameObject>> ObjectLoader::LoadInteractableObjects(const std::string& path)
{
	std::vector<std::shared_ptr<GameObject>> results;

	rapidjson::Document doc;
	if (!LoadJson(path, doc)) {
		LOG_E("JSON load fail: %s", path.c_str());
		return results;
	}

	auto arr = doc["objects"].GetArray();
	for (auto& obj : arr)
	{
		std::string type = obj["type"].GetString();
		glm::vec3 pos = ReadVec3(obj["pos"]);
		glm::vec3 rot = ReadVec3(obj["rot"]);
		glm::vec3 scale = ReadVec3(obj["scale"]);

		auto inst = CreateInteractable(type, pos, rot, scale);
		if (!inst) continue;

		results.push_back(inst);
	}

	return results;
}

std::vector<std::shared_ptr<GameObject>> ObjectLoader::LoadEndingObjects()
{
	std::vector<std::shared_ptr<GameObject>> results;

	// 섬 자리까지 타일이 채워진 바다 한 장. 엔딩에서는 부딪힐 일이 없으므로 Init()(충돌 박스 생성)은 호출하지 않는다
	if (auto info = DataTable::GetObjectInfo("Water"))
	{
		auto water = ObjectFactory::Create("Water", glm::vec3(0.f), glm::vec3(0.f), glm::vec3(1.f), info);
		water->m_name = "Water";
		results.push_back(water);
	}

	glm::vec3 boatPos(0.f, 0.f, 50.f);
	glm::vec3 boatRot(0.f, 135.f, 0.f);
	glm::vec3 boatScale(1.5f);

	if (auto info = DataTable::GetObjectInfo("Boat"))
	{
		auto boat = ObjectFactory::Create("Boat", boatPos, boatRot, boatScale, info);
		boat->m_name = "Boat";
		boat->Init();
		results.push_back(boat);
	}

	return results;
}
