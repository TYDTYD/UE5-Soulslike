#include "InteractInventoryWidget.h"
#include "InventoryComponent.h"
#include "InventoryGridWidget.h"
#include "SoullikePlayerController.h"
#include "Components/Button.h"
#include "GameFramework/Actor.h"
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
    if (Inventory)
    {
        const ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(GetOwningPlayer());
        if (!PC || !PC->IsViewingLoot(Inventory))
            return;
    }
    else if (bPopupOpen)
    {
        RequestClose();
        return;
    }
    if (UInventoryComponent* Previous = LootTargetInventory.Get())
    {
        if (AActor* Owner = Previous->GetOwner())
            Owner->OnEndPlay.RemoveDynamic(this, &ThisClass::HandleLootTargetEndPlay);
    }
    LootTargetInventory = IsValid(Inventory) ? Inventory : nullptr;
    if (LootTargetInventory.IsValid())
    {
        if (AActor* Owner = LootTargetInventory->GetOwner())
            Owner->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandleLootTargetEndPlay);
    }
    if (bPopupOpen && TargetGrid)
        TargetGrid->SetInventory(LootTargetInventory.Get());
}

void UInteractInventoryWidget::HandleLootTargetEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
    if (bPopupOpen)
        RequestClose();
}

void UInteractInventoryWidget::NativeOnPopupOpened()
{
    bPopupOpen = true;
    APawn* Pawn = GetOwningPlayerPawn();
    UInventoryGridWidget::BindSlotGrids(this, Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr);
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
    const bool bWasOpen = bPopupOpen;
    bPopupOpen = false;
    UInventoryGridWidget::BindSlotGrids(this, nullptr);
    if (PlayerGrid)
        PlayerGrid->SetInventory(nullptr);
    if (TargetGrid)
        TargetGrid->SetInventory(nullptr);
    SetLootTargetInventory(nullptr);
    if (bWasOpen)
    {
        if (ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(GetOwningPlayer()))
            PC->NotifyLootClosed();
    }
}

