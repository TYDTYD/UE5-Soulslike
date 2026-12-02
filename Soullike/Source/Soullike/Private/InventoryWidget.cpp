#include "InventoryWidget.h"
#include "InventoryComponent.h"
#include "InventoryItemWidget.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/Pawn.h"

void UInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (CloseButton)
        CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
}

void UInventoryWidget::NativeDestruct()
{
    DisconnectInventory();
    if (CloseButton)
        CloseButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleCloseClicked);
    Super::NativeDestruct();
}

void UInventoryWidget::HandleCloseClicked()
{
    RequestClose();
}

void UInventoryWidget::NativeOnPopupOpened()
{
    DisconnectInventory();
    if (APawn* Pawn = GetOwningPlayerPawn())
        ObservedInventory = Pawn->FindComponentByClass<UInventoryComponent>();
    if (IsValid(ObservedInventory))
        ObservedInventory->OnChangeItem.AddUniqueDynamic(this, &ThisClass::RefreshInventory);
    RefreshInventory();
    Super::NativeOnPopupOpened();
}

void UInventoryWidget::NativeOnPopupClosed()
{
    DisconnectInventory();
    Super::NativeOnPopupClosed();
}

void UInventoryWidget::DisconnectInventory()
{
    if (IsValid(ObservedInventory))
        ObservedInventory->OnChangeItem.RemoveDynamic(this, &ThisClass::RefreshInventory);
    ObservedInventory = nullptr;
}

void UInventoryWidget::RefreshInventory()
{
    if (!BagGrid)
        return;
    int32 ItemIndex = 0;
    for (UWidget* Child : BagGrid->GetAllChildren())
    {
        UInventoryItemWidget* ItemWidget = Cast<UInventoryItemWidget>(Child);
        if (!ItemWidget)
            continue;
        if (IsValid(ObservedInventory) && ObservedInventory->Items.IsValidIndex(ItemIndex))
            ItemWidget->SetItemData(ObservedInventory->Items[ItemIndex]);
        else
            ItemWidget->ClearItemData();
        ++ItemIndex;
    }
    if (IsValid(ObservedInventory) && ObservedInventory->Items.Num() > ItemIndex)
        UE_LOG(LogTemp, Warning, TEXT("Inventory has %d items but only %d visible bag slots."),
            ObservedInventory->Items.Num(), ItemIndex);
}
