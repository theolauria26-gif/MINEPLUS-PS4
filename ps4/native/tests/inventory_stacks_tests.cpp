#include "../inventory_stacks.hpp"

#include <cassert>
#include <iostream>

using namespace mineplus;

int main() {
    InventoryStacks::Slots slots{};
    slots[1] = 20;
    slots[2] = 15;

    assert(InventoryStacks::transfer(slots, 1, 2, 5));
    assert(slots[1] == 15 && slots[2] == 20);

    assert(InventoryStacks::split(slots, 1, 3, 6));
    assert(slots[1] == 9 && slots[3] == 6);

    assert(InventoryStacks::discard(slots, 3, 2));
    assert(slots[3] == 4);

    const auto before = slots;
    assert(InventoryStacks::transfer(slots, 1, 2, 9999));
    assert(slots[1] == 0 && slots[2] == 29 && slots[3] == 4);
    slots = before;
    assert(!InventoryStacks::split(slots, 1, 2, 2));
    assert(slots == before);
    assert(!InventoryStacks::discard(slots, 3, 5));
    assert(slots == before);

    assert(!InventoryStacks::transfer(slots, 0, 1, 1));
    assert(!InventoryStacks::transfer(slots, 1, 1, 1));
    assert(!InventoryStacks::split(slots, 1, 4, 9));
    assert(slots == before);

    auto full = InventoryStacks::Slots{};
    full[1] = 10;
    full[2] = static_cast<std::int32_t>(InventoryStacks::stack_limit);
    const auto full_before = full;
    assert(!InventoryStacks::transfer(full, 1, 2, 1));
    assert(full == full_before);

    auto invalid = slots;
    invalid[0] = 1;
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::discard(invalid, 1, 1));

    invalid = slots;
    invalid[5] = -1;
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::transfer(invalid, 1, 2, 1));

    invalid = slots;
    invalid[5] = static_cast<std::int32_t>(InventoryStacks::stack_limit + 1);
    assert(!InventoryStacks::valid(invalid));

    std::cout << "Native inventory stack tests passed\\n";
}
