#include "InventoryGridWidget.h"
#include "InventoryComponent.h"
#include "InventoryItemWidget.h"
#include "Components/CanvasPanel.h"

#include "Components/CanvasPanelSlot.h"

void UInventoryGridWidget::NativeDestruct()
{
    SetInventory(nullptr);
    Cells.Reset();
    Super::NativeDestruct();
}

void UInventoryGridWidget::NativePreConstruct()
{
    Super::NativePreConstruct();
    Cells.Reset();
    if (BagGrid)
    {
        Cells.Reserve(BagGrid->GetChildrenCount());
        for (UWidget* Child : BagGrid->GetAllChildren())
        {
            UInventoryItemWidget* ItemWidget = Cast<UInventoryItemWidget>(Child);
            if (!ItemWidget)
                continue;
            // The shared designer template contains six rows. Smaller bags use four.
            const int32 Index = Cells.Num();
            if (Index / Columns >= GridRows)
            {
                ItemWidget->SetVisibility(ESlateVisibility::Collapsed);
                continue;
            }
            ItemWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if (UCanvasPanelSlot* CellSlot = Cast<UCanvasPanelSlot>(ItemWidget->Slot))
            {
                const float Step = CellSize + CellGap;
                CellSlot->SetPosition(FVector2D(Index % Columns, Index / Columns) * Step);
                CellSlot->SetSize(FVector2D(CellSize, CellSize));
            }
            Cells.Add(ItemWidget);
        }
    }
    RefreshGrid();
}

void UInventoryGridWidget::SetInventory(UInventoryComponent* Inventory)
{
    if (IsValid(ObservedInventory))
        ObservedInventory->OnChangeItem.RemoveDynamic(this, &ThisClass::RefreshGrid);
    ObservedInventory = IsValid(Inventory) ? Inventory : nullptr;
    if (ObservedInventory)
        ObservedInventory->OnChangeItem.AddUniqueDynamic(this, &ThisClass::RefreshGrid);
    RefreshGrid();
}

void UInventoryGridWidget::RefreshGrid()
{
    if (Cells.IsEmpty())
        return;

    TArray<const FItemInstanceData*> Layout;
    Layout.Init(nullptr, Cells.Num());
    if (IsValid(ObservedInventory))
    {
        TArray<const FItemInstanceData*> Pending;
        for (const FItemInstanceData& Item : ObservedInventory->Items)
        {
            const FIntPoint Position = Item.GridPosition;
            if (Position.X >= 0 && Position.X < Columns && Position.Y >= 0 &&
                Position.Y < FMath::DivideAndRoundUp(Cells.Num(), Columns))
            {
                const int32 Index = Position.Y * Columns + Position.X;
                if (Layout.IsValidIndex(Index) && !Layout[Index])
                {
                    Layout[Index] = &Item;
                    continue;
                }
            }
            if (Position != FIntPoint(-1, -1))
                UE_LOG(LogTemp, Warning, TEXT("Invalid or occupied inventory cell (%d, %d) for %s."),
                    Position.X, Position.Y, *Item.DefinitionId.ToString());
            Pending.Add(&Item);
        }

        // Only fill gaps after reserving all explicit positions. Never mutate inventory data here.
        int32 Next = 0;
        for (const FItemInstanceData*& Entry : Layout)
        {
            if (!Pending.IsValidIndex(Next))
                break;
            if (!Entry)
                Entry = Pending[Next++];
        }
        if (Next < Pending.Num())
            UE_LOG(LogTemp, Warning, TEXT("No visible inventory slots for %d items."), Pending.Num() - Next);
    }

    for (int32 Index = 0; Index < Cells.Num(); ++Index)
    {
        if (Layout[Index])
            Cells[Index]->SetItemData(*Layout[Index]);
        else
            Cells[Index]->ClearItemData();
    }
}

