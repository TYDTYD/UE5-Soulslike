# Inventory and looting widgets

## Native inventory hierarchy

On 2026-12-13 the shared grid and both popup Blueprints compiled and were saved.
The original popups are backed up under /Game/UI/Backups/BeforeGrid_20261213.

- WBP_Inventory and WBP_InteractInventory derive from UInventoryWidget and
  UInteractInventoryWidget respectively. Both retain InventoryScale as root.
- WBP_InventoryGrid derives from UInventoryGridWidget. Its BagGrid contains
  48 WBP_InventoryItem children. Player grids show four rows and targets show six.
- The native popup classes handle CloseButton. Gameplay remains untested.

## Responsibilities

- UIManagerComponent owns popup creation/reuse, stacking, input mode and cursor.
- PopupWidgetBase retains focus, Escape handling and close requests and exposes
  native open/close hooks followed by the Blueprint presentation events.
- InventoryWidget binds CloseButton and
  PlayerGrid. InteractInventoryWidget binds CloseButton, PlayerGrid and TargetGrid.
  Each WBP_InventoryGrid must contain a BagGrid canvas with 48 item widgets.
  Each grid caches direct item-widget children in row-major order (eight columns),
  subscribes to its own inventory while open and clears unused cells. Explicit
  coordinates take priority over temporary placement. Hidden overflow stays in the component.
  Call SetLootTargetInventory on the loot popup for each opening, before or after OpenPopup.
  Closing disconnects both grids and forgets the target. Pockets are separate.
- InventoryItemWidget owns DisplayedItem, SetItemData, ClearItemData and
  OnSlotSelected. BindWidget connects ItemButton, ItemNameText, QuantityText and
  ItemIcon.
- Labels show DefinitionId and Quantity. Icons remain hidden until an
  item-definition resolver is added. Occupied buttons are enabled; empty cells
  have empty labels and disabled buttons.
- Selection emits OnSlotSelected. Use, equipment and transfer validation belong
  to the inventory layer, not the shared slot widget.

## Remaining integration

Pocket assignment, dynamic capacity, actual display-name/icon lookup, item
transfers, search timers, drag/drop and safe/corpse interaction are not implemented.

Loot layout binding points: PlayerPocketGrid (six cells), PlayerGrid
(32 cells), TargetGrid (48 cells), TargetNameText, SearchStateText,
PlayerWeightText, PlayerCapacityText and TargetCapacityText. These counts describe
layout, not gameplay capacity. Buttons remain disabled until handlers are added.
Empty cells must not be treated as inventory entries.

UIManagerComponent has no InteractInventory EPopupType entry. Append a new enum
value when implementing the opening path, preserving serialized values, and
map it in PopupClasses. Do not bypass the manager with AddToViewport.

## Layout tooling

Legacy rebuild scripts run through ProgrammaticToolset.execute_tool_script,
not standalone Python. Their inherited Content-slot assumptions predate the
native migration. Adapt them before running on migrated assets, and do not
reintroduce the deleted Blueprint handlers.

