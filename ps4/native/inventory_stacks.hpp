#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mineplus {

// A stack carries its item identity as well as its quantity. Without item_id,
// splitting into an empty slot would lose the item's type and merging unlike
// items would silently corrupt the inventory.
struct InventoryStack {
    std::uint16_t item_id = 0; // zero means empty
    std::uint32_t count = 0;

    bool operator==(const InventoryStack& other) const {
        return item_id == other.item_id && count == other.count;
    }
    bool operator!=(const InventoryStack& other) const {
        return !(*this == other);
    }
};

class InventoryStacks {
public:
    static constexpr std::size_t legacy_item_count = 31;
    static constexpr std::size_t slot_count = legacy_item_count + 1;
    static constexpr std::uint16_t max_item_id =
        static_cast<std::uint16_t>(legacy_item_count);
    static constexpr std::uint32_t stack_limit = 9999;
    using Slots = std::array<InventoryStack, slot_count>;
    using LegacyCounts = std::array<std::uint32_t, legacy_item_count>;

    // Convert the legacy 31 counters to identified stacks (slot 1..31).
    // Item IDs are the stable legacy counter index plus one; zero stays reserved.
    static bool from_legacy_counts(const LegacyCounts& counts, Slots& slots);
    static bool to_legacy_counts(const Slots& slots, LegacyCounts& counts);

    // Slot zero is reserved; occupied slots use legacy item IDs 1..31.
    static bool valid(const Slots& slots);
    // Query the aggregate quantity across all slots for one valid item ID.
    // Returns false for invalid inventories or IDs and leaves output untouched.
    static bool count_for_item(const Slots& slots, std::uint16_t item_id,
                               std::uint32_t& count);
    // Remaining legacy-representable capacity for an item across all slots.
    static bool capacity_for_item(const Slots& slots, std::uint16_t item_id,
                                  std::uint32_t& capacity);
    // Add an item atomically across existing matching stacks or an empty slot.
    // On failure (invalid ID, overflow, or no slot), the inventory is unchanged.
    static bool store(Slots& slots, std::uint16_t item_id, std::uint32_t amount);
    // Transfer as many requested items as fit, bounded by source count and
    // destination capacity. The destination must be empty or hold the same item.
    static bool transfer(Slots& slots, std::size_t from, std::size_t to,
                         std::uint32_t requested);
    // Split amount into an empty destination, preserving item identity.
    static bool split(Slots& slots, std::size_t from, std::size_t empty_to,
                      std::uint32_t amount);
    // Remove amount; an emptied slot is reset to the canonical empty value.
    static bool discard(Slots& slots, std::size_t index, std::uint32_t amount);
};

} // namespace mineplus
