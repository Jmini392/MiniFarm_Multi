#pragma once
#include "InventoryCore.h"
#include "SharedWallet.h"

#include <cstdint>

namespace ShopLogic
{
    enum class TradeFailure : std::uint8_t
    {
        None = 0,
        InvalidItem = 1,
        InvalidCount = 2,
        InvalidPrice = 3,
        PriceOverflow = 4,
        InsufficientMoney = 5,
        InsufficientItems = 6,
        ItemLimitExceeded = 7,
        MoneyLimitExceeded = 8
    };

    const char* GetTradeFailureMessage(TradeFailure reason);

    struct TradeResult
    {
        bool success;
        int totalPrice;
        TradeFailure reason;
    };

    // All players in a world pass the same wallet. The caller supplies matching
    // CropData and serializes the entire trade. Failure preserves both objects.
    TradeResult BuySeed(InventoryCore& inventory, SharedWallet& wallet, EItemID seedID,
        int count, const CropData& data);

    TradeResult SellCrop(InventoryCore& inventory, SharedWallet& wallet, EItemID cropID,
        int count, const CropData& data);
}
