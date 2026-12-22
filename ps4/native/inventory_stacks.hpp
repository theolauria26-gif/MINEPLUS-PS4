#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mineplus {

struct InventoryStack {
    std::uint16_t item_id = 0;
    std::uint32_t count = 0;
    bool operator==(const InventoryStack& other) const {
        return item_id == other.item_id && count == other.count;
    }
    bool operator!=(const InventoryStack& other) const { return !(*this == other); }
};

struct InventoryRecipeEntry {
    std::uint16_t item_id = 0;
    std::uint32_t amount = 0;
};

class InventoryStacks {
public:
    static constexpr std::size_t legacy_item_count = 31;
    static constexpr std::size_t slot_count = legacy_item_count + 1;
    static constexpr std::uint16_t max_item_id = static_cast<std::uint16_t>(legacy_item_count);
    static constexpr std::uint32_t stack_limit = 9999;
    using Slots = std::array<InventoryStack, slot_count>;
    using LegacyCounts = std::array<std::uint32_t, legacy_item_count>;

    static bool from_legacy_counts(const LegacyCounts& counts, Slots& slots);
    static bool to_legacy_counts(const Slots& slots, LegacyCounts& counts);
    static bool valid(const Slots& slots);
    static bool count_for_item(const Slots& slots, std::uint16_t item_id, std::uint32_t& count);
    static bool capacity_for_item(const Slots& slots, std::uint16_t item_id, std::uint32_t& capacity);
    static bool store(Slots& slots, std::uint16_t item_id, std::uint32_t amount);
    // Consume an exact aggregate amount from matching stacks in slot order.
    // Returns false without mutation when the inventory or request is invalid
    // or the total quantity is insufficient.
    static bool consume(Slots& slots, std::uint16_t item_id, std::uint32_t amount);
    // Apply all recipe costs and outputs as one transaction. Duplicate IDs are
    // aggregated; any invalid entry, missing ingredient or output-capacity
    // failure leaves the original inventory unchanged.
    static bool craft(Slots& slots, const InventoryRecipeEntry* costs,
                      std::size_t cost_count, const InventoryRecipeEntry* outputs,
                      std::size_t output_count);
    static bool transfer(Slots& slots, std::size_t from, std::size_t to, std::uint32_t requested);
    // Exchange two occupied/empty inventory slots without changing item totals.
    // Slot zero, identical indices and invalid inventories are rejected atomically.
    static bool swap_slots(Slots& slots, std::size_t first, std::size_t second);
    // Drop one stack onto another: move into an empty slot, merge matching IDs,
    // or exchange different IDs. Invalid requests leave the inventory unchanged.
    static bool place_slot(Slots& slots, std::size_t from, std::size_t to);
    static bool split(Slots& slots, std::size_t from, std::size_t empty_to, std::uint32_t amount);
    static bool discard(Slots& slots, std::size_t index, std::uint32_t amount);

    // Merge duplicate item IDs into their lowest occupied slot, preserving
    // item totals and item ordering. Returns false without mutation if invalid.
    static bool compact(Slots& slots);
};

} // namespace mineplus
