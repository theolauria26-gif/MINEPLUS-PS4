#include "inventory_stacks.hpp"

#include <algorithm>
#include <array>

namespace mineplus {

bool InventoryStacks::from_legacy_counts(const LegacyCounts& counts, Slots& slots) {
    Slots candidate{};
    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (counts[i] > stack_limit) return false;
        if (counts[i] != 0) candidate[i + 1] = InventoryStack{static_cast<std::uint16_t>(i + 1), counts[i]};
    }
    slots = candidate;
    return true;
}

bool InventoryStacks::to_legacy_counts(const Slots& slots, LegacyCounts& counts) {
    if (!valid(slots)) return false;
    LegacyCounts candidate{};
    for (std::size_t i = 1; i < slots.size(); ++i) {
        if (slots[i].count == 0) continue;
        const std::size_t index = static_cast<std::size_t>(slots[i].item_id - 1);
        if (index >= candidate.size()) return false;
        candidate[index] += slots[i].count;
    }
    counts = candidate;
    return true;
}

bool InventoryStacks::valid(const Slots& slots) {
    if (slots[0] != InventoryStack{}) return false;
    std::array<std::uint32_t, legacy_item_count + 1> totals{};
    for (std::size_t i = 1; i < slots.size(); ++i) {
        const auto& stack = slots[i];
        if (stack.count > stack_limit || (stack.count == 0) != (stack.item_id == 0) ||
            stack.item_id > max_item_id) return false;
        if (stack.count != 0) {
            const std::size_t id = stack.item_id;
            if (stack.count > stack_limit - totals[id]) return false;
            totals[id] += stack.count;
        }
    }
    return true;
}

bool InventoryStacks::count_for_item(const Slots& slots, std::uint16_t item_id,
                                     std::uint32_t& count) {
    if (!valid(slots) || item_id == 0 || item_id > max_item_id) return false;
    std::uint32_t total = 0;
    for (std::size_t i = 1; i < slots.size(); ++i)
        if (slots[i].item_id == item_id) total += slots[i].count;
    count = total;
    return true;
}

bool InventoryStacks::capacity_for_item(const Slots& slots, std::uint16_t item_id,
                                        std::uint32_t& capacity) {
    std::uint32_t current = 0;
    if (!count_for_item(slots, item_id, current)) return false;
    capacity = stack_limit - current;
    return true;
}

bool InventoryStacks::store(Slots& slots, std::uint16_t item_id, std::uint32_t amount) {
    if (!valid(slots) || item_id == 0 || item_id > max_item_id || amount == 0) return false;
    std::uint32_t current = 0;
    if (!count_for_item(slots, item_id, current) || amount > stack_limit - current) return false;
    Slots candidate = slots;
    std::uint32_t remaining = amount;
    for (std::size_t i = 1; i < candidate.size() && remaining != 0; ++i) {
        if (candidate[i].item_id != item_id) continue;
        const std::uint32_t added = std::min(remaining, stack_limit - candidate[i].count);
        candidate[i].count += added;
        remaining -= added;
    }
    if (remaining != 0) {
        for (std::size_t i = 1; i < candidate.size(); ++i) {
            if (candidate[i] != InventoryStack{}) continue;
            candidate[i] = InventoryStack{item_id, remaining};
            remaining = 0;
            break;
        }
    }
    if (remaining != 0 || !valid(candidate)) return false;
    slots = candidate;
    return true;
}

bool InventoryStacks::consume(Slots& slots, std::uint16_t item_id, std::uint32_t amount) {
    if (!valid(slots) || item_id == 0 || item_id > max_item_id || amount == 0)
        return false;

    std::uint32_t available = 0;
    if (!count_for_item(slots, item_id, available) || amount > available)
        return false;

    Slots candidate = slots;
    std::uint32_t remaining = amount;
    for (std::size_t i = 1; i < candidate.size() && remaining != 0; ++i) {
        if (candidate[i].item_id != item_id) continue;
        const std::uint32_t removed = std::min(remaining, candidate[i].count);
        candidate[i].count -= removed;
        remaining -= removed;
        if (candidate[i].count == 0) candidate[i] = InventoryStack{};
    }

    if (remaining != 0 || !valid(candidate)) return false;
    slots = candidate;
    return true;
}

