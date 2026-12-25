#include "../crafting.hpp"
#include "../inventory_stacks.hpp"
#include <array>
#include <cassert>
#include <iostream>

using namespace mineplus;

int main() {
    static_assert(CraftingCatalog::recipe_count == 9, "recipe list must remain in sync with the native UI");
    assert(CraftingCatalog::recipe(0) != nullptr);
    assert(CraftingCatalog::recipe(8) != nullptr);
    assert(CraftingCatalog::recipe(9) == nullptr);

    for (std::size_t recipe_index = 0; recipe_index < CraftingCatalog::recipe_count; ++recipe_index) {
        const auto* recipe = CraftingCatalog::recipe(recipe_index);
        assert(recipe != nullptr && recipe->name[0] != '\0');
        assert(recipe->output_index < CraftingCatalog::inventory_size);
        assert(recipe->output_count > 0 && recipe->ingredient_count == 2);
        for (std::size_t i = 0; i < recipe->ingredient_count; ++i) {
            assert(recipe->ingredients[i].inventory_index < CraftingCatalog::inventory_size);
            assert(recipe->ingredients[i].count > 0);
        }

        std::array<int, CraftingCatalog::inventory_size> stock{};
        stock.fill(100);
        const int output_before = stock[recipe->output_index];
        std::array<int, CraftingCatalog::inventory_size> expected = stock;
        for (std::size_t i = 0; i < recipe->ingredient_count; ++i) {
            const auto ingredient = recipe->ingredients[i];
            expected[ingredient.inventory_index] -= ingredient.count;
        }
        expected[recipe->output_index] += recipe->output_count;
        assert(CraftingCatalog::can_craft(recipe_index, stock.data(), stock.size()));
        assert(CraftingCatalog::craft(recipe_index, stock.data(), stock.size()) == CraftResult::Success);
        assert(stock == expected);
        assert(stock[recipe->output_index] == output_before + recipe->output_count);
    }

    std::array<int, CraftingCatalog::inventory_size> stock{};
    stock[3] = 3;
    stock[4] = 2;
    stock[8] = 9998;
    const auto before = stock;
    assert(CraftingCatalog::validate(0, stock.data(), stock.size()) == CraftResult::OutputStackFull);
    assert(CraftingCatalog::craft(0, stock.data(), stock.size()) == CraftResult::OutputStackFull);
    assert(stock == before);

    stock[8] = 0;
    stock[4] = 1;
    const auto insufficient_before = stock;
    assert(CraftingCatalog::craft(0, stock.data(), stock.size()) == CraftResult::MissingIngredients);
    assert(stock == insufficient_before);

    assert(CraftingCatalog::validate(99, stock.data(), stock.size()) == CraftResult::InvalidRecipe);
    assert(CraftingCatalog::validate(0, nullptr, stock.size()) == CraftResult::InvalidInventory);
    assert(CraftingCatalog::validate(0, stock.data(), 30) == CraftResult::InvalidInventory);
    stock[30] = -1;
    assert(CraftingCatalog::validate(0, stock.data(), stock.size()) == CraftResult::InvalidInventory);
    stock[30] = 10000;
    assert(CraftingCatalog::validate(0, stock.data(), stock.size()) == CraftResult::InvalidInventory);

    // CraftingCatalog now crosses the same identified-stack transaction
    // boundary used by the standalone inventory module, then commits back to
    // the legacy 31-counter representation only after the full recipe succeeds.
    std::array<int, CraftingCatalog::inventory_size> bridged{};
    bridged[3] = 3;
    bridged[4] = 2;
    assert(CraftingCatalog::craft(0, bridged.data(), bridged.size()) == CraftResult::Success);
    assert(bridged[3] == 0);
    assert(bridged[4] == 0);
    assert(bridged[8] == 2);

    auto bridge_invalid = bridged;
    bridge_invalid[30] = -1;
    const auto bridge_invalid_before = bridge_invalid;
    assert(CraftingCatalog::craft(0, bridge_invalid.data(), bridge_invalid.size()) ==
           CraftResult::InvalidInventory);
    assert(bridge_invalid == bridge_invalid_before);

    std::cout << "Native crafting catalog tests passed\n";
}
