// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"
#include "ItemInstanceData.h"

namespace
{
	FIntPoint GetOccupiedGridSize(const FItemInstanceData& Item)
	{
		return Item.bIsRotated ? FIntPoint(Item.GridSize.Y, Item.GridSize.X) : Item.GridSize;
	}

	bool FitsInventoryBounds(FIntPoint Position, FIntPoint Size, FIntPoint Bounds)
	{
		return Size.X > 0 && Size.Y > 0 && Size.X <= Bounds.X && Size.Y <= Bounds.Y
			&& Position.X >= 0 && Position.Y >= 0
			&& Position.X <= Bounds.X - Size.X && Position.Y <= Bounds.Y - Size.Y;
	}
}

// Sets default values
UInventoryComponent::UInventoryComponent()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryComponentTick.bCanEverTick = false;

}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

bool UInventoryComponent::CanPlaceItem(const FItemInstanceData& Item, FIntPoint TargetPosition) const
{
	const FIntPoint Size = GetOccupiedGridSize(Item);
	if (!FitsInventoryBounds(TargetPosition, Size, InventorySize))
		return false;

	const FIntPoint End = TargetPosition + Size;
	for (const FItemInstanceData& Existing : Items)
	{
		// A move may overlap the item's own previous cells.
		if (Item.InstanceId.IsValid() && Existing.InstanceId == Item.InstanceId)
			continue;

		const FIntPoint Start = Existing.GridPosition;
		const FIntPoint ExistingSize = GetOccupiedGridSize(Existing);
		if (!FitsInventoryBounds(Start, ExistingSize, InventorySize))
			return false;

		// End coordinates are exclusive, so touching edges are allowed.
		const FIntPoint ExistingEnd = Start + ExistingSize;
		if (TargetPosition.X < ExistingEnd.X && Start.X < End.X
			&& TargetPosition.Y < ExistingEnd.Y && Start.Y < End.Y)
			return false;
	}
	return true;
}

bool UInventoryComponent::FindAvailablePosition(const FItemInstanceData& Item, FIntPoint& OutPosition) const
{
	const FIntPoint Size = GetOccupiedGridSize(Item);
	if (!FitsInventoryBounds(FIntPoint(0, 0), Size, InventorySize))
		return false;

	const FIntPoint LastStart = InventorySize - Size;
	for (int32 Y = 0; Y <= LastStart.Y; ++Y)
	{
		for (int32 X = 0; X <= LastStart.X; ++X)
		{
			const FIntPoint Candidate(X, Y);
			if (CanPlaceItem(Item, Candidate))
			{
				OutPosition = Candidate;
				return true;
			}
		}
	}
	return false;
}

bool UInventoryComponent::TryAddItem(const FItemInstanceData& Item)
{
	if (Item.Quantity <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item quantity is zero or less. Can't add Item!"));
		return false;
	}	

	if (Item.DefinitionId == NAME_None)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item DefinitionId is None. Can't add Item!"));
		return false;
	}

	// TODO : 아이템 검증 로직 추가	-> 서버쪽으로 이전 예정
	FItemInstanceData NewItem = Item;
	if (!NewItem.InstanceId.IsValid())
		NewItem.InstanceId = FGuid::NewGuid();

	if (Items.ContainsByPredicate([&NewItem](const FItemInstanceData& Existing)
		{ 
			return Existing.InstanceId == NewItem.InstanceId; 
		}))
		return false;

	if (!CanPlaceItem(NewItem, NewItem.GridPosition)
		&& !FindAvailablePosition(NewItem, NewItem.GridPosition))
		return false;

	Items.Add(NewItem);
	OnChangeItem.Broadcast();
	return true;
}

bool UInventoryComponent::TryMoveItem(const FGuid& InstanceId, FIntPoint TargetPosition)
{
	if (!InstanceId.IsValid())
		return false;

	FItemInstanceData* Item = Items.FindByPredicate([&InstanceId](const FItemInstanceData& Existing)
	{
		return Existing.InstanceId == InstanceId;
	});
	if (!Item || !CanPlaceItem(*Item, TargetPosition))
		return false;

	if (Item->GridPosition == TargetPosition)
		return true;

	Item->GridPosition = TargetPosition;
	OnChangeItem.Broadcast();
	return true;
}

// todo : 반환 결과 리턴하기 -> 로직 성공했는 지 아닌 지
void UInventoryComponent::TryUseItem(const FItemInstanceData& Item)
{
	if (Item.Quantity <= 0) 
	{
		UE_LOG(LogTemp, Warning, TEXT("Item quantity is zero or less. Can't use Item!"));
		return;
	}

	if (Item.DefinitionId == NAME_None)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item DefinitionId is None. Can't use Item!"));
		return;
	}
		
	bool result = false;

	// TODO : 아이템 검증 로직 추가 -> 서버쪽으로 이전 예정
	for (FItemInstanceData& ItemInstance : Items)
	{
		if (ItemInstance.DefinitionId == Item.DefinitionId && ItemInstance.InstanceId == Item.InstanceId)
		{
			if (ItemInstance.Quantity >= Item.Quantity)
			{
				ItemInstance.Quantity -= Item.Quantity;
				if (ItemInstance.Quantity <= 0)
				{
					Items.Remove(ItemInstance);
				}
				result = true;
			}
			break;
		}
	}

	if (result) 
	{
		OnChangeItem.Broadcast();
	}
}

// todo : 반환 결과 리턴하기 -> 로직 성공했는 지 아닌 지
void UInventoryComponent::TryRemoveItem(const FItemInstanceData& Item)
{	
	if (Item.DefinitionId == NAME_None)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item DefinitionId is None. Can't remove Item!"));
		return;
	}

	// TODO : 아이템 검증 로직 추가 -> 서버쪽으로 이전 예정
	if (Items.Remove(Item))
	{
		OnChangeItem.Broadcast();
	}
}

