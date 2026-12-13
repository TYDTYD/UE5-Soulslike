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

struct UInventoryGridWidget::FDropCandidate
{
    EInventoryDropAction Action = EInventoryDropAction::Invalid;
    FIntPoint Position = FIntPoint::ZeroValue;
    FIntPoint Size = FIntPoint::ZeroValue;
    FGuid TargetId;
};

bool UInventoryGridWidget::ResolveDrop(const UInventoryDragDropOperation& Drag,
    FVector2D ScreenPosition, FDropCandidate& OutDrop) const
{
    const UInventoryGridWidget* SourceGrid = Drag.GetSourceGrid();
    if (!SlotLayer || !IsValid(ObservedInventory) || !SourceGrid
        || SourceGrid->GetOwningPlayer() != GetOwningPlayer())
        return false;

    const FGeometry& Geometry = SlotLayer->GetTickSpaceGeometry();
    const FVector2D LocalPosition = Geometry.AbsoluteToLocal(ScreenPosition);
    const FVector2D LocalSize = Geometry.GetLocalSize();
    FIntPoint CursorCell;
    if (LocalPosition.X >= LocalSize.X || LocalPosition.Y >= LocalSize.Y
        || !TryGetCellAtLocalPosition(LocalPosition, DisplayedSize, CursorCell))
        return false;

    FItemInstanceData Item;
    if (!Drag.TryGetSourceItem(Item))
        return false;

    OutDrop.Position = CursorCell - Drag.GrabOffset;
    OutDrop.Action = Drag.GetSourceInventory()->EvaluateDrop(Item.InstanceId, ObservedInventory.Get(),
        CursorCell, OutDrop.Position);
    // A merge uses the existing stack's footprint, even at the edge of the grid.
    if (OutDrop.Action == EInventoryDropAction::MergeStack)
    {
        const FItemInstanceData* Target = ObservedInventory->FindItemAtPosition(CursorCell);
        if (!Target)
            return false;
        OutDrop.TargetId = Target->InstanceId;
        OutDrop.Position = Target->GridPosition;
        OutDrop.Size = InventoryGrid::GetOccupiedGridSize(this, *Target);
    }
    else
    {
        OutDrop.Size = InventoryGrid::GetOccupiedGridSize(this, Item);
    }
    // Invalid placements inside the grid still need a red preview.
    return InventoryGrid::FitsInventoryBounds(OutDrop.Position, OutDrop.Size, DisplayedSize);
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

    // Both grids can refresh synchronously through OnChangeItem.
    ClearPlacementPreview();
    FDropCandidate Drop;
    if (!ResolveDrop(*Drag, InDragDropEvent.GetScreenSpacePosition(), Drop))
        return false;

    UInventoryComponent* Source = Drag->GetSourceInventory();
    switch (Drop.Action)
    {
    case EInventoryDropAction::Move:
        return Source->TryMoveItem(Drag->InstanceId, Drop.Position);
    case EInventoryDropAction::Transfer:
        return Source->TryTransferItem(Drag->InstanceId, ObservedInventory.Get(), Drop.Position);
    case EInventoryDropAction::MergeStack:
        return Source->TryMergeStack(Drag->InstanceId, ObservedInventory.Get(), Drop.TargetId);
    default:
        return false;
    }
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
    FDropCandidate Drop;
    if (!PreviewSlot || !IsValid(Drag) || !ResolveDrop(*Drag, ScreenPosition, Drop))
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
    LayoutItemSlot(*PreviewSlot, Drop.Position, Drop.Size);
    FLinearColor Color = ValidPlacementColor;
    if (Drop.Action == EInventoryDropAction::MergeStack)
        Color = MergeStackColor;
    else if (Drop.Action == EInventoryDropAction::Invalid)
        Color = InvalidPlacementColor;
    PlacementPreview->SetColorAndOpacity(Color);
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
