#pragma once

#include "CoreMinimal.h"
#include "PopupWidgetBase.h"
#include "InventoryWidget.generated.h"

class UCanvasPanel;
class UButton;
class UInventoryComponent;

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInventoryWidget : public UPopupWidgetBase
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Inventory")
    void RefreshInventory();

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeOnPopupOpened() override;
    virtual void NativeOnPopupClosed() override;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCanvasPanel> BagGrid;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UButton> CloseButton;

private:
    UFUNCTION()
    void HandleCloseClicked();
    void DisconnectInventory();
    UPROPERTY(Transient)
    TObjectPtr<UInventoryComponent> ObservedInventory;
};
