#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace mineplus {

enum class CraftResult : std::uint8_t {
    Success = 0,
    InvalidRecipe,
    InvalidInventory,
    MissingIngredients,
    OutputStackFull
};

struct CraftIngredient {
    std::uint8_t inventory_index = 0;
    std::uint16_t count = 0;
};

struct CraftRecipe {
    const char* name = "";
    std::uint8_t output_index = 0;
    std::uint16_t output_count = 0;
    std::array<CraftIngredient, 2> ingredients{};
    std::uint8_t ingredient_count = 0;
};

class CraftingCatalog {
public:
    static constexpr std::size_t inventory_size = 31;
    static constexpr std::size_t recipe_count = 9;
    static constexpr int max_stack = 9999;

    static const CraftRecipe* recipe(std::size_t recipe_index);
    static CraftResult validate(std::size_t recipe_index,
                                const int* inventory,
                                std::size_t inventory_count);
    static bool can_craft(std::size_t recipe_index,
                          const int* inventory,
                          std::size_t inventory_count);
    static CraftResult craft(std::size_t recipe_index,
                             int* inventory,
                             std::size_t inventory_count);
};

} // namespace mineplus
