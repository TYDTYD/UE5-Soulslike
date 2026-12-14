#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "ItemInstanceData.h"
#include "InventoryGridWidget.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UInventoryComponent;
class UInventoryDragDropOperation;
class UInventoryItemWidget;

UCLASS(Abstract, Blueprintable)
class SOULLIKE_API UInventoryGridWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    static void BindSlotGrids(UUserWidget* Screen, UInventoryComponent* Inventory);
    UInventoryGridWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void SetInventory(UInventoryComponent* Inventory);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void RefreshGrid();

protected:
    virtual void NativePreConstruct() override;
    virtual void NativeDestruct() override;
    virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation) override;
    virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
    virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation) override;

private:
    EInventoryArea Area = EInventoryArea::Grid;
    int32 FirstSlot = 0;
    float SlotWidth = 0.f;
    friend class UInventoryDragDropOperation;
    friend class UInventoryItemWidget;

    bool TryGetCellAtLocalPosition(FVector2D LocalPosition, FIntPoint Bounds, FIntPoint& OutCell) const;
    struct FDropCandidate;
    bool ResolveDrop(const UInventoryDragDropOperation& Drag, FVector2D ScreenPosition,
        FDropCandidate& OutDrop) const;
    void LayoutItemSlot(UCanvasPanelSlot& ItemSlot, FIntPoint Position, FIntPoint Size) const;
    bool UpdatePlacementPreview(UInventoryDragDropOperation* Drag, FVector2D ScreenPosition);
    void ClearPlacementPreview();

    UFUNCTION()
    void HandlePreviewFinished(UDragDropOperation* Operation);

    TWeakObjectPtr<UInventoryDragDropOperation> PreviewDrag;
    FVector2D PreviewScreenPosition = FVector2D::ZeroVector;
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

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UImage> PlacementPreview;

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Preview")
    FLinearColor ValidPlacementColor = FLinearColor(0.06f, 0.95f, 0.28f, 0.85f);

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Preview")
    FLinearColor MergeStackColor = FLinearColor(0.05f, 0.55f, 1.f, 0.85f);

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Preview")
    FLinearColor InvalidPlacementColor = FLinearColor(1.f, 0.05f, 0.04f, 0.85f);

    UPROPERTY(EditDefaultsOnly, Category="Inventory|Layout")
    TSubclassOf<UInventoryItemWidget> ItemWidgetClass;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UInventoryItemWidget>> ItemWidgets;

    UPROPERTY(Transient)
    TObjectPtr<UInventoryComponent> ObservedInventory;
};

