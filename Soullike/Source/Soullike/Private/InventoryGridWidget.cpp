#include "InventoryGridWidget.h"
#include "InventoryComponent.h"
#include "InventoryDragDropOperation.h"
#include "InventoryGridLayout.h"
#include "InventoryItemWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Containers/BitArray.h"
#include "Input/DragAndDrop.h"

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

    // The canvas receives drag events over empty cells; background images ignore input.
    SlotLayer->SetVisibility(ESlateVisibility::Visible);
    ItemLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    DisplayedSize = FIntPoint::ZeroValue;
    RefreshGrid();
}

bool UInventoryGridWidget::TryGetCellAtLocalPosition(FVector2D LocalPosition, FIntPoint Bounds,
    FIntPoint& OutCell) const
{
    if (Bounds.X <= 0 || Bounds.Y <= 0 || CellSize <= 0.f || CellGap < 0.f || LocalPosition.ContainsNaN())
        return false;

    const double Step = CellSize + CellGap;
    // Exclude the trailing gap and any unused area in the fixed-size panel.
    if (LocalPosition.X < 0 || LocalPosition.Y < 0
        || LocalPosition.X >= Bounds.X * Step - CellGap || LocalPosition.Y >= Bounds.Y * Step - CellGap)
        return false;

    // Split internal gaps between adjacent cells, both when grabbing and when dragging.
    const double HalfGap = CellGap * 0.5;
    OutCell = FIntPoint(FMath::FloorToInt((LocalPosition.X + HalfGap) / Step),
        FMath::FloorToInt((LocalPosition.Y + HalfGap) / Step));
    return true;
}

bool UInventoryGridWidget::TryGetDropPosition(const UInventoryDragDropOperation& Drag,
    FVector2D ScreenPosition, FIntPoint& OutPosition, FItemInstanceData& OutItem) const
{
    if (!SlotLayer || !IsValid(ObservedInventory) || Drag.GetSourceInventory() != ObservedInventory.Get())
        return false;

    const FGeometry& Geometry = SlotLayer->GetTickSpaceGeometry();
    const FVector2D LocalPosition = Geometry.AbsoluteToLocal(ScreenPosition);
    const FVector2D LocalSize = Geometry.GetLocalSize();
    FIntPoint CursorCell;
    if (LocalPosition.X >= LocalSize.X || LocalPosition.Y >= LocalSize.Y
        || !TryGetCellAtLocalPosition(LocalPosition, DisplayedSize, CursorCell))
        return false;

    if (!Drag.TryGetSourceItem(OutItem))
        return false;

    const FIntPoint Candidate = CursorCell - Drag.GrabOffset;
    if (!InventoryGrid::FitsInventoryBounds(Candidate, InventoryGrid::GetOccupiedGridSize(this, OutItem), DisplayedSize))
        return false;

    OutPosition = Candidate;
    return true;
}

bool UInventoryGridWidget::NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    UInventoryDragDropOperation* Drag = Cast<UInventoryDragDropOperation>(InOperation);
    if (!Drag)
        return Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation);

    return UpdatePlacementPreview(Drag, InDragDropEvent.GetScreenSpacePosition());
}

void UInventoryGridWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
    ClearPlacementPreview();
    Super::NativeOnDragLeave(InDragDropEvent, InOperation);
}

bool UInventoryGridWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    const UInventoryDragDropOperation* Drag = Cast<UInventoryDragDropOperation>(InOperation);
    if (!Drag)
        return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

    // TryMoveItem can synchronously refresh this grid through OnChangeItem.
    ClearPlacementPreview();
    FIntPoint TargetPosition;
    FItemInstanceData Item;
    if (!TryGetDropPosition(*Drag, InDragDropEvent.GetScreenSpacePosition(), TargetPosition, Item))
        return false;

    return ObservedInventory->TryMoveItem(Item.InstanceId, TargetPosition);
}

void UInventoryGridWidget::LayoutItemSlot(UCanvasPanelSlot& ItemSlot, FIntPoint Position, FIntPoint Size) const
{
    const float Step = CellSize + CellGap;
    ItemSlot.SetPosition(FVector2D(Position.X, Position.Y) * Step);
    ItemSlot.SetSize(FVector2D(Size.X * Step - CellGap, Size.Y * Step - CellGap));
}

