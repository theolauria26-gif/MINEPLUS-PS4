#include "crafting.hpp"
#include <algorithm>

namespace mineplus {
namespace {
// Inventory indices match the native save format: terrain/material IDs 0-21,
// followed by the nine loot counters at 22-30.
constexpr CraftRecipe recipes[] = {
    {"Reinforced Darkstone", 8, 2, {{{3, 3}, {4, 2}}}, 2},
    {"Forest Moss",          5, 2, {{{2, 3}, {4, 1}}}, 2},
    {"Refined Crystal",      6, 1, {{{3, 4}, {7, 1}}}, 2},
    {"Bone Stakes",          7, 2, {{{4, 2}, {3, 1}}}, 2},
    {"Carved Stone",         3, 2, {{{2, 3}, {7, 1}}}, 2},
    {"Iron Bars",           18, 2, {{{14, 3}, {16, 1}}}, 2},
    {"Obsidian Core",       19, 1, {{{15, 3}, {14, 1}}}, 2},
    {"Ember Catalyst",      20, 1, {{{16, 3}, {6, 1}}}, 2},
    {"Ancient Rune",        21, 1, {{{17, 2}, {6, 2}}}, 2}
};

bool build_requirements(const CraftRecipe& recipe,
                        std::array<unsigned, CraftingCatalog::inventory_size>& required) {
    if (recipe.output_index >= required.size() || recipe.output_count == 0 ||
        recipe.ingredient_count == 0 || recipe.ingredient_count > recipe.ingredients.size()) {
        return false;
    }
    for (std::size_t i = 0; i < recipe.ingredient_count; ++i) {
        const auto ingredient = recipe.ingredients[i];
        if (ingredient.inventory_index >= required.size() || ingredient.count == 0) {
            return false;
        }
        required[ingredient.inventory_index] += ingredient.count;
    }
    return true;
}

CraftResult check_recipe(const CraftRecipe* recipe,
                         const int* inventory,
                         std::size_t inventory_count) {
    if (!recipe) return CraftResult::InvalidRecipe;
    if (!inventory || inventory_count < CraftingCatalog::inventory_size) {
        return CraftResult::InvalidInventory;
    }
    for (std::size_t i = 0; i < CraftingCatalog::inventory_size; ++i) {
        if (inventory[i] < 0 || inventory[i] > CraftingCatalog::max_stack) {
            return CraftResult::InvalidInventory;
        }
    }
    std::array<unsigned, CraftingCatalog::inventory_size> required{};
    if (!build_requirements(*recipe, required)) return CraftResult::InvalidRecipe;
    for (std::size_t i = 0; i < required.size(); ++i) {
        if (required[i] > static_cast<unsigned>(inventory[i])) {
            return CraftResult::MissingIngredients;
        }
    }
    const auto output = static_cast<std::size_t>(recipe->output_index);
    const unsigned remaining = static_cast<unsigned>(inventory[output]) - required[output];
    if (remaining + recipe->output_count > CraftingCatalog::max_stack) {
        return CraftResult::OutputStackFull;
    }
    return CraftResult::Success;
}
} // namespace

const CraftRecipe* CraftingCatalog::recipe(std::size_t recipe_index) {
    return recipe_index < recipe_count ? &recipes[recipe_index] : nullptr;
}

CraftResult CraftingCatalog::validate(std::size_t recipe_index,
                                      const int* inventory,
                                      std::size_t inventory_count) {
    return check_recipe(recipe(recipe_index), inventory, inventory_count);
}

bool CraftingCatalog::can_craft(std::size_t recipe_index,
                                const int* inventory,
                                std::size_t inventory_count) {
    return validate(recipe_index, inventory, inventory_count) == CraftResult::Success;
}

CraftResult CraftingCatalog::craft(std::size_t recipe_index,
                                   int* inventory,
                                   std::size_t inventory_count) {
    const auto* selected = recipe(recipe_index);
    const auto result = check_recipe(selected, inventory, inventory_count);
    if (result != CraftResult::Success) return result;

    std::array<unsigned, inventory_size> required{};
    if (!build_requirements(*selected, required)) return CraftResult::InvalidRecipe;
    std::array<int, inventory_size> next{};
    std::copy_n(inventory, inventory_size, next.begin());
    for (std::size_t i = 0; i < next.size(); ++i) {
        next[i] -= static_cast<int>(required[i]);
    }
    next[selected->output_index] += selected->output_count;
    std::copy(next.begin(), next.end(), inventory);
    return CraftResult::Success;
}

} // namespace mineplus
