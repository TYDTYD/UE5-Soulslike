#pragma once

#include "CoreMinimal.h"
#include "PopupWidgetBase.h"
#include "InteractInventoryWidget.generated.h"

class UButton;
class UInventoryComponent;
class UInventoryGridWidget;

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInteractInventoryWidget : public UPopupWidgetBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Inventory|Loot")
    void SetLootTargetInventory(UInventoryComponent* Inventory);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeOnPopupOpened() override;
    virtual void NativeOnPopupClosed() override;

private:
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UInventoryGridWidget> PlayerGrid;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UInventoryGridWidget> TargetGrid;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UButton> CloseButton;

    UFUNCTION()
    void HandleCloseClicked();

    UFUNCTION()
    void HandleLootTargetEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

    void DisconnectGrids();
    TWeakObjectPtr<UInventoryComponent> LootTargetInventory;
    bool bPopupOpen = false;
};
