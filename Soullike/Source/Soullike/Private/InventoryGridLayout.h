#pragma once

#include "ItemInstanceData.h"
#include "SoullikeGameInstance.h"

namespace InventoryGrid
{
	inline FIntPoint GetOccupiedGridSize(const UObject* Context, const FItemInstanceData& Item)
	{
		const FItemDefinitionData* Row = USoullikeGameInstance::FindItemDefinition(Context, Item.DefinitionId);
		const FIntPoint Size = Row ? Row->GridSize : FIntPoint::ZeroValue;
		return Item.bIsRotated ? FIntPoint(Size.Y, Size.X) : Size;
	}

	inline bool FitsInventoryBounds(FIntPoint Position, FIntPoint Size, FIntPoint Bounds)
	{
		return Size.X > 0 && Size.Y > 0 && Size.X <= Bounds.X && Size.Y <= Bounds.Y
			&& Position.X >= 0 && Position.Y >= 0
			&& Position.X <= Bounds.X - Size.X && Position.Y <= Bounds.Y - Size.Y;
	}
}
