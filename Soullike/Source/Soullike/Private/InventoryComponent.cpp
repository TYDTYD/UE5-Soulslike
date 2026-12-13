// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"
#include "ItemInstanceData.h"
#include "InventoryGridLayout.h"
#include "GameFramework/Pawn.h"
#include "LootContainerActor.h"
#include "SoullikePlayerController.h"

namespace
{
	bool HasLootAccess(const UInventoryComponent* PlayerInventory, const UInventoryComponent* ContainerInventory)
	{
		const APawn* Pawn = Cast<APawn>(PlayerInventory->GetOwner());
		const ALootContainerActor* Container = Cast<ALootContainerActor>(ContainerInventory->GetOwner());
		if (!IsValid(Pawn) || !IsValid(Container) || Container->InventoryComponent.Get() != ContainerInventory
			|| Pawn->FindComponentByClass<UInventoryComponent>() != PlayerInventory)
			return false;

		const ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(Pawn->GetController());
		return IsValid(PC) && PC->GetPawn() == Pawn && Container->IsLootingBy(PC) && Container->IsWithinReach(Pawn);
	}

	bool IsValidInventoryEntry(const UInventoryComponent* Inventory, const FItemInstanceData& Item)
	{
		if (Item.DefinitionId.IsNone() || Item.Quantity <= 0)
			return false;

		const FItemDefinitionData* Row = USoullikeGameInstance::FindItemDefinition(Inventory, Item.DefinitionId);
		if (!Row)
		{
			UE_LOG(LogTemp, Warning, TEXT("Missing item definition: %s"), *Item.DefinitionId.ToString());
			return false;
		}
		return Row->SupportsInstance(Item.Quantity);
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
	InitializeItems();
	Super::BeginPlay();
}

void UInventoryComponent::InitializeItems()
{
	UnplacedInitialItems.Reset();
	if (InventorySize.X <= 0 || InventorySize.Y <= 0 || InventorySize.X > MAX_int32 / InventorySize.Y)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: invalid InventorySize (%d, %d). Inventory disabled."),
			*GetPathName(), InventorySize.X, InventorySize.Y);
		InventorySize = FIntPoint::ZeroValue;
		UnplacedInitialItems = MoveTemp(Items);
		OnChangeItem.Broadcast();
		return;
	}

	TArray<FItemInstanceData> InitialItems = MoveTemp(Items);
	Items.Reserve(InitialItems.Num());
	TArray<int32> Pending;

	// Reserve explicit positions first. Earlier entries win conflicts.
	for (int32 Index = 0; Index < InitialItems.Num(); ++Index)
	{
		FItemInstanceData& Item = InitialItems[Index];
		if (!IsValidInventoryEntry(this, Item))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: invalid Items[%d] (definition=%s, quantity=%d)."),
				*GetPathName(), Index, *Item.DefinitionId.ToString(), Item.Quantity);
			UnplacedInitialItems.Add(Item);
			continue;
		}

		// Blueprint defaults can be shared by many containers. Saved items need a separate restore path.
		Item.InstanceId = FGuid::NewGuid();

		if (CanPlaceItem(Item, Item.GridPosition))
			Items.Add(Item);
		else
			Pending.Add(Index);
	}

	for (int32 Index : Pending)
	{
		FItemInstanceData& Item = InitialItems[Index];
		if (FindAvailablePosition(Item, Item.GridPosition))
			Items.Add(Item);
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: no space for Items[%d] (%s)."),
				*GetPathName(), Index, *Item.DefinitionId.ToString());
			UnplacedInitialItems.Add(Item);
		}
	}

	if (!InitialItems.IsEmpty())
		OnChangeItem.Broadcast();
}

