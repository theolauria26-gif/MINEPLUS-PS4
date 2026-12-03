#include "inventory_stacks.hpp"

namespace mineplus {

bool InventoryStacks::valid(const Slots& slots) {
    if (slots[0] != 0) return false;
    for (std::size_t i = 1; i < slots.size(); ++i) {
        if (slots[i] < 0 ||
            static_cast<std::uint32_t>(slots[i]) > stack_limit) return false;
    }
    return true;
}

bool InventoryStacks::transfer(Slots& slots, std::size_t from, std::size_t to,
                               std::uint32_t requested) {
    if (!valid(slots) || from == 0 || to == 0 ||
        from >= slot_count || to >= slot_count || from == to ||
        requested == 0 || slots[from] <= 0 || slots[to] < 0) return false;
    const auto source = static_cast<std::uint32_t>(slots[from]);
    const auto target = static_cast<std::uint32_t>(slots[to]);
    if (target != 0 && target > stack_limit) return false;
    const std::uint32_t moved = requested < source ? requested : source;
    if (moved > stack_limit - target) return false;
    slots[from] -= static_cast<std::int32_t>(moved);
    slots[to] += static_cast<std::int32_t>(moved);
    return true;
}

bool InventoryStacks::split(Slots& slots, std::size_t from,
                            std::size_t empty_to, std::uint32_t amount) {
    if (!valid(slots) || from == 0 || empty_to == 0 ||
        from >= slot_count || empty_to >= slot_count || from == empty_to ||
        amount == 0 || slots[from] <= 0 || slots[empty_to] != 0 ||
        amount >= static_cast<std::uint32_t>(slots[from])) return false;
    slots[from] -= static_cast<std::int32_t>(amount);
    slots[empty_to] = static_cast<std::int32_t>(amount);
    return true;
}

bool InventoryStacks::discard(Slots& slots, std::size_t index,
                              std::uint32_t amount) {
    if (!valid(slots) || index == 0 || index >= slot_count ||
        amount == 0 || slots[index] <= 0 ||
        amount > static_cast<std::uint32_t>(slots[index])) return false;
    slots[index] -= static_cast<std::int32_t>(amount);
    return true;
}

} // namespace mineplus
