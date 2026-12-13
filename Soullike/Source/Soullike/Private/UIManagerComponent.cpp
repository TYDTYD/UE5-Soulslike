#include "UIManagerComponent.h"
#include "InteractInventoryWidget.h"
#include "InventoryComponent.h"
#include "SoullikePlayerController.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "GameFramework/PawnMovementComponent.h"

namespace
{
    constexpr int32 PopupBaseZOrder = 100;
}

UUIManagerComponent::UUIManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UUIManagerComponent::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = Cast<APlayerController>(GetOwner());
    if (!MainHUDClass || !PC || !PC->IsLocalController() || !PC->GetLocalPlayer())
        return;

    MainHUDWidget = CreateWidget<UUserWidget>(PC, MainHUDClass);
    if (MainHUDWidget)
    {
        MainHUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
        if (MainHUDWidget->AddToPlayerScreen(0))
            return;
        MainHUDWidget = nullptr;
    }

    UE_LOG(LogTemp, Warning, TEXT("Failed to display HUD for %s"), *GetNameSafe(PC));
}

UPopupWidgetBase* UUIManagerComponent::OpenPopup(EPopupType Type)
{
    return OpenPopupInternal(Type, nullptr);
}

bool UUIManagerComponent::OpenInteractInventory(UInventoryComponent* TargetInventory)
{
    const ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(GetOwner());
    if (!PC || !PC->IsViewingLoot(TargetInventory))
        return false;
    return OpenPopupInternal(EPopupType::InteractInventory, TargetInventory) != nullptr;
}

void UUIManagerComponent::CloseInteractInventory()
{
    ClosePopup(PopupInstances.FindRef(EPopupType::InteractInventory));
}

UPopupWidgetBase* UUIManagerComponent::OpenPopupInternal(EPopupType Type, UInventoryComponent* TargetInventory)
{
    if (Type == EPopupType::InteractInventory && !IsValid(TargetInventory))
        return nullptr;

    APlayerController* PC = Cast<APlayerController>(GetOwner());
    if (!PC || !PC->IsLocalController())
        return nullptr;
    UPopupWidgetBase* Popup = PopupInstances.FindRef(Type);
    if (!IsValid(Popup))
    {
        TSubclassOf<UPopupWidgetBase> Class = PopupClasses.FindRef(Type);
        if (!Class && Type == EPopupType::Inventory)
            Class = InventoryWidgetClass;
        if (!Class)
        {
            UE_LOG(LogTemp, Warning, TEXT("No popup class configured for type %d"), static_cast<int32>(Type));
            return nullptr;
        }
        Popup = CreateWidget<UPopupWidgetBase>(PC, Class);
        if (!Popup)
            return nullptr;
        Popup->OnCloseRequested.AddUniqueDynamic(this, &UUIManagerComponent::ClosePopup);
        PopupInstances.Add(Type, Popup);
    }
    if (Type == EPopupType::InteractInventory)
    {
        UInteractInventoryWidget* LootPopup = Cast<UInteractInventoryWidget>(Popup);
        if (!ensureMsgf(LootPopup, TEXT("InteractInventory requires a UInteractInventoryWidget subclass")))
            return nullptr;
        LootPopup->SetLootTargetInventory(TargetInventory);
    }
    const bool bAlreadyOpen = OpenPopupStack.Contains(Popup);
    OpenPopupStack.Remove(Popup);
    OpenPopupStack.Add(Popup);
    if (!Popup->IsInViewport())
        Popup->AddToViewport(PopupBaseZOrder);
    if (!Popup->IsInViewport())
    {
        ClosePopup(Popup);
        return nullptr;
    }
    if (!bAlreadyOpen)
        Popup->OpenPopup();
    RefreshPopupState();
    return Popup;
}

void UUIManagerComponent::TogglePopup(EPopupType Type)
{
    UPopupWidgetBase* Popup = PopupInstances.FindRef(Type);
    if (Popup && OpenPopupStack.Contains(Popup))
        ClosePopup(Popup);
    else
        OpenPopup(Type);
}

void UUIManagerComponent::ClosePopup(UPopupWidgetBase* Popup)
{
    if (!Popup || OpenPopupStack.Remove(Popup) == 0)
        return;
    Popup->ClosePopup();
    RefreshPopupState();
}

