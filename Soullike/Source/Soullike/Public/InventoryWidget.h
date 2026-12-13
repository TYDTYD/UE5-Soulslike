#pragma once

#include "CoreMinimal.h"
#include "PopupWidgetBase.h"
#include "InventoryWidget.generated.h"

class UButton;
class UInventoryGridWidget;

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
    TObjectPtr<UButton> CloseButton;

private:
    UFUNCTION()
    void HandleCloseClicked();

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UInventoryGridWidget> PlayerGrid;
};
