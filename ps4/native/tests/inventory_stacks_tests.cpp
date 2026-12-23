#include "../inventory_stacks.hpp"

#include <cassert>
#include <iostream>

using namespace mineplus;

static void expect_stack(const InventoryStacks::Slots& slots, std::size_t index,
                         std::uint16_t item_id, std::uint32_t count) {
    assert(slots[index].item_id == item_id);
    assert(slots[index].count == count);
}

int main() {
    InventoryStacks::Slots slots{};
    slots[1] = InventoryStack{7, 20};
    slots[2] = InventoryStack{7, 15};

    assert(InventoryStacks::transfer(slots, 1, 2, 5));
    expect_stack(slots, 1, 7, 15);
    expect_stack(slots, 2, 7, 20);

    assert(InventoryStacks::split(slots, 1, 3, 6));
    expect_stack(slots, 1, 7, 9);
    expect_stack(slots, 3, 7, 6);

    assert(InventoryStacks::discard(slots, 3, 2));
    expect_stack(slots, 3, 7, 4);

    const auto before = slots;
    assert(InventoryStacks::transfer(slots, 1, 2, 9999));
    assert(slots[1] == InventoryStack{});
    expect_stack(slots, 2, 7, 29);
    expect_stack(slots, 3, 7, 4);

    slots = before;
    assert(!InventoryStacks::split(slots, 1, 2, 2));
    assert(slots == before);
    assert(!InventoryStacks::discard(slots, 3, 5));
    assert(slots == before);

    assert(InventoryStacks::transfer(slots, 3, 4, 2));
    expect_stack(slots, 4, 7, 2);
    expect_stack(slots, 3, 7, 2);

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

    // A valid inventory may hold at most 9,999 units per item across all
    // slots. A request larger than the source moves only the available amount.
    // A state whose aggregate already exceeds the limit must be rejected.
    auto partial = InventoryStacks::Slots{};
    partial[1] = InventoryStack{9, 9};
    partial[2] = InventoryStack{9, InventoryStacks::stack_limit - 9};
    assert(InventoryStacks::valid(partial));
    assert(InventoryStacks::transfer(partial, 1, 2, 20));
    expect_stack(partial, 1, 0, 0);
    expect_stack(partial, 2, 9, InventoryStacks::stack_limit);
    const auto partial_full = partial;
    assert(!InventoryStacks::transfer(partial, 1, 2, 20));
    assert(partial == partial_full);

    auto over_limit = InventoryStacks::Slots{};
    over_limit[1] = InventoryStack{9, 80};
    over_limit[2] = InventoryStack{9, InventoryStacks::stack_limit - 9 + 80};
    assert(!InventoryStacks::valid(over_limit));
    const auto over_limit_before = over_limit;
    assert(!InventoryStacks::transfer(over_limit, 1, 2, 20));
    assert(over_limit == over_limit_before);

    auto invalid = slots;
    invalid[0] = InventoryStack{1, 1};
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::discard(invalid, 1, 1));

    invalid = slots;
    invalid[5] = InventoryStack{0, 1};
    assert(!InventoryStacks::valid(invalid));
    assert(!InventoryStacks::transfer(invalid, 1, 2, 1));

    invalid = slots;
    invalid[5] = InventoryStack{7, InventoryStacks::stack_limit + 1};
    assert(!InventoryStacks::valid(invalid));

    invalid = slots;
    invalid[5] = InventoryStack{7, 0};
    assert(!InventoryStacks::valid(invalid));

    invalid = slots;
    invalid[5] = InventoryStack{
        static_cast<std::uint16_t>(InventoryStacks::max_item_id + 1), 1};
    assert(!InventoryStacks::valid(invalid));
    const auto out_of_range_before = invalid;
    assert(!InventoryStacks::transfer(invalid, 1, 2, 1));
    assert(invalid == out_of_range_before);
    assert(!InventoryStacks::discard(invalid, 5, 1));
    assert(invalid == out_of_range_before);

    for (std::uint16_t item = 1; item <= 12; ++item) {
        InventoryStacks::Slots sweep{};
        sweep[1] = InventoryStack{item, 100};
        sweep[2] = InventoryStack{item, 50};
        const std::uint32_t total_before =
            sweep[1].count + sweep[2].count;
        assert(InventoryStacks::transfer(sweep, 1, 3, 37));
        assert(InventoryStacks::split(sweep, 2, 4, 11));
        const std::uint32_t total_after =
            sweep[1].count + sweep[2].count +
            sweep[3].count + sweep[4].count;
        assert(total_after == total_before);
        assert(InventoryStacks::valid(sweep));
        for (std::size_t slot = 1; slot < sweep.size(); ++slot) {
            if (sweep[slot].count != 0)
                assert(sweep[slot].item_id == item);
        }
    }

    InventoryStacks::LegacyCounts legacy{};
    legacy[0] = 64;
    legacy[14] = 32;
    legacy[30] = 9;
    InventoryStacks::Slots converted{};
    assert(InventoryStacks::from_legacy_counts(legacy, converted));
    expect_stack(converted, 1, 1, 64);
    expect_stack(converted, 15, 15, 32);
    expect_stack(converted, 31, 31, 9);
    assert(InventoryStacks::split(converted, 15, 2, 12));
    InventoryStacks::LegacyCounts round_trip{};
    assert(InventoryStacks::to_legacy_counts(converted, round_trip));
    assert(round_trip == legacy);

    auto invalid_legacy = legacy;
    invalid_legacy[7] = InventoryStacks::stack_limit + 1;
    const auto converted_before = converted;
    assert(!InventoryStacks::from_legacy_counts(invalid_legacy, converted));
    assert(converted == converted_before);

    auto duplicate_overflow = InventoryStacks::Slots{};
    duplicate_overflow[1] = InventoryStack{4, 6000};
    duplicate_overflow[2] = InventoryStack{4, 5000};
    assert(!InventoryStacks::valid(duplicate_overflow));
    const auto duplicate_before = duplicate_overflow;
    assert(!InventoryStacks::transfer(duplicate_overflow, 1, 3, 1));
    assert(duplicate_overflow == duplicate_before);
    const auto round_trip_before = round_trip;
    assert(!InventoryStacks::to_legacy_counts(duplicate_overflow, round_trip));
    assert(round_trip == round_trip_before);

    // Exercise every legacy item ID through conversion, split, transfer,
    // discard and round-trip. This guards the first and last IDs as well as
    // the middle of the supported domain.
    for (std::uint16_t item = 1; item <= InventoryStacks::max_item_id; ++item) {
        InventoryStacks::LegacyCounts source_counts{};
        source_counts[item - 1] = 100u + item;
        InventoryStacks::Slots round_trip_slots{};
        assert(InventoryStacks::from_legacy_counts(source_counts, round_trip_slots));
        const std::size_t spare = item == InventoryStacks::max_item_id ? 1u : 31u;
        assert(InventoryStacks::split(round_trip_slots, item, spare, 25));
        assert(InventoryStacks::transfer(round_trip_slots, spare, item, 10));
        assert(InventoryStacks::discard(round_trip_slots, spare, 5));
        InventoryStacks::LegacyCounts actual_counts{};
        assert(InventoryStacks::to_legacy_counts(round_trip_slots, actual_counts));
        auto expected_counts = source_counts;
        expected_counts[item - 1] -= 5;
        assert(actual_counts == expected_counts);
    }

    // The legacy codec permits exactly 9,999 units per material even when
    // those units are distributed across several identified slots.
    auto exact_limit = InventoryStacks::Slots{};
    exact_limit[1] = InventoryStack{12, 5000};
    exact_limit[2] = InventoryStack{12, 4999};
    assert(InventoryStacks::valid(exact_limit));
    InventoryStacks::LegacyCounts exact_counts{};
    assert(InventoryStacks::to_legacy_counts(exact_limit, exact_counts));
    assert(exact_counts[11] == InventoryStacks::stack_limit);
    assert(InventoryStacks::discard(exact_limit, 2, 1));
    assert(InventoryStacks::valid(exact_limit));
    assert(InventoryStacks::to_legacy_counts(exact_limit, exact_counts));
    assert(exact_counts[11] == InventoryStacks::stack_limit - 1);

    // Aggregate queries must include every split slot and respect invalid input.
    auto queried = InventoryStacks::Slots{};
    queried[1] = InventoryStack{6, 120};
    queried[4] = InventoryStack{6, 35};
    queried[7] = InventoryStack{9, 200};
    std::uint32_t item_count = 777;
    assert(InventoryStacks::count_for_item(queried, 6, item_count));
    assert(item_count == 155);
    std::uint32_t item_capacity = 0;
    assert(InventoryStacks::capacity_for_item(queried, 6, item_capacity));
    assert(item_capacity == InventoryStacks::stack_limit - 155);
    assert(InventoryStacks::count_for_item(queried, 31, item_count));
    assert(item_count == 0);
    const auto count_before_invalid = item_count;
    assert(!InventoryStacks::count_for_item(queried, 0, item_count));
    assert(item_count == count_before_invalid);
    assert(!InventoryStacks::capacity_for_item(queried, 32, item_capacity));
    const auto invalid_query = InventoryStacks::Slots{InventoryStack{1, 1}};
    assert(!InventoryStacks::count_for_item(invalid_query, 6, item_count));
    assert(item_count == count_before_invalid);

    // Pickup/storage is atomic: merge into existing stacks, or create a
    // new identified stack when the item is not present.
    auto stored = InventoryStacks::Slots{};
    stored[2] = InventoryStack{5, 4000};
    stored[8] = InventoryStack{5, 2000};
    assert(InventoryStacks::store(stored, 5, 3000));
    std::uint32_t stored_total = 0;
    assert(InventoryStacks::count_for_item(stored, 5, stored_total));
    assert(stored_total == 9000);
    assert(InventoryStacks::store(stored, 5, 999));
    assert(InventoryStacks::count_for_item(stored, 5, stored_total));
    assert(stored_total == InventoryStacks::stack_limit);
    const auto stored_full = stored;
    assert(!InventoryStacks::store(stored, 5, 1));
    assert(stored == stored_full);
    assert(InventoryStacks::store(stored, 31, 42));
    expect_stack(stored, 1, 31, 42);
    const auto stored_before_invalid = stored;
    assert(!InventoryStacks::store(stored, 0, 1));
    assert(stored == stored_before_invalid);
    assert(!InventoryStacks::store(stored, 6, 0));
    assert(stored == stored_before_invalid);

    // If every usable slot is occupied by other valid item IDs, a pickup
    // for an absent ID must fail atomically instead of overwriting a stack.
    auto no_space = InventoryStacks::Slots{};
    for (std::size_t slot = 1; slot < no_space.size(); ++slot) {
        const std::uint16_t id = static_cast<std::uint16_t>(
            slot == InventoryStacks::max_item_id ? 1 : slot);
        no_space[slot] = InventoryStack{id, 100};
    }
    assert(InventoryStacks::valid(no_space));
    const auto no_space_before = no_space;
    assert(!InventoryStacks::store(no_space, InventoryStacks::max_item_id, 1));
    assert(no_space == no_space_before);

    // Exact consumption spans matching stacks in slot order and is atomic.
    auto consumed = InventoryStacks::Slots{};
    consumed[2] = InventoryStack{14, 30};
    consumed[6] = InventoryStack{14, 45};
    consumed[9] = InventoryStack{3, 12};
    assert(InventoryStacks::consume(consumed, 14, 50));
    expect_stack(consumed, 2, 0, 0);
    expect_stack(consumed, 6, 14, 25);
    expect_stack(consumed, 9, 3, 12);
    std::uint32_t consumed_total = 0;
    assert(InventoryStacks::count_for_item(consumed, 14, consumed_total));
    assert(consumed_total == 25);
    const auto consumed_before_failure = consumed;
    assert(!InventoryStacks::consume(consumed, 14, 26));
    assert(consumed == consumed_before_failure);
    assert(!InventoryStacks::consume(consumed, 14, 0));
    assert(consumed == consumed_before_failure);
    assert(!InventoryStacks::consume(consumed, 0, 1));
    assert(consumed == consumed_before_failure);
    assert(!InventoryStacks::consume(consumed, 32, 1));
    assert(consumed == consumed_before_failure);
    auto invalid_for_consume = consumed;
    invalid_for_consume[0] = InventoryStack{1, 1};
    const auto invalid_consume_before = invalid_for_consume;
    assert(!InventoryStacks::consume(invalid_for_consume, 14, 1));
    assert(invalid_for_consume == invalid_consume_before);

    // Compaction keeps each item's first occupied slot and merges later duplicates.
    auto fragmented = InventoryStacks::Slots{};
    fragmented[2] = InventoryStack{3, 120};
    fragmented[5] = InventoryStack{8, 40};
    fragmented[9] = InventoryStack{3, 80};
    fragmented[12] = InventoryStack{8, 60};
    fragmented[20] = InventoryStack{1, 7};
    assert(InventoryStacks::compact(fragmented));
    expect_stack(fragmented, 2, 3, 200);
    expect_stack(fragmented, 5, 8, 100);
    expect_stack(fragmented, 9, 0, 0);
    expect_stack(fragmented, 12, 0, 0);
    expect_stack(fragmented, 20, 1, 7);
    assert(InventoryStacks::valid(fragmented));
    InventoryStacks::LegacyCounts compacted_counts{};
    assert(InventoryStacks::to_legacy_counts(fragmented, compacted_counts));
    assert(compacted_counts[2] == 200);
    assert(compacted_counts[7] == 100);
    assert(compacted_counts[0] == 7);
    const auto compacted_once = fragmented;
    assert(InventoryStacks::compact(fragmented));
    assert(fragmented == compacted_once);

    auto corrupt_for_compaction = fragmented;
    corrupt_for_compaction[0] = InventoryStack{1, 1};
    const auto corrupt_before = corrupt_for_compaction;
    assert(!InventoryStacks::compact(corrupt_for_compaction));
    assert(corrupt_for_compaction == corrupt_before);

    // Crafting is a single inventory transaction: aggregate duplicate costs,
    // consume across slots, then store every output. No partial state is kept.
    auto recipe_inventory = InventoryStacks::Slots{};
    recipe_inventory[2] = InventoryStack{14, 30};
    recipe_inventory[6] = InventoryStack{14, 45};
    recipe_inventory[9] = InventoryStack{3, 12};
    const InventoryRecipeEntry recipe_costs[] = {
        {14, 40}, {14, 10}, {3, 5}
    };
    const InventoryRecipeEntry recipe_outputs[] = {
        {8, 2}, {9, 1}
    };
    assert(InventoryStacks::craft(recipe_inventory, recipe_costs, 3,
                                  recipe_outputs, 2));
    assert(InventoryStacks::count_for_item(recipe_inventory, 14, item_count));
    assert(item_count == 25);
    assert(InventoryStacks::count_for_item(recipe_inventory, 3, item_count));
    assert(item_count == 7);
    assert(InventoryStacks::count_for_item(recipe_inventory, 8, item_count));
    assert(item_count == 2);
    assert(InventoryStacks::count_for_item(recipe_inventory, 9, item_count));
    assert(item_count == 1);

    const auto recipe_before_failure = recipe_inventory;
    const InventoryRecipeEntry insufficient_cost[] = {{14, 26}};
    assert(!InventoryStacks::craft(recipe_inventory, insufficient_cost, 1,
                                   recipe_outputs, 2));
    assert(recipe_inventory == recipe_before_failure);
    const InventoryRecipeEntry invalid_cost[] = {{0, 1}};
    assert(!InventoryStacks::craft(recipe_inventory, invalid_cost, 1,
                                   recipe_outputs, 2));
    assert(recipe_inventory == recipe_before_failure);
    assert(!InventoryStacks::craft(recipe_inventory, recipe_costs, 3,
                                   nullptr, 1));
    assert(recipe_inventory == recipe_before_failure);

    // Output-capacity failure after costs have been applied to the temporary
    // candidate must still leave the source inventory untouched.
    auto recipe_full = InventoryStacks::Slots{};
    for (std::size_t slot = 1; slot < recipe_full.size(); ++slot) {
        const auto id = static_cast<std::uint16_t>(slot);
        recipe_full[slot] = InventoryStack{id, id == 31 ? 9999u : 10u};
    }
    const auto recipe_full_before = recipe_full;
    const InventoryRecipeEntry full_cost[] = {{1, 1}};
    const InventoryRecipeEntry full_output[] = {{31, 1}};
    assert(!InventoryStacks::craft(recipe_full, full_cost, 1, full_output, 1));
    assert(recipe_full == recipe_full_before);

    // A recipe may consume and return the same material. Capacity must be
    // evaluated after costs are removed, not against the pre-craft inventory.
    auto recycle_inventory = InventoryStacks::Slots{};
    recycle_inventory[4] = InventoryStack{5, InventoryStacks::stack_limit};
    const InventoryRecipeEntry recycle_cost[] = {{5, 500}};
    const InventoryRecipeEntry recycle_output[] = {{5, 500}};
    const auto recycle_before = recycle_inventory;
    assert(InventoryStacks::craft(recycle_inventory, recycle_cost, 1,
                                  recycle_output, 1));
    assert(recycle_inventory == recycle_before);

    // Repeated output IDs are aggregated into the same resulting material
    // total, independent of how many output entries describe that item.
    auto duplicate_output_inventory = InventoryStacks::Slots{};
    duplicate_output_inventory[3] = InventoryStack{1, 2};
    const InventoryRecipeEntry duplicate_output_cost[] = {{1, 2}};
    const InventoryRecipeEntry duplicate_outputs[] = {
        {2, 3}, {2, 4}, {3, 1}
    };
    assert(InventoryStacks::craft(duplicate_output_inventory,
                                  duplicate_output_cost, 1,
                                  duplicate_outputs, 3));
    assert(InventoryStacks::count_for_item(duplicate_output_inventory, 2,
                                           item_count));
    assert(item_count == 7);
    assert(InventoryStacks::count_for_item(duplicate_output_inventory, 3,
                                           item_count));
    assert(item_count == 1);
    assert(InventoryStacks::count_for_item(duplicate_output_inventory, 1,
                                           item_count));
    assert(item_count == 0);

    // Drop behavior moves into empty slots, merges matching items, and
    // exchanges different items. Every rejected operation is atomic.
    auto place_inventory = InventoryStacks::Slots{};
    place_inventory[2] = InventoryStack{4, 120};
    place_inventory[7] = InventoryStack{4, 35};
    place_inventory[11] = InventoryStack{19, 9};
    assert(InventoryStacks::place_slot(place_inventory, 2, 5));
    expect_stack(place_inventory, 2, 0, 0);
    expect_stack(place_inventory, 5, 4, 120);
    assert(InventoryStacks::place_slot(place_inventory, 7, 5));
    expect_stack(place_inventory, 7, 0, 0);
    expect_stack(place_inventory, 5, 4, 155);
    assert(InventoryStacks::place_slot(place_inventory, 5, 11));
    expect_stack(place_inventory, 5, 19, 9);
    expect_stack(place_inventory, 11, 4, 155);
    assert(InventoryStacks::valid(place_inventory));

    const auto place_before_failure = place_inventory;
    assert(!InventoryStacks::place_slot(place_inventory, 2, 5));
    assert(!InventoryStacks::place_slot(place_inventory, 5, 5));
    assert(!InventoryStacks::place_slot(place_inventory, 0, 5));
    assert(!InventoryStacks::place_slot(place_inventory, 5, InventoryStacks::slot_count));
    assert(place_inventory == place_before_failure);
    auto corrupt_for_place = place_inventory;
    corrupt_for_place[0] = InventoryStack{1, 1};
    const auto corrupt_place_before = corrupt_for_place;
    assert(!InventoryStacks::place_slot(corrupt_for_place, 5, 11));
    assert(corrupt_for_place == corrupt_place_before);

    // Drag-and-drop slot exchange preserves both stacks and aggregate totals.
    auto swap_inventory = InventoryStacks::Slots{};
    swap_inventory[2] = InventoryStack{4, 120};
    swap_inventory[7] = InventoryStack{19, 35};
    const auto swap_before = swap_inventory;
    assert(InventoryStacks::swap_slots(swap_inventory, 2, 7));
    expect_stack(swap_inventory, 2, 19, 35);
    expect_stack(swap_inventory, 7, 4, 120);
    assert(InventoryStacks::valid(swap_inventory));
    assert(InventoryStacks::swap_slots(swap_inventory, 2, 7));
    assert(swap_inventory == swap_before);

    // Moving a stack into an empty slot is also a pure exchange.
    assert(InventoryStacks::swap_slots(swap_inventory, 2, 11));
    expect_stack(swap_inventory, 2, 0, 0);
    expect_stack(swap_inventory, 11, 4, 120);
    const auto empty_swap_before = swap_inventory;
    assert(!InventoryStacks::swap_slots(swap_inventory, 11, 11));
    assert(!InventoryStacks::swap_slots(swap_inventory, 0, 2));
    assert(!InventoryStacks::swap_slots(swap_inventory, 2, InventoryStacks::slot_count));
    assert(swap_inventory == empty_swap_before);

    auto corrupt_for_swap = swap_inventory;
    corrupt_for_swap[0] = InventoryStack{1, 1};
    const auto corrupt_swap_before = corrupt_for_swap;
    assert(!InventoryStacks::swap_slots(corrupt_for_swap, 2, 11));
    assert(corrupt_for_swap == corrupt_swap_before);

    // Exhaustively verify every distinct usable-slot pair is an involution.
    // This catches regressions where swapping a stack with an empty slot loses
    // identity, or where a pair operation changes aggregate item totals.
    for (std::size_t first = 1; first < InventoryStacks::slot_count; ++first) {
        for (std::size_t second = first + 1; second < InventoryStacks::slot_count; ++second) {
            InventoryStacks::Slots pair_state{};
            pair_state[first] = InventoryStack{static_cast<std::uint16_t>(
                (first % InventoryStacks::max_item_id) + 1), 17};
            pair_state[second] = (second % 2 == 0)
                ? InventoryStack{static_cast<std::uint16_t>(
                    (second % InventoryStacks::max_item_id) + 1), 23}
                : InventoryStack{};
            const auto original = pair_state;
            assert(InventoryStacks::swap_slots(pair_state, first, second));
            assert(InventoryStacks::valid(pair_state));
            assert(InventoryStacks::swap_slots(pair_state, first, second));
            assert(pair_state == original);
        }
    }

    // Exhaustively verify drop placement for every usable slot pair across
    // empty, matching-item, and different-item destinations. Each operation
    // must preserve aggregate quantities and leave a valid inventory.
    for (std::size_t from = 1; from < InventoryStacks::slot_count; ++from) {
        for (std::size_t to = from + 1; to < InventoryStacks::slot_count; ++to) {
            const auto first_id = static_cast<std::uint16_t>(
                (from % InventoryStacks::max_item_id) + 1);
            const auto second_id = static_cast<std::uint16_t>(
                first_id == InventoryStacks::max_item_id ? 1 : first_id + 1);

            auto empty_target = InventoryStacks::Slots{};
            empty_target[from] = InventoryStack{first_id, 17};
            assert(InventoryStacks::place_slot(empty_target, from, to));
            assert(empty_target[from] == InventoryStack{});
            expect_stack(empty_target, to, first_id, 17);
            assert(InventoryStacks::valid(empty_target));

            auto matching_target = InventoryStacks::Slots{};
            matching_target[from] = InventoryStack{first_id, 17};
            matching_target[to] = InventoryStack{first_id, 23};
            assert(InventoryStacks::place_slot(matching_target, from, to));
            assert(matching_target[from] == InventoryStack{});
            expect_stack(matching_target, to, first_id, 40);
            assert(InventoryStacks::valid(matching_target));

            auto different_target = InventoryStacks::Slots{};
            different_target[from] = InventoryStack{first_id, 17};
            different_target[to] = InventoryStack{second_id, 23};
            const auto different_before = different_target;
            assert(InventoryStacks::place_slot(different_target, from, to));
            expect_stack(different_target, from, second_id, 23);
            expect_stack(different_target, to, first_id, 17);
            assert(InventoryStacks::valid(different_target));
            assert(InventoryStacks::place_slot(different_target, from, to));
            assert(different_target == different_before);
        }
    }

    std::cout << "Native inventory stack identity tests passed\n";
}
