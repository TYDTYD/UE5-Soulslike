# Inventory and looting widgets

## Native inventory hierarchy

Migration was applied and saved on 2026-12-02 after the user built the native classes.

- WBP_Inventory derives directly from UInventoryWidget : UPopupWidgetBase.
- WBP_InventoryItem derives from UInventoryItemWidget : UUserWidget.
- WBP_InteractInventory still derives from WBP_PopupBase, which remains necessary
  for other popups. It embeds the same native-backed item widget.
- InventoryScale was promoted from inherited Content to the local root,
  preserving all 102 widgets, including 32 bag cells and six pocket cells.
- Blueprint RefreshInventory/SetItemData, click handlers, OnItemSelected and
  Item Data were removed. EventGraphs are empty. ItemSize, GridPosition and
  bIsRotated remain as layout variables.

Backups: `/Game/UI/Backups/NativeInventory_20261202`.
The temporary migration script was removed after completion. All three affected
widget Blueprints compiled successfully and were saved. No additional C++ build
or gameplay test was run.

## Responsibilities

- UIManagerComponent owns popup creation/reuse, stacking, input mode and cursor.
- PopupWidgetBase retains focus, Escape handling and close requests and exposes
  native open/close hooks followed by the Blueprint presentation events.
- InventoryWidget binds CloseButton to RequestClose, reads the owning pawn's
  InventoryComponent, subscribes while open and refreshes on every open. It
  unsubscribes on close/destruct. BagGrid's direct item-widget children are filled
  in layout order; unused cells are cleared. Excess items stay in the component
  and produce a warning rather than being deleted.
- InventoryItemWidget owns DisplayedItem, SetItemData, ClearItemData and
  OnSlotSelected. BindWidget connects ItemButton, ItemNameText, QuantityText and
  ItemIcon. InventoryWidget binds BagGrid and CloseButton.
- Labels show DefinitionId and Quantity. Icons remain hidden until an
  item-definition resolver is added. Occupied buttons are enabled; empty cells
  have empty labels and disabled buttons.
- Selection emits OnSlotSelected. Use, equipment and transfer validation belong
  to the inventory layer, not the shared slot widget.

## Remaining integration

Pocket assignment, dynamic capacity, actual display-name/icon lookup, item
transfers, search timers, drag/drop and safe/corpse interaction are not implemented.

Loot layout binding points: PlayerPocketGrid (six cells), PlayerItemsGrid
(32 cells), TargetItemsGrid (48 cells), TargetNameText, SearchStateText,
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
