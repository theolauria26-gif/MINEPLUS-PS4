#include "world_runtime.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

static_assert(sizeof(mineplus::ChunkCache) <= 512u * 1024u,
              "PS4 streamed chunk cache exceeded its static memory budget");

int main() {
    // Signed world coordinates must map to mathematically correct chunks,
    // including the int32 limits used by the streamed-world API.
    using mineplus::ChunkGenerator;
    assert(ChunkGenerator::floor_div(std::numeric_limits<std::int32_t>::min(), 16) ==
           -134217728);
    assert(ChunkGenerator::floor_div(std::numeric_limits<std::int32_t>::max(), 16) ==
           134217727);
    assert(ChunkGenerator::floor_div(-1, 16) == -1);
    assert(ChunkGenerator::floor_div(-16, 16) == -1);
    assert(ChunkGenerator::floor_div(-17, 16) == -2);
    mineplus::WorldRuntime world(4839201ULL);
    assert(world.seed() == 4839201ULL);
    world.update_center(0, 0, 1);
    assert(world.loaded_chunks() == 9);

    mineplus::PcgWorld anchorGenerator(4839201ULL);
    mineplus::StructureAnchor expectedAnchor{};
    bool foundAnchor = false;
    for (int cy = -20; cy <= 20 && !foundAnchor; ++cy) {
        for (int cx = -20; cx <= 20 && !foundAnchor; ++cx) {
            foundAnchor = anchorGenerator.structure_anchor_for_cell(cx, cy, expectedAnchor);
        }
    }
    assert(foundAnchor);
    mineplus::StructureAnchor cachedAnchor{};
    assert(world.get_structure(expectedAnchor.x, expectedAnchor.y, cachedAnchor));
    assert(cachedAnchor.x == expectedAnchor.x && cachedAnchor.y == expectedAnchor.y);
    assert(cachedAnchor.kind == expectedAnchor.kind);

    mineplus::SurfaceSample originalSample{};
    assert(world.get_sample(-1, -1, originalSample));
    std::uint8_t before = 0;
    assert(world.get_tile(-1, -1, before));
    assert(before == originalSample.surface);
    assert(world.set_tile(-1, -1, 255));
    std::uint8_t edited = 0;
    assert(world.get_tile(-1, -1, edited) && edited == 255);
    assert(world.saved_edits() == 1);
    mineplus::VoxelSample voxel{};
    assert(world.get_voxel(-1, -1, originalSample.height, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Stone);
    const int editedDepth = originalSample.height - 2;
    assert(world.set_voxel(-1, -1, editedDepth, mineplus::VoxelMaterial::Crystal));
    assert(world.saved_edits() == 2); // Surface + 3D voxel journals are both counted.
    assert(world.set_voxel(-1, -1, editedDepth, mineplus::VoxelMaterial::Obsidian));
    assert(world.saved_edits() == 2); // Replacing one coordinate does not add a duplicate.
    assert(world.set_voxel(-1, -1, editedDepth, mineplus::VoxelMaterial::Crystal));
    assert(world.get_voxel(-1, -1, editedDepth, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Crystal && voxel.solid);

    // Invalid or duplicate imports must not erase the already valid voxel journal.
    const mineplus::ChunkCache::VoxelEdit invalidVoxel[] = {
        {-1, -1, mineplus::PcgWorld::WORLD_HEIGHT, mineplus::VoxelMaterial::Stone}
    };
    assert(!world.import_voxel_edits(invalidVoxel, 1));
    const mineplus::ChunkCache::VoxelEdit duplicateVoxel[] = {
        {-1, -1, editedDepth, mineplus::VoxelMaterial::Stone},
        {-1, -1, editedDepth, mineplus::VoxelMaterial::Air}
    };
    assert(!world.import_voxel_edits(duplicateVoxel, 2));
    assert(world.saved_edits() == 2);
    assert(world.get_voxel(-1, -1, editedDepth, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Crystal);

    // Moving far enough evicts the original chunk; edits and base metadata persist.
    world.update_center(4096, -4096, 4);
    assert(world.loaded_chunks() == 81);
    assert(world.get_tile(-1, -1, edited) && edited == 255);
    mineplus::SurfaceSample reloadedSample{};
    assert(world.get_sample(-1, -1, reloadedSample));
    assert(reloadedSample.surface == 255);
    assert(reloadedSample.biome == originalSample.biome);
    assert(reloadedSample.height == originalSample.height);
    assert(world.get_voxel(-1, -1, reloadedSample.height, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Stone);
    assert(world.get_voxel(-1, -1, editedDepth, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Crystal);

    mineplus::ChunkCache::Edit saved[4]{};
    assert(world.export_edits(saved, 4) == 1);
    mineplus::WorldRuntime restored(4839201ULL);
    assert(restored.import_edits(saved, 1));
    assert(restored.get_tile(-1, -1, edited) && edited == 255);

    mineplus::DungeonChestState chest{123,false,{{mineplus::DungeonLootItem::CrystalShard,5},{mineplus::DungeonLootItem::RuneFragment,2}}};
    assert(world.set_dungeon_chest(chest));
    mineplus::DungeonChestState fetchedChest{};
    assert(world.get_dungeon_chest(123,fetchedChest));
    assert(!fetchedChest.opened && fetchedChest.contents.size()==2);
    auto openedChest=fetchedChest; openedChest.opened=true;
    assert(world.set_dungeon_chest(openedChest));
    assert(!world.set_dungeon_chest(mineplus::DungeonChestState{124,false,{{mineplus::DungeonLootItem::BossSigil,0}}}));

    mineplus::InventoryStacks::Slots persistedInventory{};
    persistedInventory[4]=mineplus::InventoryStack{12,73};
    persistedInventory[17]=mineplus::InventoryStack{28,901};
    assert(world.set_inventory(persistedInventory));
    auto invalidInventory=persistedInventory;
    invalidInventory[3]=mineplus::InventoryStack{0,1};
    assert(!world.set_inventory(invalidInventory));
    assert(world.inventory()==persistedInventory);

    // The native runtime exposes an explicit bridge for the 31-count legacy
    // gameplay inventory. Import/export preserve item totals and are atomic.
    mineplus::InventoryStacks::LegacyCounts legacyCounts{};
    legacyCounts[0] = 24;
    legacyCounts[14] = 32;
    legacyCounts[30] = 9;
    mineplus::WorldRuntime migrated(4839201ULL);
    assert(migrated.import_legacy_inventory(legacyCounts));
    mineplus::InventoryStacks::LegacyCounts exportedCounts{};
    assert(migrated.export_legacy_inventory(exportedCounts));
    assert(exportedCounts == legacyCounts);
    auto invalidLegacyCounts = legacyCounts;
    invalidLegacyCounts[7] = mineplus::InventoryStacks::stack_limit + 1;
    const auto inventoryBeforeInvalidMigration = migrated.inventory();
    assert(!migrated.import_legacy_inventory(invalidLegacyCounts));
    assert(migrated.inventory() == inventoryBeforeInvalidMigration);
    migrated.store_inventory(1, 5);
    const auto legacyBeforeInvalidExport = exportedCounts;
    auto invalidSlots = migrated.inventory();
    invalidSlots[0] = mineplus::InventoryStack{1, 1};
    assert(!mineplus::InventoryStacks::to_legacy_counts(invalidSlots, exportedCounts));
    assert(exportedCounts == legacyBeforeInvalidExport);

    // Runtime-facing inventory actions commit only after the complete operation validates.
    assert(world.transfer_inventory(4,5,20));
    assert((world.inventory()[4]==mineplus::InventoryStack{12,53}));
    assert((world.inventory()[5]==mineplus::InventoryStack{12,20}));
    const auto beforeRejectedCraft=world.inventory();
    const mineplus::InventoryRecipeEntry impossibleCost[]={{12,100}};
    const mineplus::InventoryRecipeEntry plankOutput[]={{3,1}};
    assert(!world.craft_inventory(impossibleCost,1,plankOutput,1));
    assert(world.inventory()==beforeRejectedCraft);
    const mineplus::InventoryRecipeEntry validCost[]={{12,10}};
    assert(world.craft_inventory(validCost,1,plankOutput,1));
    assert((world.inventory()[4]==mineplus::InventoryStack{12,43}));
    assert(world.inventory()[5]==mineplus::InventoryStack{12,20});
    std::uint32_t craftedCount=0;
    assert(mineplus::InventoryStacks::count_for_item(world.inventory(),3,craftedCount) && craftedCount==1);

    // WorldRuntime exposes the full stack lifecycle with copy-validate-commit semantics.
    assert(world.store_inventory(7,5));
    assert((world.inventory()[2]==mineplus::InventoryStack{7,5}));
    assert(world.split_inventory_stack(2,3,2));
    assert((world.inventory()[2]==mineplus::InventoryStack{7,3}));
    assert((world.inventory()[3]==mineplus::InventoryStack{7,2}));
    assert(world.place_inventory_slot(3,2));
    assert((world.inventory()[2]==mineplus::InventoryStack{7,5}));
    assert(world.swap_inventory_slots(2,3));
    assert((world.inventory()[3]==mineplus::InventoryStack{7,5}));
    assert(world.swap_inventory_slots(2,3));
    assert(world.discard_inventory(2,1));
    assert((world.inventory()[2]==mineplus::InventoryStack{7,4}));
    assert(world.consume_inventory(7,1));
    assert((world.inventory()[2]==mineplus::InventoryStack{7,3}));
    assert(world.compact_inventory());
    assert((world.inventory()[4]==mineplus::InventoryStack{12,63}));
    assert(world.inventory()[5]==mineplus::InventoryStack{});
    const auto beforeInvalidInventoryActions=world.inventory();
    assert(!world.store_inventory(7,9997));
    assert(!world.consume_inventory(7,4));
    assert(!world.split_inventory_stack(2,3,0));
    assert(!world.discard_inventory(2,4));
    assert(!world.swap_inventory_slots(0,2));
    assert(!world.place_inventory_slot(2,2));
    assert(world.inventory()==beforeInvalidInventoryActions);
    std::uint32_t gatheredCount=0;
    assert(mineplus::InventoryStacks::count_for_item(world.inventory(),7,gatheredCount) &&
           gatheredCount==3);
    std::uint32_t materialCount=0;
    assert(mineplus::InventoryStacks::count_for_item(world.inventory(),12,materialCount) &&
           materialCount==63);
    persistedInventory=world.inventory();

    std::vector<std::uint8_t> snapshot;
    assert(world.encode_save(snapshot));
    mineplus::WorldRuntime diskLoaded(1);
    assert(diskLoaded.decode_save(snapshot.data(), snapshot.size()));
    assert(diskLoaded.seed() == world.seed());
    assert(diskLoaded.inventory()==persistedInventory);
    assert(diskLoaded.loaded_chunks() == 0);
    assert(diskLoaded.get_tile(-1, -1, edited) && edited == 255);
    assert(diskLoaded.get_voxel(-1, -1, editedDepth, voxel));
    assert(voxel.material == mineplus::VoxelMaterial::Crystal);
    mineplus::DungeonChestState restoredChest{};
    assert(diskLoaded.get_dungeon_chest(123,restoredChest));
    assert(restoredChest.opened && restoredChest.contents.size()==2);
    assert(restoredChest.contents[0].item==mineplus::DungeonLootItem::CrystalShard &&
           restoredChest.contents[0].count==5);
    auto corrupt = snapshot;
    corrupt.back() ^= 0x80;
    const auto previousSeed = diskLoaded.seed();
    assert(!diskLoaded.decode_save(corrupt.data(), corrupt.size()));
    assert(diskLoaded.seed() == previousSeed);
    assert(diskLoaded.get_tile(-1, -1, edited) && edited == 255);

    const mineplus::ChunkCache::Edit duplicate[] = {{7, 8, 1}, {7, 8, 2}};
    assert(!restored.import_edits(duplicate, 2));
    std::cout << "MINEPLUS world runtime tests: OK\n";
}
