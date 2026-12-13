# Inventory and looting widgets

## Native inventory hierarchy

On 2026-12-13 the shared grid and both popup Blueprints compiled and were saved.
The original popups are backed up under /Game/UI/Backups/BeforeGrid_20261213.

- WBP_Inventory and WBP_InteractInventory derive from UInventoryWidget and
  UInteractInventoryWidget respectively. Both retain InventoryScale as root.
- WBP_InventoryGrid derives from UInventoryGridWidget. Its Overlay contains
  SlotLayer (backgrounds and input), ItemLayer (items) and PreviewLayer (PlacementPreview).
- The native popup classes handle CloseButton. Gameplay remains untested.

## Responsibilities

- UIManagerComponent owns popup creation/reuse, stacking, input mode and cursor.
- PopupWidgetBase retains focus, Escape handling and close requests and exposes
  native open/close hooks followed by the Blueprint presentation events.
- InventoryWidget binds CloseButton and
  PlayerGrid. InteractInventoryWidget binds CloseButton, PlayerGrid and TargetGrid.
  Each grid uses InventorySize for rows and columns and reuses one widget per visible item.
  It accounts for rotation and gaps across occupied cells,
  subscribes to its own inventory while open and clears unused cells.
  BeginPlay reserves explicit positions before filling gaps. Invalid entries and
  overflow stay in UnplacedInitialItems. The grid renders only committed positions.
  Call SetLootTargetInventory on the loot popup for each opening, before or after OpenPopup.
  Closing disconnects both grids and forgets the target. Pockets are separate.
- InventoryItemWidget owns DisplayedItem, SetItemData, ClearItemData and
  OnSlotSelected. BindWidget connects ItemButton, ItemNameText, QuantityText and
  ItemIcon.
- Labels show DefinitionId and Quantity. Icons remain hidden until an
  item-definition resolver is added. Occupied buttons are enabled; empty cells
  have empty labels and disabled buttons.
- Left drag previews placement. Dropping within the same inventory calls TryMoveItem. Slate handles Escape during a drag. Changing the source item or disconnecting its grid cancels the active drag. Right mouse down emits OnSlotSelected. Use, equipment and transfer validation belong
  to the inventory layer, not the shared slot widget.

## Remaining integration

Pocket assignment, dynamic capacity, actual display-name/icon lookup, item
transfers between inventories, search timers and corpse interaction are not implemented.

Loot layout binding points include PlayerPocketGrid (six cells), PlayerGrid,
TargetGrid, TargetNameText, SearchStateText, PlayerWeightText, PlayerCapacityText
and TargetCapacityText. PlayerGrid and TargetGrid each take their dimensions
from the connected inventory. The parent panels still have fixed dimensions.
Empty cells must not be treated as inventory entries.

Map EPopupType::InteractInventory to WBP_InteractInventory in PopupClasses.
ALootContainerActor calls OpenInteractInventory with its own inventory.
The manager assigns the target before opening the cached popup.

## Layout tooling

Legacy rebuild scripts run through ProgrammaticToolset.execute_tool_script,
not standalone Python. Their inherited Content-slot assumptions predate the
native migration. Adapt them before running on migrated assets, and do not
reintroduce the deleted Blueprint handlers.

