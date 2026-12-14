// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemInstanceData.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnChangeItem);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuickItemUsed, FName, DefinitionId);

UENUM(BlueprintType)
enum class EInventoryDropAction : uint8
{
	Invalid,
	Move,
	Transfer,
	MergeStack
};

UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class SOULLIKE_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	UInventoryComponent();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<FItemInstanceData> Items;
	
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	FIntPoint InventorySize = FIntPoint(8, 4);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnChangeItem OnChangeItem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory|Slots", meta=(ClampMin="1", ClampMax="12"))
	int32 QuickSlotCount = 4;

	UPROPERTY(BlueprintReadOnly, Category="Inventory|Slots")
	int32 ActiveWeaponSlotIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category="Inventory|Slots")
	int32 SelectedQuickSlotIndex = INDEX_NONE;

	UPROPERTY(BlueprintAssignable, Category="Inventory|Slots")
	FOnChangeItem OnSlotSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category="Inventory|Slots")
	FOnQuickItemUsed OnQuickItemUsed;

	const FItemInstanceData* FindSlot(EInventoryArea Area, int32 Index) const;
	bool SelectSlot(EInventoryArea Area, int32 Index);
	void UseQuickSlot();
	EInventoryDropAction EvaluateSlotDrop(const FGuid& Id, const UInventoryComponent* Target,
		EInventoryArea Area, int32 Index) const;
	bool DropIntoSlot(const FGuid& Id, UInventoryComponent* Target, EInventoryArea Area, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool TryAddItem(const FItemInstanceData& Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void TryUseItem(const FItemInstanceData& Item);
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void TryRemoveItem(const FItemInstanceData& Item);

	bool CanPlaceItem(const FItemInstanceData& Item, FIntPoint TargetPosition) const;

	bool FindAvailablePosition(const FItemInstanceData& Item, FIntPoint& OutPosition) const;

	bool TryMoveItem(const FGuid& InstanceId, FIntPoint TargetPosition);

	// Borrowed result. Keep the ID, not the pointer, across inventory changes.
	const FItemInstanceData* FindItemAtPosition(FIntPoint Cell) const;
	bool CanStackItems(const FItemInstanceData& Source, const FItemInstanceData& Target) const;

	// CursorCell selects an existing stack. TargetPosition is the proposed top-left cell.
	EInventoryDropAction EvaluateDrop(const FGuid& InstanceId, const UInventoryComponent* TargetInventory,
		FIntPoint CursorCell, FIntPoint TargetPosition) const;
	bool TryMergeStack(const FGuid& InstanceId, UInventoryComponent* TargetInventory, const FGuid& TargetId);
	bool CanTransferItem(const FGuid& InstanceId, const UInventoryComponent* TargetInventory, FIntPoint TargetPosition) const;
	bool TryTransferItem(const FGuid& InstanceId, UInventoryComponent* TargetInventory, FIntPoint TargetPosition);

private:
	bool AcceptsSlot(const FItemInstanceData& Item, EInventoryArea Area, int32 Index) const;
	void ItemsChanged();
	int32 FindUniqueItemIndex(const FGuid& InstanceId) const;
	int32 FindDropSource(const FGuid& InstanceId, const UInventoryComponent* TargetInventory) const;
	int32 FindTransferSource(const FGuid& InstanceId, const UInventoryComponent* TargetInventory, FIntPoint TargetPosition) const;
	int32 GetMergeQuantity(const FItemInstanceData& Source, const FItemInstanceData& Target) const;
	void NotifyInventoryChanges(UInventoryComponent* TargetInventory);
	void InitializeItems();

	// Keep invalid or overflowing entries inspectable without blocking placement.
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Inventory")
	TArray<FItemInstanceData> UnplacedInitialItems;
};

