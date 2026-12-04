#include "../inventory_stacks.hpp"

#include <cassert>
#include <iostream>

using namespace mineplus;

int main() {
    InventoryStacks::Slots slots{};
    slots[1] = InventoryStack{7, 20};
    slots[2] = InventoryStack{7, 15};

    assert(InventoryStacks::transfer(slots, 1, 2, 5));
    assert(slots[1] == InventoryStack{7, 15});
    assert(slots[2] == InventoryStack{7, 20});

    assert(InventoryStacks::split(slots, 1, 3, 6));
    assert(slots[1] == InventoryStack{7, 9});
    assert(slots[3] == InventoryStack{7, 6});

    assert(InventoryStacks::discard(slots, 3, 2));
    assert(slots[3] == InventoryStack{7, 4});

    const auto before = slots;
    assert(InventoryStacks::transfer(slots, 1, 2, 9999));
    assert(slots[1] == InventoryStack{});
    assert(slots[2] == InventoryStack{7, 29});
    assert(slots[3] == InventoryStack{7, 4});

    slots = before;
    assert(!InventoryStacks::split(slots, 1, 2, 2));
    assert(slots == before);
    assert(!InventoryStacks::discard(slots, 3, 5));
    assert(slots == before);

    // Empty destinations inherit the source item identity.
    assert(InventoryStacks::transfer(slots, 3, 4, 2));
    assert(slots[4] == InventoryStack{7, 2});
    assert(slots[3] == InventoryStack{7, 2});

    // A destination holding a different item must never be merged.
    auto mixed = InventoryStacks::Slots{};
    mixed[1] = InventoryStack{7, 10};
    mixed[2] = InventoryStack{8, 4};
    const auto mixed_before = mixed;
    assert(!InventoryStacks::transfer(mixed, 1, 2, 3));
    assert(mixed == mixed_before);

    assert(!InventoryStacks::transfer(slots, 0, 1, 1));
    assert(!InventoryStacks::transfer(slots, 1, 1, 1));
    assert(!InventoryStacks::split(slots, 1, 4, 9));

    auto full = InventoryStacks::Slots{};
    full[1] = InventoryStack{7, 10};
    full[2] = InventoryStack{7, InventoryStacks::stack_limit};
    const auto full_before = full;
    assert(!InventoryStacks::transfer(full, 1, 2, 1));
    assert(full == full_before);

    auto invalid = slots;
    invalid[0] = InventoryStack{1, 1};
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::discard(invalid, 1, 1));

    invalid = slots;
    invalid[5] = InventoryStack{0, 1}; // non-empty stack without identity
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::transfer(invalid, 1, 2, 1));

    invalid = slots;
    invalid[5] = InventoryStack{7, InventoryStacks::stack_limit + 1};
    assert(!InventoryStacks::valid(invalid));

    invalid = slots;
    invalid[5] = InventoryStack{7, 0}; // empty stack with a stale identity
    assert(!InventoryStacks::valid(invalid));

    std::cout << "Native inventory stack identity tests passed\n";
}
