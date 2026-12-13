#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryGridWidget.generated.h"

class UCanvasPanel;
class UInventoryComponent;
class UInventoryItemWidget;

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInventoryGridWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Inventory")
    void SetInventory(UInventoryComponent* Inventory);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void RefreshGrid();

protected:
    virtual void NativePreConstruct() override;
    virtual void NativeDestruct() override;

private:
    static constexpr int32 Columns = 8;

    UPROPERTY(EditAnywhere, Category="Inventory|Layout", meta=(ClampMin="1", ClampMax="6"))
    int32 GridRows = 4;

    UPROPERTY(EditAnywhere, Category="Inventory|Layout", meta=(ClampMin="1"))
    float CellSize = 94.f;

    UPROPERTY(EditAnywhere, Category="Inventory|Layout", meta=(ClampMin="0"))
    float CellGap = 8.f;

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCanvasPanel> BagGrid;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UInventoryItemWidget>> Cells;

    UPROPERTY(Transient)
    TObjectPtr<UInventoryComponent> ObservedInventory;
};
