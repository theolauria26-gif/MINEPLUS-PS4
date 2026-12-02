#pragma once

#include <cstddef>
#include <cstdint>

namespace mineplus {

enum class InventoryCategory : std::uint8_t {
    All = 0,
    Blocks,
    Materials,
    Crafted,
    Loot,
    Count
};

struct InventoryItem {
    std::uint8_t inventory_index = 0;
    const char* name = "";
    InventoryCategory category = InventoryCategory::All;
};

class InventoryCatalog {
public:
    static constexpr std::size_t item_count = 25;
    static constexpr std::size_t category_count =
        static_cast<std::size_t>(InventoryCategory::Count);

    static const InventoryItem* item(std::size_t index);
    static const char* category_name(InventoryCategory category);
    static std::size_t count(InventoryCategory category);
    static const InventoryItem* item_at(InventoryCategory category,
                                         std::size_t filtered_index);
    static std::size_t normalize_selection(InventoryCategory category,
                                           std::size_t selected_index);
    static std::size_t move_selection(InventoryCategory category,
                                      std::size_t selected_index,
                                      int direction);
    static InventoryCategory cycle(InventoryCategory current, int direction);
};

} // namespace mineplus
