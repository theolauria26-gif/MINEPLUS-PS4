#pragma once
#include "chunk_cache.hpp"
#include "dungeon_loot.hpp"
#include "inventory_stacks.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mineplus {

// Gameplay-facing interface for the streamed world. Coordinates are signed
// world-tile coordinates; callers never calculate chunk or local coordinates.
class WorldRuntime {
public:
    explicit WorldRuntime(std::uint64_t seed = 4839201ULL);

    void update_center(std::int32_t world_x, std::int32_t world_y,
                       std::int32_t radius_chunks = 4);
    bool get_tile(std::int32_t world_x, std::int32_t world_y,
                  std::uint8_t& tile);
    bool get_sample(std::int32_t world_x, std::int32_t world_y,
                    SurfaceSample& sample);
    bool get_voxel(std::int32_t world_x, std::int32_t world_y,
                   std::int32_t z, VoxelSample& voxel);
    bool get_structure(std::int32_t world_x, std::int32_t world_y,
                       StructureAnchor& anchor);
    bool set_tile(std::int32_t world_x, std::int32_t world_y,
                  std::uint8_t tile);
    bool set_voxel(std::int32_t world_x, std::int32_t world_y, std::int32_t z,
                   VoxelMaterial material);
    std::size_t export_voxel_edits(ChunkCache::VoxelEdit* output,
                                   std::size_t capacity) const;
    bool import_voxel_edits(const ChunkCache::VoxelEdit* edits, std::size_t count);

    std::size_t export_edits(ChunkCache::Edit* output,
                             std::size_t capacity) const;
    bool import_edits(const ChunkCache::Edit* edits, std::size_t count);

    std::size_t loaded_chunks() const;
    std::size_t saved_edits() const;
    std::uint64_t seed() const;

    // Persistent dungeon chest state keyed by stable dungeon room ID.
    bool set_dungeon_chest(const DungeonChestState& chest);
    bool get_dungeon_chest(std::uint32_t room_id, DungeonChestState& chest) const;
    const std::vector<DungeonChestState>& dungeon_chests() const;
    const InventoryStacks::Slots& inventory() const;
    bool set_inventory(const InventoryStacks::Slots& slots);
    // Compatibility bridge for the 31-count legacy gameplay inventory.
    // Import/export are validated and leave the destination unchanged on failure.
    bool import_legacy_inventory(const InventoryStacks::LegacyCounts& counts);
    bool export_legacy_inventory(InventoryStacks::LegacyCounts& counts) const;

    // Gameplay mutations use copy-validate-commit so failed actions cannot
    // leave the persistent inventory partially changed.
    bool store_inventory(std::uint16_t item_id, std::uint32_t amount);
    bool consume_inventory(std::uint16_t item_id, std::uint32_t amount);
    bool transfer_inventory(std::size_t from, std::size_t to, std::uint32_t amount);
    bool swap_inventory_slots(std::size_t first, std::size_t second);
    bool place_inventory_slot(std::size_t from, std::size_t to);
    bool split_inventory_stack(std::size_t from, std::size_t empty_to, std::uint32_t amount);
    bool discard_inventory(std::size_t index, std::uint32_t amount);
    bool compact_inventory();
    bool craft_inventory(const InventoryRecipeEntry* costs, std::size_t cost_count,
                         const InventoryRecipeEntry* outputs, std::size_t output_count);

    // Portable, checksummed snapshot of the seed and player-made terrain edits.
    bool encode_save(std::vector<std::uint8_t>& bytes) const;
    bool decode_save(const std::uint8_t* bytes, std::size_t size);

private:
    ChunkCache chunks_;
    std::vector<DungeonChestState> dungeon_chests_;
    InventoryStacks::Slots inventory_{};
};

} // namespace mineplus
