#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mineplus {

class InventoryStacks {
public:
    static constexpr std::size_t slot_count = 31;
    static constexpr std::uint32_t stack_limit = 9999;
    using Slots = std::array<std::int32_t, slot_count>;

    // Slots are indexed exactly like the native save/inventory (1..30).
    // Slot zero is reserved and must remain empty.
    static bool valid(const Slots& slots);
    static bool transfer(Slots& slots, std::size_t from, std::size_t to,
                         std::uint32_t requested);
    static bool split(Slots& slots, std::size_t from, std::size_t empty_to,
                      std::uint32_t amount);
    static bool discard(Slots& slots, std::size_t index, std::uint32_t amount);
};

} // namespace mineplus
