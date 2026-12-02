#include "inventory_catalog.hpp"

#include <array>

namespace mineplus {
namespace {

constexpr std::array<InventoryItem, InventoryCatalog::item_count> items{{
    {1, "GRASS", InventoryCategory::Blocks},
    {2, "DIRT", InventoryCategory::Blocks},
    {3, "STONE", InventoryCategory::Blocks},
    {4, "WOOD", InventoryCategory::Blocks},
    {5, "MOSS", InventoryCategory::Blocks},
    {6, "CRYSTAL", InventoryCategory::Materials},
    {7, "BONE", InventoryCategory::Materials},
    {8, "DARKSTONE", InventoryCategory::Blocks},
    {14, "IRON ORE", InventoryCategory::Materials},
    {15, "OBSIDIAN", InventoryCategory::Materials},
    {16, "EMBER", InventoryCategory::Materials},
    {17, "RUNE", InventoryCategory::Materials},
    {18, "IRON BARS", InventoryCategory::Crafted},
    {19, "OBSIDIAN CORE", InventoryCategory::Crafted},
    {20, "EMBER CATALYST", InventoryCategory::Crafted},
    {21, "ANCIENT RUNE", InventoryCategory::Crafted},
    {22, "COINS", InventoryCategory::Loot},
    {23, "HERBS", InventoryCategory::Loot},
    {24, "BONE SHARDS", InventoryCategory::Loot},
    {25, "DUNGEON ORE", InventoryCategory::Loot},
    {26, "CRYSTAL SHARDS", InventoryCategory::Loot},
    {27, "RUNE FRAGMENTS", InventoryCategory::Loot},
    {28, "EMBER CORES", InventoryCategory::Loot},
    {29, "ANCIENT RELICS", InventoryCategory::Loot},
    {30, "BOSS SIGILS", InventoryCategory::Loot}
}};

constexpr std::array<const char*, InventoryCatalog::category_count> category_names{{
    "ALL", "BLOCKS", "MATERIALS", "CRAFTED", "LOOT"
}};

bool valid_category(InventoryCategory category) {
    return static_cast<std::size_t>(category) <
           InventoryCatalog::category_count;
}

} // namespace

const InventoryItem* InventoryCatalog::item(std::size_t index) {
    return index < items.size() ? &items[index] : nullptr;
}

const char* InventoryCatalog::category_name(InventoryCategory category) {
    return valid_category(category)
        ? category_names[static_cast<std::size_t>(category)]
        : category_names[0];
}

std::size_t InventoryCatalog::count(InventoryCategory category) {
    if (category == InventoryCategory::All) {
        return items.size();
    }
    if (!valid_category(category)) {
        return 0;
    }

    std::size_t result = 0;
    for (const auto& entry : items) {
        if (entry.category == category) {
            ++result;
        }
    }
    return result;
}

const InventoryItem* InventoryCatalog::item_at(
    InventoryCategory category, std::size_t filtered_index) {
    if (!valid_category(category)) {
        return nullptr;
    }

    if (category == InventoryCategory::All) {
        return item(filtered_index);
    }

    std::size_t match = 0;
    for (const auto& entry : items) {
        if (entry.category != category) {
            continue;
        }
        if (match == filtered_index) {
            return &entry;
        }
        ++match;
    }
    return nullptr;
}

std::size_t InventoryCatalog::normalize_selection(InventoryCategory category,
                                                         std::size_t selected_index) {
    const std::size_t visible_count = count(category);
    return visible_count == 0 ? 0 : selected_index % visible_count;
}

std::size_t InventoryCatalog::move_selection(InventoryCategory category,
                                              std::size_t selected_index,
                                              int direction) {
    const std::size_t visible_count = count(category);
    if (visible_count == 0 || direction == 0) {
        return normalize_selection(category, selected_index);
    }

    const std::size_t current = normalize_selection(category, selected_index);
    if (direction > 0) {
        return (current + 1) % visible_count;
    }
    return (current + visible_count - 1) % visible_count;
}

InventoryCategory InventoryCatalog::cycle(InventoryCategory current,
                                           int direction) {
    if (!valid_category(current)) {
        current = InventoryCategory::All;
    }
    if (direction == 0) {
        return current;
    }

    const int count = static_cast<int>(category_count);
    int index = static_cast<int>(current);
    index = (index + (direction > 0 ? 1 : count - 1)) % count;
    return static_cast<InventoryCategory>(index);
}

} // namespace mineplus
