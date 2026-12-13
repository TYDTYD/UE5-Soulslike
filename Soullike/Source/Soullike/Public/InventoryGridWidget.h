#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "InventoryGridWidget.generated.h"

class UCanvasPanel;
class UInventoryComponent;
class UInventoryItemWidget;

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInventoryGridWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UInventoryGridWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void SetInventory(UInventoryComponent* Inventory);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void RefreshGrid();

protected:
    virtual void NativePreConstruct() override;
    virtual void NativeDestruct() override;

private:
    friend class UInventoryDragDropOperation;

    void UpdateSlotLayer(FIntPoint Bounds);
    FIntPoint DisplayedSize = FIntPoint::ZeroValue;

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Layout")
    FSlateBrush SlotBrush;

    UPROPERTY(EditAnywhere, Category="Inventory|Layout", meta=(ClampMin="1"))
    float CellSize = 94.f;

    UPROPERTY(EditAnywhere, Category="Inventory|Layout", meta=(ClampMin="0"))
    float CellGap = 8.f;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCanvasPanel> SlotLayer;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCanvasPanel> ItemLayer;

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Layout")
    TSubclassOf<UInventoryItemWidget> ItemWidgetClass;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UInventoryItemWidget>> ItemWidgets;

    UPROPERTY(Transient)
    TObjectPtr<UInventoryComponent> ObservedInventory;
};
