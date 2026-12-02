#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemInstanceData.h"
#include "InventoryItemWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UInventoryItemWidget;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventorySlotSelected, UInventoryItemWidget*, SelectedSlot);

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInventoryItemWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Inventory")
    void SetItemData(const FItemInstanceData& InItemData);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void ClearItemData();

    UPROPERTY(BlueprintAssignable, Category="Inventory")
    FInventorySlotSelected OnSlotSelected;

    UPROPERTY(BlueprintReadOnly, Category="Inventory")
    FItemInstanceData DisplayedItem;

    UPROPERTY(BlueprintReadOnly, Category="Inventory")
    bool bHasItem = false;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UButton> ItemButton;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> ItemNameText;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UTextBlock> QuantityText;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UImage> ItemIcon;

private:
    void UpdatePresentation();
    UFUNCTION()
    void HandleClicked();
};