bool UInventoryComponent::CanPlaceItem(const FItemInstanceData& Item, FIntPoint TargetPosition) const
{
	const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(this, Item);
	if (!InventoryGrid::FitsInventoryBounds(TargetPosition, Size, InventorySize))
		return false;

	const FIntPoint End = TargetPosition + Size;
	for (const FItemInstanceData& Existing : Items)
	{
		// A move may overlap the item's own previous cells.
		if (Item.InstanceId.IsValid() && Existing.InstanceId == Item.InstanceId)
			continue;

		const FIntPoint Start = Existing.GridPosition;
		const FIntPoint ExistingSize = InventoryGrid::GetOccupiedGridSize(this, Existing);
		if (!InventoryGrid::FitsInventoryBounds(Start, ExistingSize, InventorySize))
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
	const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(this, Item);
	if (!InventoryGrid::FitsInventoryBounds(FIntPoint(0, 0), Size, InventorySize))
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
	if (!IsValidInventoryEntry(this, Item))
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot add %s (quantity=%d)."), *Item.DefinitionId.ToString(), Item.Quantity);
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

int32 UInventoryComponent::FindUniqueItemIndex(const FGuid& InstanceId) const
{
	if (!InstanceId.IsValid())
		return INDEX_NONE;

	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		if (Items[Index].InstanceId != InstanceId)
			continue;
		if (Found != INDEX_NONE)
			return INDEX_NONE;
		Found = Index;
	}
	return Found;
}

const FItemInstanceData* UInventoryComponent::FindItemAtPosition(FIntPoint Cell) const
{
	if (!InventoryGrid::FitsInventoryBounds(Cell, FIntPoint(1, 1), InventorySize))
		return nullptr;

	for (const FItemInstanceData& Item : Items)
	{
		const FIntPoint Size = InventoryGrid::GetOccupiedGridSize(this, Item);
		const FIntPoint Start = Item.GridPosition;
		if (InventoryGrid::FitsInventoryBounds(Start, Size, InventorySize)
			&& Cell.X >= Start.X && Cell.X < Start.X + Size.X
			&& Cell.Y >= Start.Y && Cell.Y < Start.Y + Size.Y)
			return &Item;
	}
	return nullptr;
}

int32 UInventoryComponent::FindDropSource(const FGuid& InstanceId, const UInventoryComponent* TargetInventory) const
{
	if (!IsValid(TargetInventory))
		return INDEX_NONE;

	if (TargetInventory != this)
	{
		if (!HasLootAccess(this, TargetInventory) && !HasLootAccess(TargetInventory, this))
			return INDEX_NONE;

		// CanPlaceItem skips the moving item's ID. Never skip a different inventory's item.
		if (TargetInventory->Items.ContainsByPredicate([&InstanceId](const FItemInstanceData& Other)
			{ return Other.InstanceId == InstanceId; }))
			return INDEX_NONE;
	}

	const int32 Index = FindUniqueItemIndex(InstanceId);
	if (Index == INDEX_NONE || !IsValidInventoryEntry(this, Items[Index]))
		return INDEX_NONE;
	return CanPlaceItem(Items[Index], Items[Index].GridPosition) ? Index : INDEX_NONE;
}

int32 UInventoryComponent::GetMergeQuantity(const FItemInstanceData& Source, const FItemInstanceData& Target) const
{
	if (!Source.InstanceId.IsValid() || !Target.InstanceId.IsValid() || Source.InstanceId == Target.InstanceId
		|| Source.DefinitionId != Target.DefinitionId)
		return 0;

	const FItemDefinitionData* Row = USoullikeGameInstance::FindItemDefinition(this, Source.DefinitionId);
	if (!Row || !Row->bStackable || !Row->SupportsInstance(Source.Quantity) || !Row->SupportsInstance(Target.Quantity))
		return 0;
	return FMath::Min(Source.Quantity, Row->MaxStackSize - Target.Quantity);
}

bool UInventoryComponent::CanStackItems(const FItemInstanceData& Source, const FItemInstanceData& Target) const
{
	return GetMergeQuantity(Source, Target) > 0;
}

EInventoryDropAction UInventoryComponent::EvaluateDrop(const FGuid& InstanceId, const UInventoryComponent* TargetInventory,
	FIntPoint CursorCell, FIntPoint TargetPosition) const
{
	const int32 Index = FindDropSource(InstanceId, TargetInventory);
	if (Index == INDEX_NONE || !InventoryGrid::FitsInventoryBounds(CursorCell, FIntPoint(1, 1), TargetInventory->InventorySize))
		return EInventoryDropAction::Invalid;

	const FItemInstanceData& Source = Items[Index];
	const FItemInstanceData* Target = TargetInventory->FindItemAtPosition(CursorCell);
	if (Target && Target != &Source)
	{
		// A merge consumes no new cells, even if the dragged footprint would cross an edge.
		return CanStackItems(Source, *Target) && TargetInventory->FindUniqueItemIndex(Target->InstanceId) != INDEX_NONE
			&& TargetInventory->CanPlaceItem(*Target, Target->GridPosition)
			? EInventoryDropAction::MergeStack : EInventoryDropAction::Invalid;
	}

	if (!TargetInventory->CanPlaceItem(Source, TargetPosition))
		return EInventoryDropAction::Invalid;
	return TargetInventory == this ? EInventoryDropAction::Move : EInventoryDropAction::Transfer;
}

void UInventoryComponent::NotifyInventoryChanges(UInventoryComponent* TargetInventory)
{
	// Both arrays are already committed before callbacks can refresh widgets.
	OnChangeItem.Broadcast();
	if (TargetInventory != this && IsValid(TargetInventory))
		TargetInventory->OnChangeItem.Broadcast();
}

bool UInventoryComponent::TryMergeStack(const FGuid& InstanceId, UInventoryComponent* TargetInventory, const FGuid& TargetId)
{
	const int32 SourceIndex = FindDropSource(InstanceId, TargetInventory);
	if (SourceIndex == INDEX_NONE)
		return false;
	const int32 TargetIndex = TargetInventory->FindUniqueItemIndex(TargetId);
	if (TargetIndex == INDEX_NONE)
		return false;

	FItemInstanceData& Source = Items[SourceIndex];
	FItemInstanceData& Target = TargetInventory->Items[TargetIndex];
	const int32 Amount = GetMergeQuantity(Source, Target);
	if (Amount <= 0 || !TargetInventory->CanPlaceItem(Target, Target.GridPosition))
		return false;

	Target.Quantity += Amount;
	Source.Quantity -= Amount;
	if (Source.Quantity == 0)
		Items.RemoveAt(SourceIndex);

	NotifyInventoryChanges(TargetInventory);
	return true;
}

int32 UInventoryComponent::FindTransferSource(const FGuid& InstanceId, const UInventoryComponent* TargetInventory,
	FIntPoint TargetPosition) const
{
	if (TargetInventory == this)
		return INDEX_NONE;
	const int32 Index = FindDropSource(InstanceId, TargetInventory);
	return Index != INDEX_NONE && TargetInventory->CanPlaceItem(Items[Index], TargetPosition) ? Index : INDEX_NONE;
}

bool UInventoryComponent::CanTransferItem(const FGuid& InstanceId, const UInventoryComponent* TargetInventory,
	FIntPoint TargetPosition) const
{
	return FindTransferSource(InstanceId, TargetInventory, TargetPosition) != INDEX_NONE;
}

bool UInventoryComponent::TryTransferItem(const FGuid& InstanceId, UInventoryComponent* TargetInventory,
	FIntPoint TargetPosition)
{
	const int32 Index = FindTransferSource(InstanceId, TargetInventory, TargetPosition);
	if (Index == INDEX_NONE)
		return false;

	FItemInstanceData Transferred = Items[Index];
	Transferred.GridPosition = TargetPosition;
	TargetInventory->Items.Add(Transferred);
	Items.RemoveAt(Index);
	NotifyInventoryChanges(TargetInventory);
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

