#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ItemDefinitionData.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EInventoryItemType : uint8
{
    Unspecified, General, Weapon, Consumable
};

/** Row name is the DefinitionId stored on each item instance. */
USTRUCT(BlueprintType)
struct SOULLIKE_API FItemDefinitionData : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
    FText ItemName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
    EInventoryItemType ItemType = EInventoryItemType::Unspecified;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item", meta=(MultiLine="true"))
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
    TSoftObjectPtr<UTexture2D> ItemIcon;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
    FIntPoint GridSize = FIntPoint(1, 1);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
    bool bStackable = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item", meta=(EditCondition="bStackable", ClampMin="1"))
    int32 MaxStackSize = 1;

    // Rows serialized before ItemType was introduced do not carry the new field.
    EInventoryItemType ResolveType(FName DefinitionId) const
    {
        if (ItemType != EInventoryItemType::Unspecified)
            return ItemType;
        if (DefinitionId == TEXT("Bandage") || DefinitionId == TEXT("Water"))
            return EInventoryItemType::Consumable;
        if (DefinitionId == TEXT("BaseballBat") || DefinitionId == TEXT("Axe"))
            return EInventoryItemType::Weapon;
        return EInventoryItemType::General;
    }

    bool SupportsInstance(int32 Quantity) const
    {
        return GridSize.X > 0 && GridSize.Y > 0 &&
            Quantity > 0 && Quantity <= (bStackable ? MaxStackSize : 1);
    }
};

