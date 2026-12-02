#include "PCH.h"
#include "ObjectFactory.h"
#include "StaticProp.h"
#include "Crop.h"
#include "Shop.h"
#include "Boat.h"
#include "DataTable.h"

std::shared_ptr<GameObject> ObjectFactory::Create(
    const std::string& type,
    const glm::vec3& pos,
    const glm::vec3& rot,
    const glm::vec3& scale,
    const ObjectInfo* info
)
{
    if (type == "Field")
    {
        return std::make_shared<Crop>(pos, rot, scale, info->modelPath, info->texturePath);
    }
    else if (type == "House")
    {
        return std::make_shared<Shop>(pos, rot, scale, info->modelPath, info->texturePath);
    }
    else if (type == "Boat")
    {
        return std::make_shared<Boat>(pos, rot, scale, info->modelPath, info->texturePath);
    }

    return std::make_shared<StaticProp>(pos, rot, scale, info->modelPath, info->texturePath);
}

