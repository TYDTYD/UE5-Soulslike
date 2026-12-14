#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "ItemInstanceData.h"
#include "InventoryDragDropOperation.generated.h"

class UInventoryComponent;
class UInventoryGridWidget;

/** Context for a single drag. The source inventory owns the actual item. */
UCLASS()
class SOULLIKE_API UInventoryDragDropOperation : public UDragDropOperation
{
    GENERATED_BODY()

public:
    bool InitializeDrag(UInventoryGridWidget* InSourceGrid, const FGuid& InInstanceId, FIntPoint InGrabOffset);

    /** Revalidate the source before previewing or committing a drop. */
    UFUNCTION(BlueprintPure, Category="Inventory|Drag")
    bool TryGetSourceItem(FItemInstanceData& OutItem) const;

    UFUNCTION(BlueprintPure, Category="Inventory|Drag")
    UInventoryComponent* GetSourceInventory() const;

    UFUNCTION(BlueprintPure, Category="Inventory|Drag")
    UInventoryGridWidget* GetSourceGrid() const;

    UPROPERTY(BlueprintReadOnly, Category="Inventory|Drag")
    FGuid InstanceId;

    UPROPERTY(BlueprintReadOnly, Category="Inventory|Drag")
    FIntPoint OriginalPosition = FIntPoint(-1, -1);

    /** Zero-based cell inside the oriented item, relative to its top-left corner. */
    UPROPERTY(BlueprintReadOnly, Category="Inventory|Drag")
    FIntPoint GrabOffset = FIntPoint::ZeroValue;

    UPROPERTY(BlueprintReadOnly, Category="Inventory|Drag")
    bool bIsRotated = false;

private:
    TWeakObjectPtr<UInventoryComponent> SourceInventory;
    TWeakObjectPtr<UInventoryGridWidget> SourceGrid;
    FIntPoint OriginalSize = FIntPoint::ZeroValue;
    EInventoryArea OriginalArea = EInventoryArea::Grid;
    int32 OriginalSlot = INDEX_NONE;
    int32 OriginalQuantity = 0;
    FName OriginalDefinitionId = NAME_None;
};

