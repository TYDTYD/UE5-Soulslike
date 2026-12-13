#include "InteractInventoryWidget.h"
#include "InventoryComponent.h"
#include "InventoryGridWidget.h"
#include "Components/Button.h"
#include "GameFramework/Pawn.h"

void UInteractInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (CloseButton)
        CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
}

void UInteractInventoryWidget::NativeDestruct()
{
    DisconnectGrids();
    if (CloseButton)
        CloseButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleCloseClicked);
    Super::NativeDestruct();
}

void UInteractInventoryWidget::HandleCloseClicked()
{
    RequestClose();
}

void UInteractInventoryWidget::SetLootTargetInventory(UInventoryComponent* Inventory)
{
    LootTargetInventory = Inventory;
    if (bPopupOpen && TargetGrid)
        TargetGrid->SetInventory(LootTargetInventory.Get());
}

void UInteractInventoryWidget::NativeOnPopupOpened()
{
    bPopupOpen = true;
    APawn* Pawn = GetOwningPlayerPawn();
    if (PlayerGrid)
        PlayerGrid->SetInventory(Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr);
    if (TargetGrid)
        TargetGrid->SetInventory(LootTargetInventory.Get());
    Super::NativeOnPopupOpened();
}

void UInteractInventoryWidget::NativeOnPopupClosed()
{
    DisconnectGrids();
    Super::NativeOnPopupClosed();
}

void UInteractInventoryWidget::DisconnectGrids()
{
    bPopupOpen = false;
    if (PlayerGrid)
        PlayerGrid->SetInventory(nullptr);
    if (TargetGrid)
        TargetGrid->SetInventory(nullptr);
    LootTargetInventory.Reset();
}
