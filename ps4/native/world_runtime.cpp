#include "world_runtime.hpp"
#include "save_codec.hpp"
#include <array>
#include <algorithm>

namespace mineplus {

WorldRuntime::WorldRuntime(std::uint64_t seed) : chunks_(seed) {}

void WorldRuntime::update_center(std::int32_t world_x, std::int32_t world_y,
                                 std::int32_t radius_chunks) {
    chunks_.update_center(world_x, world_y, radius_chunks);
}

bool WorldRuntime::get_tile(std::int32_t world_x, std::int32_t world_y,
                            std::uint8_t& tile) {
    SurfaceSample sample{};
    if (!chunks_.get(world_x, world_y, sample)) return false;
    tile = sample.surface;
    return true;
}

bool WorldRuntime::get_sample(std::int32_t world_x, std::int32_t world_y,
                               SurfaceSample& sample) {
    return chunks_.get(world_x, world_y, sample);
}

bool WorldRuntime::get_voxel(std::int32_t world_x, std::int32_t world_y,
                              std::int32_t z, VoxelSample& voxel) {
    return chunks_.get_voxel(world_x, world_y, z, voxel);
}

bool WorldRuntime::get_structure(std::int32_t world_x, std::int32_t world_y,
                                 StructureAnchor& anchor) {
    return chunks_.get_structure(world_x, world_y, anchor);
}

bool WorldRuntime::set_tile(std::int32_t world_x, std::int32_t world_y,
                            std::uint8_t tile) {
    return chunks_.set_surface(world_x, world_y, tile);
}

bool WorldRuntime::set_voxel(std::int32_t world_x, std::int32_t world_y,
                             std::int32_t z, VoxelMaterial material) {
    return chunks_.set_voxel(world_x, world_y, z, material);
}

std::size_t WorldRuntime::export_voxel_edits(ChunkCache::VoxelEdit* output,
                                             std::size_t capacity) const {
    return chunks_.export_voxel_edits(output, capacity);
}

bool WorldRuntime::import_voxel_edits(const ChunkCache::VoxelEdit* edits,
                                      std::size_t count) {
    return chunks_.import_voxel_edits(edits, count);
}

std::size_t WorldRuntime::export_edits(ChunkCache::Edit* output,
                                       std::size_t capacity) const {
    return chunks_.export_edits(output, capacity);
}

bool WorldRuntime::import_edits(const ChunkCache::Edit* edits, std::size_t count) {
    return chunks_.import_edits(edits, count);
}

std::size_t WorldRuntime::loaded_chunks() const { return chunks_.loaded_count(); }
std::size_t WorldRuntime::saved_edits() const {
    return chunks_.delta_count() + chunks_.voxel_delta_count();
}
std::uint64_t WorldRuntime::seed() const { return chunks_.seed(); }

bool WorldRuntime::set_dungeon_chest(const DungeonChestState& chest) {
    if(chest.contents.size()>SaveCodec::MAX_CHEST_DROPS) return false;
    for(std::size_t i=0;i<chest.contents.size();++i) {
        const auto item=static_cast<std::uint16_t>(chest.contents[i].item);
        if(item<1 || item>9 || chest.contents[i].count==0 || chest.contents[i].count>999) return false;
        for(std::size_t j=i+1;j<chest.contents.size();++j)
            if(chest.contents[i].item==chest.contents[j].item) return false;
    }
    auto found=std::find_if(dungeon_chests_.begin(),dungeon_chests_.end(),[&](const DungeonChestState& entry){
        return entry.room_id==chest.room_id;
    });
    if(found!=dungeon_chests_.end()) { *found=chest; return true; }
    if(dungeon_chests_.size()>=SaveCodec::MAX_DUNGEON_CHESTS) return false;
    dungeon_chests_.push_back(chest);
    return true;
}

bool WorldRuntime::get_dungeon_chest(std::uint32_t room_id, DungeonChestState& chest) const {
    const auto found=std::find_if(dungeon_chests_.begin(),dungeon_chests_.end(),[&](const DungeonChestState& entry){
        return entry.room_id==room_id;
    });
    if(found==dungeon_chests_.end()) return false;
    chest=*found;
    return true;
}

const std::vector<DungeonChestState>& WorldRuntime::dungeon_chests() const { return dungeon_chests_; }

const InventoryStacks::Slots& WorldRuntime::inventory() const { return inventory_; }

bool WorldRuntime::set_inventory(const InventoryStacks::Slots& slots) {
    if(!InventoryStacks::valid(slots)) return false;
    inventory_ = slots;
    return true;
}

bool WorldRuntime::import_legacy_inventory(const InventoryStacks::LegacyCounts& counts) {
    InventoryStacks::Slots candidate{};
    if (!InventoryStacks::from_legacy_counts(counts, candidate)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::export_legacy_inventory(InventoryStacks::LegacyCounts& counts) const {
    return InventoryStacks::to_legacy_counts(inventory_, counts);
}

bool WorldRuntime::store_inventory(std::uint16_t item_id, std::uint32_t amount) {
    auto candidate = inventory_;
    if (!InventoryStacks::store(candidate, item_id, amount)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::consume_inventory(std::uint16_t item_id, std::uint32_t amount) {
    auto candidate = inventory_;
    if (!InventoryStacks::consume(candidate, item_id, amount)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::transfer_inventory(std::size_t from, std::size_t to, std::uint32_t amount) {
    auto candidate = inventory_;
    if (!InventoryStacks::transfer(candidate, from, to, amount)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::swap_inventory_slots(std::size_t first, std::size_t second) {
    auto candidate = inventory_;
    if (!InventoryStacks::swap_slots(candidate, first, second)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::place_inventory_slot(std::size_t from, std::size_t to) {
    auto candidate = inventory_;
    if (!InventoryStacks::place_slot(candidate, from, to)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::split_inventory_stack(std::size_t from, std::size_t empty_to,
                                         std::uint32_t amount) {
    auto candidate = inventory_;
    if (!InventoryStacks::split(candidate, from, empty_to, amount)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::discard_inventory(std::size_t index, std::uint32_t amount) {
    auto candidate = inventory_;
    if (!InventoryStacks::discard(candidate, index, amount)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::compact_inventory() {
    auto candidate = inventory_;
    if (!InventoryStacks::compact(candidate)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::craft_inventory(const InventoryRecipeEntry* costs, std::size_t cost_count,
                                   const InventoryRecipeEntry* outputs, std::size_t output_count) {
    auto candidate = inventory_;
    if (!InventoryStacks::craft(candidate, costs, cost_count, outputs, output_count)) return false;
    inventory_ = candidate;
    return true;
}

bool WorldRuntime::encode_save(std::vector<std::uint8_t>& bytes) const {
    // Save scratch buffers are heap-backed: the 4096-entry voxel journal must
    // never consume the constrained PS4 main-thread stack.
    std::vector<ChunkCache::Edit> edits(ChunkCache::DELTA_CAPACITY);
    const std::size_t count = chunks_.export_edits(edits.data(), edits.size());
    if (count != chunks_.delta_count()) return false;
    WorldArchive archive;
    archive.seed = chunks_.seed();
    edits.resize(count);
    archive.edits.swap(edits);
    std::vector<ChunkCache::VoxelEdit> voxel_edits(ChunkCache::VOXEL_DELTA_CAPACITY);
    const std::size_t voxel_count = chunks_.export_voxel_edits(voxel_edits.data(), voxel_edits.size());
    if (voxel_count != chunks_.voxel_delta_count()) return false;
    voxel_edits.resize(voxel_count);
    archive.voxel_edits.swap(voxel_edits);
    archive.dungeon_chests=dungeon_chests_;
    archive.inventory=inventory_;
    return SaveCodec::encode(archive, bytes);
}

bool WorldRuntime::decode_save(const std::uint8_t* bytes, std::size_t size) {
    WorldArchive archive;
    if (!SaveCodec::decode(bytes, size, archive)) return false;
    if(!chunks_.restore(archive.seed, archive.edits.data(), archive.edits.size(),
                        archive.voxel_edits.data(), archive.voxel_edits.size())) return false;
    dungeon_chests_.swap(archive.dungeon_chests);
    inventory_ = archive.inventory;
    return true;
}

} // namespace mineplus
