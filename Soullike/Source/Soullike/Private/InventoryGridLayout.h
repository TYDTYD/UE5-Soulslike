#pragma once

#include "ItemInstanceData.h"

namespace InventoryGrid
{
	inline FIntPoint GetOccupiedGridSize(const FItemInstanceData& Item)
	{
		return Item.bIsRotated ? FIntPoint(Item.GridSize.Y, Item.GridSize.X) : Item.GridSize;
	}

	inline bool FitsInventoryBounds(FIntPoint Position, FIntPoint Size, FIntPoint Bounds)
	{
		return Size.X > 0 && Size.Y > 0 && Size.X <= Bounds.X && Size.Y <= Bounds.Y
			&& Position.X >= 0 && Position.Y >= 0
			&& Position.X <= Bounds.X - Size.X && Position.Y <= Bounds.Y - Size.Y;
	}
}
