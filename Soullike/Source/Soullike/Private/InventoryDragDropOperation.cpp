#include "InventoryDragDropOperation.h"
#include "InventoryComponent.h"
#include "InventoryGridLayout.h"
#include "InventoryGridWidget.h"

namespace
{
    const FItemInstanceData* FindDragSourceItem(const UInventoryComponent& Inventory, const FGuid& Id)
    {
        return Inventory.Items.FindByPredicate([&Id](const FItemInstanceData& Item)
        {
            return Item.InstanceId == Id;
        });
    }
}

bool UInventoryDragDropOperation::InitializeDrag(UInventoryGridWidget* InSourceGrid,
    const FGuid& InInstanceId, FIntPoint InGrabOffset)
{
    if (InstanceId.IsValid() || !IsValid(InSourceGrid) || !InInstanceId.IsValid())
        return false;

    UInventoryComponent* Inventory = InSourceGrid->ObservedInventory.Get();
    if (!IsValid(Inventory))
        return false;

    const FItemInstanceData* Item = FindDragSourceItem(*Inventory, InInstanceId);
    if (!Item || Item->DefinitionId.IsNone() || Item->Quantity <= 0)
        return false;

    const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(Inventory, *Item);
    if (Item->Area != InSourceGrid->Area
        || (Item->Area == EInventoryArea::Grid && !InventoryGrid::FitsInventoryBounds(Item->GridPosition, Size, Inventory->InventorySize))
        || !InventoryGrid::FitsInventoryBounds(InGrabOffset, FIntPoint(1, 1), Size))
        return false;

    SourceGrid = InSourceGrid;
    SourceInventory = Inventory;
    InstanceId = InInstanceId;
    OriginalDefinitionId = Item->DefinitionId;
    OriginalArea = Item->Area;
    OriginalSlot = Item->SlotIndex;
    OriginalPosition = Item->GridPosition;
    OriginalSize = Size;
    OriginalQuantity = Item->Quantity;
    bIsRotated = Item->bIsRotated;
    GrabOffset = InGrabOffset;
    return true;
}

bool UInventoryDragDropOperation::TryGetSourceItem(FItemInstanceData& OutItem) const
{
    OutItem = FItemInstanceData();
    UInventoryGridWidget* Grid = SourceGrid.Get();
    UInventoryComponent* Inventory = SourceInventory.Get();
    if (!Grid || !Inventory || Grid->ObservedInventory.Get() != Inventory)
        return false;

    // RefreshGrid can recycle widgets and Items can reallocate during a drag.
    const FItemInstanceData* Item = FindDragSourceItem(*Inventory, InstanceId);
    if (!Item || Item->Quantity != OriginalQuantity || Item->DefinitionId != OriginalDefinitionId
        || Item->GridPosition != OriginalPosition || InventoryGrid::GetOccupiedGridSize(Inventory, *Item) != OriginalSize
        || Item->bIsRotated != bIsRotated
        || Item->Area != OriginalArea || Item->SlotIndex != OriginalSlot
        || (OriginalArea == EInventoryArea::Grid && !InventoryGrid::FitsInventoryBounds(OriginalPosition,
            OriginalSize, Inventory->InventorySize)))
        return false;

    OutItem = *Item;
    return true;
}

UInventoryComponent* UInventoryDragDropOperation::GetSourceInventory() const
{
    return SourceInventory.Get();
}

UInventoryGridWidget* UInventoryDragDropOperation::GetSourceGrid() const
{
    return SourceGrid.Get();
}

