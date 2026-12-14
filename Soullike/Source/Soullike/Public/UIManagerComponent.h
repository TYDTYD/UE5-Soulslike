#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PopupWidgetBase.h"
#include "UIManagerComponent.generated.h"

class UInventoryComponent;

UENUM(BlueprintType)
enum class EPopupType : uint8
{
    None,
    Inventory, 
    Equipment, 
    Settings, 
    ItemDetails, 
    Confirmation,
    InteractInventory,
    ConsumableMenu
};

UCLASS(ClassGroup=(UI), meta=(BlueprintSpawnableComponent))
class SOULLIKE_API UUIManagerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UUIManagerComponent();
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    UPopupWidgetBase* OpenPopup(EPopupType Type);

    bool OpenInteractInventory(UInventoryComponent* TargetInventory);
    void CloseInteractInventory();
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    void TogglePopup(EPopupType Type);
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    void ClosePopup(UPopupWidgetBase* Popup);
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    void CloseTopPopup();
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    void CloseAllPopups();
    
    UFUNCTION(BlueprintCallable, Category="UI|Popup")
    void ToggleInventory();
    
    UFUNCTION(BlueprintPure, Category="UI|Popup")
    bool HasOpenPopups() const { return !OpenPopupStack.IsEmpty(); }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditDefaultsOnly, Category="UI|HUD")
    TSubclassOf<UUserWidget> MainHUDClass;
    
    UPROPERTY(EditDefaultsOnly, Category="UI")
    TMap<EPopupType, TSubclassOf<UPopupWidgetBase>> PopupClasses;
    // Preserves the existing BP inventory assignment. PopupClasses takes priority.
    
    UPROPERTY(EditDefaultsOnly, Category="UI")
    TSubclassOf<UPopupWidgetBase> InventoryWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category="UI|Popup")
    TSubclassOf<UUserWidget> BackgroundBlurClass;

private:
    friend class UPopupWidgetBase;
    friend class ASoullikePlayerController;

    UFUNCTION()
    void OnPlayerPawnChanged(APawn* OldPawn, APawn* NewPawn);

    UFUNCTION()
    void RefreshLoadout();

    TWeakObjectPtr<UInventoryComponent> PlayerItems;
    void BeginQuickMenuInput();
    void OpenQuickMenu();
    void ConfirmQuickMenu();
    void CancelQuickMenu();
    void FinishQuickMenu(bool bConfirm);
    bool bCanOpenQuickMenu = false;

    UPROPERTY(EditDefaultsOnly, Category="UI|Popup")
    TSubclassOf<UPopupWidgetBase> QuickMenuClass;
    bool HandlePopupShortcut(UPopupWidgetBase* Popup, const FKeyEvent& KeyEvent);
    UPopupWidgetBase* OpenPopupInternal(EPopupType Type, UInventoryComponent* TargetInventory);
    void RefreshPopupState();
    void RefreshBackgroundBlur(APlayerController* PC);

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> MainHUDWidget;

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> BackgroundBlurWidget;

    UPROPERTY(Transient)
    TMap<EPopupType, TObjectPtr<UPopupWidgetBase>> PopupInstances;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPopupWidgetBase>> OpenPopupStack;
    bool bOwnsInputState = false;
    bool bPreviousMouseCursor = false;
};