bool InventoryStacks::craft(Slots& slots, const InventoryRecipeEntry* costs,
                            std::size_t cost_count,
                            const InventoryRecipeEntry* outputs,
                            std::size_t output_count) {
    if (!valid(slots) || cost_count == 0 || output_count == 0 ||
        costs == nullptr || outputs == nullptr ||
        cost_count > legacy_item_count || output_count > legacy_item_count)
        return false;

    std::array<std::uint32_t, legacy_item_count + 1> cost_totals{};
    std::array<std::uint32_t, legacy_item_count + 1> output_totals{};
    for (std::size_t i = 0; i < cost_count; ++i) {
        const auto& entry = costs[i];
        if (entry.item_id == 0 || entry.item_id > max_item_id || entry.amount == 0)
            return false;
        auto& total = cost_totals[entry.item_id];
        if (entry.amount > stack_limit - total) return false;
        total += entry.amount;
    }
    for (std::size_t i = 0; i < output_count; ++i) {
        const auto& entry = outputs[i];
        if (entry.item_id == 0 || entry.item_id > max_item_id || entry.amount == 0)
            return false;
        auto& total = output_totals[entry.item_id];
        if (entry.amount > stack_limit - total) return false;
        total += entry.amount;
    }

    Slots candidate = slots;
    for (std::size_t id = 1; id <= max_item_id; ++id) {
        if (cost_totals[id] != 0 &&
            !consume(candidate, static_cast<std::uint16_t>(id), cost_totals[id]))
            return false;
    }
    for (std::size_t id = 1; id <= max_item_id; ++id) {
        if (output_totals[id] != 0 &&
            !store(candidate, static_cast<std::uint16_t>(id), output_totals[id]))
            return false;
    }
    if (!valid(candidate)) return false;
    slots = candidate;
    return true;
}

bool InventoryStacks::swap_slots(Slots& slots, std::size_t first, std::size_t second) {
    if (!valid(slots) || first == 0 || second == 0 ||
        first >= slot_count || second >= slot_count || first == second)
        return false;

    std::swap(slots[first], slots[second]);
    return true;
}

bool InventoryStacks::place_slot(Slots& slots, std::size_t from, std::size_t to) {
    if (!valid(slots) || from == 0 || to == 0 || from >= slot_count ||
        to >= slot_count || from == to || slots[from].count == 0)
        return false;

    Slots candidate = slots;
    if (candidate[to].count == 0) {
        candidate[to] = candidate[from];
        candidate[from] = InventoryStack{};
    } else if (candidate[to].item_id == candidate[from].item_id) {
        // valid() guarantees the aggregate of an item never exceeds stack_limit,
        // so merging two matching stacks cannot overflow the destination.
        candidate[to].count += candidate[from].count;
        candidate[from] = InventoryStack{};
    } else {
        std::swap(candidate[from], candidate[to]);
    }

    if (!valid(candidate)) return false;
    slots = candidate;
    return true;
}

bool InventoryStacks::transfer(Slots& slots, std::size_t from, std::size_t to,
                               std::uint32_t requested) {
    if (!valid(slots) || from == 0 || to == 0 || from >= slot_count ||
        to >= slot_count || from == to || requested == 0 || slots[from].count == 0) return false;
    const auto source = slots[from];
    const auto target = slots[to];
    if (target.count != 0 && target.item_id != source.item_id) return false;
    const std::uint32_t moved = std::min(requested,
        std::min(source.count, stack_limit - target.count));
    if (moved == 0) return false;
    slots[from].count -= moved;
    if (slots[from].count == 0) slots[from] = InventoryStack{};
    if (slots[to].count == 0) slots[to].item_id = source.item_id;
    slots[to].count += moved;
    return true;
}

bool InventoryStacks::split(Slots& slots, std::size_t from, std::size_t empty_to,
                            std::uint32_t amount) {
    if (!valid(slots) || from == 0 || empty_to == 0 || from >= slot_count ||
        empty_to >= slot_count || from == empty_to || amount == 0 ||
        slots[from].count == 0 || slots[empty_to] != InventoryStack{} ||
        amount >= slots[from].count) return false;
    slots[from].count -= amount;
    slots[empty_to] = InventoryStack{slots[from].item_id, amount};
    return true;
}

bool InventoryStacks::discard(Slots& slots, std::size_t index, std::uint32_t amount) {
    if (!valid(slots) || index == 0 || index >= slot_count || amount == 0 ||
        slots[index].count == 0 || amount > slots[index].count) return false;
    slots[index].count -= amount;
    if (slots[index].count == 0) slots[index] = InventoryStack{};
    return true;
}

bool InventoryStacks::compact(Slots& slots) {
    if (!valid(slots)) return false;
    Slots candidate{};
    std::array<bool, legacy_item_count + 1> seen{};
    for (std::size_t i = 1; i < slots.size(); ++i) {
        const auto& stack = slots[i];
        if (stack.count == 0) continue;
        const std::size_t id = stack.item_id;
        if (!seen[id]) {
            candidate[i] = stack;
            seen[id] = true;
        } else {
            std::size_t target = 1;
            while (target < candidate.size() && candidate[target].item_id != stack.item_id)
                ++target;
            if (target == candidate.size()) return false;
            candidate[target].count += stack.count;
        }
    }
    if (!valid(candidate)) return false;
    slots = candidate;
    return true;
}

} // namespace mineplus
