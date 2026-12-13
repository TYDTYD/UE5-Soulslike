#include "InventoryGridWidget.h"
#include "InventoryComponent.h"
#include "InventoryGridLayout.h"
#include "InventoryItemWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Containers/BitArray.h"

UInventoryGridWidget::UInventoryGridWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SlotBrush = FSlateRoundedBoxBrush(FLinearColor(0.022f, 0.022f, 0.022f), 0.f,
        FLinearColor(0.13f, 0.13f, 0.13f), 1.f);
}

void UInventoryGridWidget::NativeDestruct()
{
    SetInventory(nullptr);
    if (ItemLayer)
        ItemLayer->ClearChildren();
    ItemWidgets.Reset();
    Super::NativeDestruct();
}

void UInventoryGridWidget::NativePreConstruct()
{
    Super::NativePreConstruct();
    if (!SlotLayer || !ItemLayer)
        return;

    SlotLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
    ItemLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    DisplayedSize = FIntPoint::ZeroValue;
    RefreshGrid();
}

void UInventoryGridWidget::UpdateSlotLayer(FIntPoint Bounds)
{
    const int32 Count = Bounds.X * Bounds.Y;
    if (DisplayedSize == Bounds && SlotLayer->GetChildrenCount() == Count)
        return;

    SlotLayer->ClearChildren();
    const float Step = CellSize + CellGap;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        UImage* Cell = WidgetTree->ConstructWidget<UImage>();
        Cell->SetBrush(SlotBrush);
        Cell->SetVisibility(ESlateVisibility::HitTestInvisible);
        UCanvasPanelSlot* CellSlot = SlotLayer->AddChildToCanvas(Cell);
        CellSlot->SetPosition(FVector2D(Index % Bounds.X, Index / Bounds.X) * Step);
        CellSlot->SetSize(FVector2D(CellSize, CellSize));
    }
    DisplayedSize = Bounds;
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
    if (!SlotLayer || !ItemLayer || !WidgetTree || IsDesignTime())
        return;

    FIntPoint Bounds = IsValid(ObservedInventory) ? ObservedInventory->InventorySize : FIntPoint::ZeroValue;
    if (Bounds.X <= 0 || Bounds.Y <= 0 || Bounds.X > MAX_int32 / Bounds.Y)
        Bounds = FIntPoint::ZeroValue;

    UpdateSlotLayer(Bounds);
    const int32 Columns = Bounds.X;
    TBitArray<> Occupied(false, Bounds.X * Bounds.Y);
    int32 Used = 0;
    auto TryDisplay = [&](const FItemInstanceData& Item, FIntPoint Position)
    {
        const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(Item);
        if (!InventoryGrid::FitsInventoryBounds(Position, Size, Bounds))
            return false;

        const FIntPoint End = Position + Size;
        for (int32 Y = Position.Y; Y < End.Y; ++Y)
            for (int32 X = Position.X; X < End.X; ++X)
                if (Occupied[Y * Columns + X])
                    return false;

        if (Used == ItemWidgets.Num())
        {
            UInventoryItemWidget* NewWidget = CreateWidget<UInventoryItemWidget>(this, ItemWidgetClass);
            if (!NewWidget || !ItemLayer->AddChildToCanvas(NewWidget))
                return false;
            ItemWidgets.Add(NewWidget);
        }

        UInventoryItemWidget* ItemWidget = ItemWidgets[Used++];
        UCanvasPanelSlot* ItemSlot = CastChecked<UCanvasPanelSlot>(ItemWidget->Slot);
        const float Step = CellSize + CellGap;
        ItemSlot->SetPosition(FVector2D(Position.X, Position.Y) * Step);
        ItemSlot->SetSize(FVector2D(Size.X * Step - CellGap, Size.Y * Step - CellGap));
        ItemWidget->SourceGrid = this;
        ItemWidget->CellStep = Step;
        ItemWidget->SetItemData(Item);
        ItemWidget->SetVisibility(ESlateVisibility::Visible);

        for (int32 Y = Position.Y; Y < End.Y; ++Y)
            for (int32 X = Position.X; X < End.X; ++X)
                Occupied[Y * Columns + X] = true;
        return true;
    };

    if (Columns > 0 && ensureMsgf(ItemWidgetClass.Get() != nullptr,
        TEXT("Assign ItemWidgetClass on %s"), *GetName()))
    {
        // Only render committed positions. The component owns automatic placement.
        for (const FItemInstanceData& Item : ObservedInventory->Items)
        {
            if (!TryDisplay(Item, Item.GridPosition))
                UE_LOG(LogTemp, Warning, TEXT("Cannot display %s at (%d, %d)."),
                    *Item.DefinitionId.ToString(), Item.GridPosition.X, Item.GridPosition.Y);
        }
    }

    for (int32 Index = Used; Index < ItemWidgets.Num(); ++Index)
    {
        ItemWidgets[Index]->ClearItemData();
        ItemWidgets[Index]->SetVisibility(ESlateVisibility::Collapsed);
    }
}
