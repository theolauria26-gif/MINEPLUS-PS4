extends RefCounted
class_name MineplusInventory
## Stable inventory metadata shared by the HUD and tests.

const CATEGORY_ALL := "all"
const CATEGORY_BLOCKS := "blocks"
const CATEGORY_MATERIALS := "materials"

const ITEM_NAMES := ["Grama", "Terra", "Pedra", "Areia", "Musgo", "Tijolo", "Madeira", "Tábuas"]
const PLACEABLE_BLOCK_TYPES := [0, 1, 2, 3, 4, 5, -1, 6]
const HOTBAR_ITEM_INDICES := [0, 1, 2, 3, 4, 5, 7]
const HOTBAR_SHORT_NAMES := ["GRA", "TER", "PED", "ARE", "MUS", "TIJ", "TAB"]

static func item_name(item_index: int) -> String:
	if item_index < 0 or item_index >= ITEM_NAMES.size():
		return ""
	return ITEM_NAMES[item_index]

static func is_placeable(item_index: int) -> bool:
	return item_index >= 0 and item_index < PLACEABLE_BLOCK_TYPES.size() and PLACEABLE_BLOCK_TYPES[item_index] >= 0

static func block_type_for_item(item_index: int) -> int:
	if item_index < 0 or item_index >= PLACEABLE_BLOCK_TYPES.size():
		return -1
	return PLACEABLE_BLOCK_TYPES[item_index]

static func category_title(category: String) -> String:
	match category:
		CATEGORY_BLOCKS:
			return "BLOCOS"
		CATEGORY_MATERIALS:
			return "RECURSOS"
		_:
			return "TODOS"

static func visible_item_indices(category: String) -> Array[int]:
	var result: Array[int] = []
	for item_index in range(ITEM_NAMES.size()):
		match category:
			CATEGORY_BLOCKS:
				if is_placeable(item_index):
					result.append(item_index)
			CATEGORY_MATERIALS:
				if not is_placeable(item_index):
					result.append(item_index)
			_:
				result.append(item_index)
	return result

static func hotbar_slot_label(block_type: int, item_count: int, compact: bool = false) -> String:
	if block_type < 0 or block_type >= HOTBAR_ITEM_INDICES.size():
		return ""
	var item_index: int = HOTBAR_ITEM_INDICES[block_type]
	var label: String = HOTBAR_SHORT_NAMES[block_type] if compact else ITEM_NAMES[item_index].to_upper()
	return "%d %s\n%d" % [block_type + 1, label, maxi(0, item_count)]

static func hotbar_tooltip(block_type: int, item_count: int) -> String:
	if block_type < 0 or block_type >= HOTBAR_ITEM_INDICES.size():
		return ""
	var item_index: int = HOTBAR_ITEM_INDICES[block_type]
	return "Tecla %d • %s • %d/999" % [block_type + 1, ITEM_NAMES[item_index], clampi(item_count, 0, 999)]

static func cycle_hotbar_index(current_index: int, direction: int, slot_count: int = 7) -> int:
	if slot_count <= 0:
		return -1
	var normalized := posmod(current_index, slot_count)
	if direction > 0:
		return posmod(normalized + 1, slot_count)
	if direction < 0:
		return posmod(normalized - 1, slot_count)
	return normalized