bool UInventoryGridWidget::UpdatePlacementPreview(UInventoryDragDropOperation* Drag, FVector2D ScreenPosition)
{
    UCanvasPanelSlot* PreviewSlot = PlacementPreview ? Cast<UCanvasPanelSlot>(PlacementPreview->Slot) : nullptr;
    FIntPoint Candidate;
    FItemInstanceData Item;
    if (!PreviewSlot || !IsValid(Drag) || !TryGetDropPosition(*Drag, ScreenPosition, Candidate, Item))
    {
        ClearPlacementPreview();
        return false;
    }

    if (PreviewDrag.Get() != Drag)
    {
        ClearPlacementPreview();
        PreviewDrag = Drag;
        Drag->OnDrop.AddUniqueDynamic(this, &ThisClass::HandlePreviewFinished);
        Drag->OnDragCancelled.AddUniqueDynamic(this, &ThisClass::HandlePreviewFinished);
    }

    PreviewScreenPosition = ScreenPosition;
    const bool bCanPlace = ObservedInventory->CanPlaceItem(Item, Candidate);
    LayoutItemSlot(*PreviewSlot, Candidate, InventoryGrid::GetOccupiedGridSize(this, Item));
    PlacementPreview->SetColorAndOpacity(bCanPlace ? ValidPlacementColor : InvalidPlacementColor);
    PlacementPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
    return true;
}

void UInventoryGridWidget::HandlePreviewFinished(UDragDropOperation* Operation)
{
    if (PreviewDrag.Get() == Operation)
        ClearPlacementPreview();
}

void UInventoryGridWidget::ClearPlacementPreview()
{
    if (UInventoryDragDropOperation* Drag = PreviewDrag.Get())
    {
        Drag->OnDrop.RemoveDynamic(this, &ThisClass::HandlePreviewFinished);
        Drag->OnDragCancelled.RemoveDynamic(this, &ThisClass::HandlePreviewFinished);
    }
    PreviewDrag.Reset();
    if (PlacementPreview)
        PlacementPreview->SetVisibility(ESlateVisibility::Collapsed);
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
    ClearPlacementPreview();
    if (!IsValid(Inventory) || ObservedInventory.Get() != Inventory)
    {
        for (UInventoryItemWidget* ItemWidget : ItemWidgets)
            ItemWidget->ResetDragState();
    }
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
    // Removing another item can shift array indices. Keep the source widget with its item.
    if (Bounds.X > 0)
    {
        const int32 SourceIndex = ItemWidgets.IndexOfByPredicate([](const TObjectPtr<UInventoryItemWidget>& Widget)
        {
            return Widget->ActiveDrag.IsValid();
        });
        if (SourceIndex != INDEX_NONE)
        {
            const FGuid Id = ItemWidgets[SourceIndex]->DisplayedItem.InstanceId;
            const int32 NewIndex = ObservedInventory->Items.IndexOfByPredicate([Id](const FItemInstanceData& Item)
            {
                return Item.InstanceId == Id;
            });
            if (NewIndex == INDEX_NONE)
                ItemWidgets[SourceIndex]->ResetDragState();
            else if (NewIndex != SourceIndex && ItemWidgets.IsValidIndex(NewIndex))
                ItemWidgets.Swap(SourceIndex, NewIndex);
        }
    }
    const int32 Columns = Bounds.X;
    TBitArray<> Occupied(false, Bounds.X * Bounds.Y);
    int32 Used = 0;
    auto TryDisplay = [&](const FItemInstanceData& Item, FIntPoint Position)
    {
        const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(this, Item);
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
        LayoutItemSlot(*ItemSlot, Position, Size);
        ItemWidget->SourceGrid = this;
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

    // Inventory changes can affect the hovered cells even while the pointer is stationary.
    if (UInventoryDragDropOperation* Drag = PreviewDrag.Get())
        UpdatePlacementPreview(Drag, PreviewScreenPosition);
}
