#include "PCH.h"
#include "DataTable.h"

std::unordered_map<int, CropData> DataTable::s_crops;
std::unordered_map<std::string, ObjectInfo> DataTable::m_objects;

void DataTable::Init()
{
	LOG("DataTable Init");
	const std::string cropPath = "../../Shared/Data/crops.csv";
	LoadCrops(cropPath);
	LoadObjects("Data/object_table.csv");
}

void DataTable::LoadCrops(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        LOG_E("Cannot open crops CSV: %s", path.c_str());
        return;
    }

    std::string line;

    // 헤더 줄 건너뛰기
    std::getline(file, line);

    while (std::getline(file, line))
    {
        if (line.empty()) continue;

        std::stringstream ss(line);
        CropData data;
        std::string token;

        // id
        std::getline(ss, token, ',');
        int cropId = std::stoi(token);

        // name
        std::getline(ss, data.name, ',');

        // seedPrice
        std::getline(ss, token, ',');
        data.seedPrice = std::stoi(token);

        // sellPrice
        std::getline(ss, token, ',');
        data.sellPrice = std::stoi(token);

        // growStages
        std::getline(ss, token, ',');
        {
            std::stringstream gs(token);
            std::string t;
            while (std::getline(gs, t, '|'))
                data.stageTypes.push_back(t);
        }

        // waterStages
        std::getline(ss, token, ',');
        {
            std::stringstream ws(token);
            std::string t;
            while (std::getline(ws, t, '|'))
                data.waterStages.push_back(std::stof(t));
        }

        s_crops[cropId] = data;
    }
}

const CropData* DataTable::GetCrop(EItemID id)
{
    const auto it = s_crops.find(static_cast<int>(id));
    return it != s_crops.end() ? &it->second : nullptr;
}

void DataTable::LoadObjects(const std::string& path)
{
	std::ifstream file(path);
	std::string line;

	std::getline(file, line);

	while (std::getline(file, line))
	{
		if (line.empty()) continue;

		std::stringstream ss(line);
		std::string type, modelPath, texturePath;

		std::getline(ss, type, ',');
		std::getline(ss, modelPath, ',');
		std::getline(ss, texturePath, ',');

		ObjectInfo info;
		info.modelPath = modelPath;
		info.texturePath = texturePath;

		m_objects[type] = info;
	}
}

const ObjectInfo* DataTable::GetObjectInfo(const std::string& type)
{
	auto it = m_objects.find(type);
	if (it == m_objects.end())
		return nullptr;

	return &it->second;
}