void UUIManagerComponent::CloseTopPopup()
{
    if (!OpenPopupStack.IsEmpty())
        ClosePopup(OpenPopupStack.Last());
}

void UUIManagerComponent::CloseAllPopups()
{
    const auto ClosingPopups = OpenPopupStack;
    OpenPopupStack.Empty();
    for (UPopupWidgetBase* Popup : ClosingPopups)
        if (IsValid(Popup))
            Popup->ClosePopup();
    RefreshPopupState();
}

void UUIManagerComponent::ToggleInventory()
{
    TogglePopup(EPopupType::Inventory);
}

void UUIManagerComponent::RefreshBackgroundBlur(APlayerController* PC)
{
    // A popup that opts out must not remove the backdrop of a popup below it.
    const bool bNeedsBlur = PC && PC->IsLocalController() && BackgroundBlurClass
        && OpenPopupStack.ContainsByPredicate([](const TObjectPtr<UPopupWidgetBase>& Popup)
        {
            return IsValid(Popup.Get()) && Popup->bUseBackgroundBlur && Popup->IsInViewport();
        });
    if (!bNeedsBlur)
    {
        if (IsValid(BackgroundBlurWidget))
            BackgroundBlurWidget->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    if (!IsValid(BackgroundBlurWidget))
        BackgroundBlurWidget = CreateWidget<UUserWidget>(PC, BackgroundBlurClass);
    if (!BackgroundBlurWidget)
        return;

    BackgroundBlurWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (!BackgroundBlurWidget->IsInViewport())
        BackgroundBlurWidget->AddToViewport(PopupBaseZOrder - 1);
}

void UUIManagerComponent::RefreshPopupState()
{
    APlayerController* PC = Cast<APlayerController>(GetOwner());
    RefreshBackgroundBlur(PC);
    if (!PC || !PC->IsLocalController())
        return;
    if (!OpenPopupStack.IsEmpty())
    {
        if (!bOwnsInputState)
        {
            bPreviousMouseCursor = PC->bShowMouseCursor;
            bOwnsInputState = true;
            PC->SetIgnoreMoveInput(true);
            PC->SetIgnoreLookInput(true);
            PC->FlushPressedKeys();
            if (APawn* Pawn = PC->GetPawn())
            {
                if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
                    Movement->StopMovementImmediately();
                if (ACharacter* Character = Cast<ACharacter>(Pawn))
                    Character->StopJumping();
            }
        }
        for (int32 Index = 0; Index < OpenPopupStack.Num(); ++Index)
        {
            UPopupWidgetBase* Popup = OpenPopupStack[Index];
            Popup->SetIsEnabled(Index == OpenPopupStack.Num() - 1);
            if (UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get(GetWorld()))
            {
                FGameViewportWidgetSlot Slot = Viewport->GetWidgetSlot(Popup);
                Slot.ZOrder = PopupBaseZOrder + Index;
                Viewport->SetWidgetSlot(Popup, Slot);
            }
        }
        UPopupWidgetBase* Top = OpenPopupStack.Last();
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(Top->TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = true;
        Top->FocusPopup();
    }
    else if (bOwnsInputState)
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
        // This manager is owned by the gameplay controller, whose baseline is GameOnly.
        PC->SetInputMode(FInputModeGameOnly());
        PC->FlushPressedKeys();
        PC->bShowMouseCursor = bPreviousMouseCursor;
        bOwnsInputState = false;
    }
}

void UUIManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (IsValid(MainHUDWidget))
        MainHUDWidget->RemoveFromParent();
    MainHUDWidget = nullptr;
    CloseAllPopups();
    if (IsValid(BackgroundBlurWidget))
        BackgroundBlurWidget->RemoveFromParent();
    BackgroundBlurWidget = nullptr;
    for (const auto& Entry : PopupInstances)
    {
        if (UPopupWidgetBase* Popup = Entry.Value)
        {
            Popup->OnCloseRequested.RemoveDynamic(this, &UUIManagerComponent::ClosePopup);
            Popup->RemoveFromParent();
        }
    }
    PopupInstances.Empty();
    Super::EndPlay(EndPlayReason);
}
