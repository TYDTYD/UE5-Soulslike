#include "InventoryItemWidget.h"
#include "InventoryDragDropOperation.h"
#include "InventoryGridLayout.h"
#include "InventoryGridWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "SoullikeGameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"

void UInventoryItemWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // The button provides styling only. Route pointer input to the item widget.
    if (ItemButton)
        ItemButton->SetVisibility(ESlateVisibility::HitTestInvisible);
    UpdatePresentation();
}

void UInventoryItemWidget::NativeDestruct()
{
    ResetDragState();
    Super::NativeDestruct();
}

FReply UInventoryItemWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (bHasItem && SourceGrid.IsValid() && DisplayedItem.InstanceId.IsValid()
        && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        // Drag detection happens after the cursor has already moved.
        PressedInstanceId = DisplayedItem.InstanceId;
        PressedPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
        return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
    }
    if (bHasItem && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
    {
        OnSlotSelected.Broadcast(this);
        return FReply::Handled();
    }
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UInventoryItemWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && PressedInstanceId.IsValid())
    {
        PressedInstanceId.Invalidate();
        return FReply::Handled();
    }
    return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UInventoryItemWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent,
    UDragDropOperation*& OutOperation)
{
    const FGuid Id = PressedInstanceId;
    PressedInstanceId.Invalidate();
    if (!bHasItem || !Id.IsValid() || Id != DisplayedItem.InstanceId || !SourceGrid.IsValid()
        || ActiveDrag.IsValid() || !InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
        return;

    const FVector2D LocalSize = InGeometry.GetLocalSize();
    if (LocalSize.X <= 0 || LocalSize.Y <= 0 || PressedPosition.X < 0 || PressedPosition.Y < 0
        || PressedPosition.X >= LocalSize.X || PressedPosition.Y >= LocalSize.Y)
        return;

    FIntPoint GrabOffset = FIntPoint::ZeroValue;
    if (DisplayedItem.Area == EInventoryArea::Grid && !SourceGrid->TryGetCellAtLocalPosition(PressedPosition,
        InventoryGrid::GetOccupiedGridSize(this, DisplayedItem), GrabOffset))
        return;

    UInventoryDragDropOperation* Drag = NewObject<UInventoryDragDropOperation>();
    if (!Drag->InitializeDrag(SourceGrid.Get(), Id, GrabOffset) || Drag->OriginalPosition != DisplayedItem.GridPosition || Drag->bIsRotated != DisplayedItem.bIsRotated)
        return;

    FItemInstanceData CurrentItem;
    if (!Drag->TryGetSourceItem(CurrentItem)
        || CurrentItem.DefinitionId != DisplayedItem.DefinitionId)
        return;

    UInventoryItemWidget* Visual = CreateWidget<UInventoryItemWidget>(this, GetClass());
    if (!Visual)
        return;
    Visual->SetItemData(CurrentItem);
    Visual->SetVisibility(ESlateVisibility::HitTestInvisible);

    // UMG applies viewport DPI to the decorator. Preserve the source ScaleBox scale as well.
    const float DPI = UWidgetLayoutLibrary::GetViewportScale(this);
    if (DPI <= 0.f)
        return;
    const FVector2D AbsoluteSize = InGeometry.GetAbsoluteSize();
    const FVector2D VisualSize = AbsoluteSize / DPI;
    USizeBox* VisualBox = NewObject<USizeBox>(Drag);
    VisualBox->SetWidthOverride(static_cast<float>(VisualSize.X));
    VisualBox->SetHeightOverride(static_cast<float>(VisualSize.Y));
    VisualBox->SetContent(Visual);
    VisualBox->SetVisibility(ESlateVisibility::HitTestInvisible);
    VisualBox->SetRenderOpacity(0.8f);
    Drag->DefaultDragVisual = VisualBox;
    Drag->Pivot = EDragPivot::TopLeft;
    Drag->Offset = FVector2D(-PressedPosition.X / LocalSize.X, -PressedPosition.Y / LocalSize.Y);

    Drag->OnDrop.AddDynamic(this, &ThisClass::HandleDragFinished);
    Drag->OnDragCancelled.AddDynamic(this, &ThisClass::HandleDragFinished);
    ActiveDrag = Drag;
    OriginalOpacity = GetRenderOpacity();
    SetRenderOpacity(OriginalOpacity * 0.3f);
    OutOperation = Drag;
}

void UInventoryItemWidget::HandleDragFinished(UDragDropOperation* Operation)
{
    if (ActiveDrag.Get() == Operation)
        ResetDragState(false);
}

void UInventoryItemWidget::ResetDragState(bool bCancelOperation)
{
    PressedInstanceId.Invalidate();
    if (ActiveDrag.IsExplicitlyNull())
        return;

    // Cancellation dispatches callbacks synchronously. Release our state before notifying Slate.
    UDragDropOperation* Drag = ActiveDrag.Get();
    ActiveDrag.Reset();
    SetRenderOpacity(OriginalOpacity);
    if (!Drag)
        return;

    Drag->OnDrop.RemoveDynamic(this, &ThisClass::HandleDragFinished);
    Drag->OnDragCancelled.RemoveDynamic(this, &ThisClass::HandleDragFinished);

    // During a successful drop Slate has already detached the operation before TryMoveItem refreshes us.
    if (bCancelOperation && FSlateApplication::IsInitialized()
        && UWidgetBlueprintLibrary::GetDragDroppingContent() == Drag)
        UWidgetBlueprintLibrary::CancelDragDrop();
}

void UInventoryItemWidget::SetItemData(const FItemInstanceData& InItemData)
{
    if (!(DisplayedItem == InItemData) || DisplayedItem.Quantity != InItemData.Quantity
        || DisplayedItem.Area != InItemData.Area || DisplayedItem.SlotIndex != InItemData.SlotIndex
        || DisplayedItem.GridPosition != InItemData.GridPosition
        || DisplayedItem.bIsRotated != InItemData.bIsRotated)
        ResetDragState();
    DisplayedItem = InItemData;
    bHasItem = !InItemData.DefinitionId.IsNone() && InItemData.Quantity > 0;
    UpdatePresentation();
}

void UInventoryItemWidget::ClearItemData()
{
    ResetDragState();
    DisplayedItem = FItemInstanceData();
    DisplayedItem.Quantity = 0;
    bHasItem = false;
    UpdatePresentation();
}

void UInventoryItemWidget::UpdatePresentation()
{
    const FItemDefinitionData* Row = bHasItem
        ? USoullikeGameInstance::FindItemDefinition(this, DisplayedItem.DefinitionId) : nullptr;
    if (ItemNameText)
    {
        const FText Label = Row && !Row->ItemName.IsEmpty() ? Row->ItemName : FText::FromName(DisplayedItem.DefinitionId);
        ItemNameText->SetText(bHasItem ? Label : FText::GetEmpty());
    }
    if (QuantityText)
        QuantityText->SetText(bHasItem ? FText::AsNumber(DisplayedItem.Quantity) : FText::GetEmpty());
    if (ItemButton)
        ItemButton->SetIsEnabled(bHasItem);
    if (ItemIcon)
    {
        const TSoftObjectPtr<UTexture2D> Icon = Row ? Row->ItemIcon : TSoftObjectPtr<UTexture2D>();
        if (RequestedIcon != Icon || Icon.IsNull())
        {
            // Clear the previous brush and cancel its stream before reusing this widget.
            ItemIcon->SetBrushFromTexture(nullptr);
            RequestedIcon = Icon;
            if (!Icon.IsNull())
                ItemIcon->SetBrushFromSoftTexture(Icon);
        }
        ItemIcon->SetVisibility(Icon.IsNull() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
    }
}


