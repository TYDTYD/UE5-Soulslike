#include "InventoryItemWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UInventoryItemWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (ItemButton)
        ItemButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    UpdatePresentation();
}

void UInventoryItemWidget::NativeDestruct()
{
    if (ItemButton)
        ItemButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleClicked);
    Super::NativeDestruct();
}

void UInventoryItemWidget::SetItemData(const FItemInstanceData& InItemData)
{
    DisplayedItem = InItemData;
    bHasItem = !InItemData.DefinitionId.IsNone() && InItemData.Quantity > 0;
    UpdatePresentation();
}

void UInventoryItemWidget::ClearItemData()
{
    DisplayedItem = FItemInstanceData();
    DisplayedItem.Quantity = 0;
    bHasItem = false;
    UpdatePresentation();
}

void UInventoryItemWidget::UpdatePresentation()
{
    // DefinitionId remains the label until an item-definition resolver is supplied.
    if (ItemNameText)
        ItemNameText->SetText(bHasItem ? FText::FromName(DisplayedItem.DefinitionId) : FText::GetEmpty());
    if (QuantityText)
        QuantityText->SetText(bHasItem ? FText::AsNumber(DisplayedItem.Quantity) : FText::GetEmpty());
    if (ItemButton)
        ItemButton->SetIsEnabled(bHasItem);
    if (ItemIcon)
        ItemIcon->SetVisibility(ESlateVisibility::Hidden);
}

void UInventoryItemWidget::HandleClicked()
{
    if (bHasItem)
        OnSlotSelected.Broadcast(this);
}
