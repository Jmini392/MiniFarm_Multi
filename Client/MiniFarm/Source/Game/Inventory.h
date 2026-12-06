#pragma once
#include "GameTypes.h"
#include "Common/InventoryCore.h"

class Inventory
{
public:
    Inventory();

	void DrawUI() const;

    InventoryCore& Core() { return m_core; }
    const InventoryCore& Core() const { return m_core; }
private:
	InventoryCore m_core;
};
