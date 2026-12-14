#pragma once

#include "CoreMinimal.h"
#include "ItemInstanceData.generated.h"

UENUM(BlueprintType)
enum class EInventoryArea : uint8
{
    Grid, Weapon, Quick
};

USTRUCT(BlueprintType)
struct SOULLIKE_API FItemInstanceData
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
    FGuid InstanceId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    FName DefinitionId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    int32 Quantity = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    bool bIsRotated = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
    EInventoryArea Area = EInventoryArea::Grid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
    int32 SlotIndex = INDEX_NONE;

    void PlaceInGrid(FIntPoint Position)
    {
        Area = EInventoryArea::Grid;
        SlotIndex = INDEX_NONE;
        GridPosition = Position;
    }

    /** Top-left occupied cell (zero-based column, row). (-1, -1) means unplaced. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
    FIntPoint GridPosition = FIntPoint(-1, -1);

    bool operator==(const FItemInstanceData& Other) const
	{
		return InstanceId == Other.InstanceId && DefinitionId == Other.DefinitionId;
	}
};

