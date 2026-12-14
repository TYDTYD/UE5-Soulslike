#include "InventoryWidget.h"
#include "InventoryComponent.h"
#include "InventoryGridWidget.h"
#include "Components/Button.h"
#include "GameFramework/Pawn.h"

void UInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (CloseButton)
        CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
}

void UInventoryWidget::NativeDestruct()
{
    UInventoryGridWidget::BindSlotGrids(this, nullptr);
    if (PlayerGrid)
        PlayerGrid->SetInventory(nullptr);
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
    APawn* Pawn = GetOwningPlayerPawn();
    UInventoryGridWidget::BindSlotGrids(this, Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr);
    if (PlayerGrid)
        PlayerGrid->SetInventory(Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr);
    Super::NativeOnPopupOpened();
}

void UInventoryWidget::NativeOnPopupClosed()
{
    UInventoryGridWidget::BindSlotGrids(this, nullptr);
    if (PlayerGrid)
        PlayerGrid->SetInventory(nullptr);
    Super::NativeOnPopupClosed();
}

void UInventoryWidget::RefreshInventory()
{
    if (PlayerGrid)
        PlayerGrid->RefreshGrid();
}

