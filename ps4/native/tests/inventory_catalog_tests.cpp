#include "../inventory_catalog.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

using namespace mineplus;

int main() {
    static_assert(InventoryCatalog::item_count == 25,
                  "native inventory UI must expose all 25 stored item types");

    assert(InventoryCatalog::count(InventoryCategory::All) == 25);
    assert(InventoryCatalog::count(InventoryCategory::Blocks) == 6);
    assert(InventoryCatalog::count(InventoryCategory::Materials) == 6);
    assert(InventoryCatalog::count(InventoryCategory::Crafted) == 4);
    assert(InventoryCatalog::count(InventoryCategory::Loot) == 9);

    std::array<bool, 31> seen{};
    for (std::size_t i = 0; i < InventoryCatalog::item_count; ++i) {
        const auto* entry = InventoryCatalog::item(i);
        assert(entry != nullptr);
        assert(entry->name != nullptr && entry->name[0] != '\0');
        assert(entry->inventory_index > 0 && entry->inventory_index < seen.size());
        assert(!seen[entry->inventory_index]);
        seen[entry->inventory_index] = true;
        assert(InventoryCatalog::item_at(InventoryCategory::All, i) == entry);
    }
    assert(InventoryCatalog::item(InventoryCatalog::item_count) == nullptr);

    const auto* wood = InventoryCatalog::item_at(InventoryCategory::Blocks, 3);
    assert(wood != nullptr && wood->inventory_index == 4);
    const auto* iron = InventoryCatalog::item_at(InventoryCategory::Materials, 2);
    assert(iron != nullptr && iron->inventory_index == 14);
    const auto* bars = InventoryCatalog::item_at(InventoryCategory::Crafted, 0);
    assert(bars != nullptr && bars->inventory_index == 18);
    const auto* sigil = InventoryCatalog::item_at(InventoryCategory::Loot, 8);
    assert(sigil != nullptr && sigil->inventory_index == 30);

    assert(InventoryCatalog::item_at(InventoryCategory::Blocks, 6) == nullptr);
    assert(InventoryCatalog::item_at(static_cast<InventoryCategory>(99), 0) == nullptr);
    assert(InventoryCatalog::count(static_cast<InventoryCategory>(99)) == 0);
    assert(std::string(InventoryCatalog::category_name(
        static_cast<InventoryCategory>(99))) == "ALL");

    auto category = InventoryCategory::All;
    category = InventoryCatalog::cycle(category, -1);
    assert(category == InventoryCategory::Loot);
    category = InventoryCatalog::cycle(category, 1);
    assert(category == InventoryCategory::All);
    category = InventoryCatalog::cycle(InventoryCategory::Blocks, 0);
    assert(category == InventoryCategory::Blocks);
    category = InventoryCatalog::cycle(static_cast<InventoryCategory>(99), 1);
    assert(category == InventoryCategory::Blocks);

    assert(InventoryCatalog::normalize_selection(InventoryCategory::All, 25) == 0);
    assert(InventoryCatalog::normalize_selection(InventoryCategory::Blocks, 11) == 5);
    assert(InventoryCatalog::normalize_selection(
        static_cast<InventoryCategory>(99), 7) == 0);
    assert(InventoryCatalog::move_selection(InventoryCategory::Blocks, 0, -1) == 5);
    assert(InventoryCatalog::move_selection(InventoryCategory::Blocks, 5, 1) == 0);
    assert(InventoryCatalog::move_selection(InventoryCategory::Materials, 2, 1) == 3);
    assert(InventoryCatalog::move_selection(InventoryCategory::All, 8, 0) == 8);
    assert(InventoryCatalog::move_selection(
        static_cast<InventoryCategory>(99), 0, 1) == 0);

    std::cout << "Native inventory catalog tests passed\n";
}
