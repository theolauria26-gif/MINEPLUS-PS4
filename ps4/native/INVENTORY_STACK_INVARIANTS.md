# Native inventory stack invariants

The native `InventoryStacks` adapter keeps the legacy save representation safe while allowing an item to occupy multiple slots after splitting.

## Invariants

- Slot 0 is always empty.
- An occupied slot has an item ID in the supported legacy range 1..31 and a count in 1..9999.
- An empty slot has both ID and count equal to zero.
- The aggregate count for each item ID across all slots must not exceed 9999.

The aggregate rule matters because the legacy save stores one bounded counter per item. Individually valid stacks can still be impossible to encode if their combined count exceeds that counter's limit.

`InventoryStacks::valid` now checks the aggregate before transfer, split, discard, and legacy conversion. Invalid input is rejected before mutation. The tests cover a duplicate-ID overflow (6000 + 5000), verify that it is invalid, and verify that a transfer attempt leaves it unchanged.

## Compatibility

No save format was changed. The new check rejects only in-memory states that cannot be represented by the current 31-counter legacy save. A future save migration can relax this constraint only after the persisted format supports multiple stacks per item ID.
