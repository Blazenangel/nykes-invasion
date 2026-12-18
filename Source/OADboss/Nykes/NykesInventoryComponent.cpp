#include "NykesInventoryComponent.h"
#include "Net/UnrealNetwork.h"

UNykesInventoryComponent::UNykesInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UNykesInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Only the owning player needs to see their own backpack.
	DOREPLIFETIME_CONDITION(UNykesInventoryComponent, Items, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UNykesInventoryComponent, ExtraRows, COND_OwnerOnly);
}

bool UNykesInventoryComponent::IsCellFree(FIntPoint Cell, const FGuid& IgnoreId) const
{
	for (const FNykesItemInstance& It : Items)
	{
		if (IgnoreId.IsValid() && It.InstanceId == IgnoreId)
		{
			continue;
		}
		if (Cell.X >= It.Cell.X && Cell.X < It.Cell.X + It.Width &&
			Cell.Y >= It.Cell.Y && Cell.Y < It.Cell.Y + It.Height)
		{
			return false;
		}
	}
	return true;
}

bool UNykesInventoryComponent::CanPlaceAt(const FNykesItemInstance& Item, FIntPoint Cell, FGuid IgnoreId) const
{
	if (Cell.X < 0 || Cell.Y < 0 || Cell.X + Item.Width > Columns || Cell.Y + Item.Height > GetRows())
	{
		return false;
	}
	for (int32 Y = 0; Y < Item.Height; ++Y)
	{
		for (int32 X = 0; X < Item.Width; ++X)
		{
			if (!IsCellFree(FIntPoint(Cell.X + X, Cell.Y + Y), IgnoreId))
			{
				return false;
			}
		}
	}
	return true;
}

bool UNykesInventoryComponent::TryAddItem(FNykesItemInstance Item)
{
	// 1) Stack onto an existing matching item.
	if (Item.MaxStack > 1)
	{
		for (FNykesItemInstance& It : Items)
		{
			if (It.ItemId == Item.ItemId && It.StackCount < It.MaxStack)
			{
				const int32 Space = It.MaxStack - It.StackCount;
				const int32 Moved = FMath::Min(Space, Item.StackCount);
				It.StackCount += Moved;
				Item.StackCount -= Moved;
				if (Item.StackCount <= 0)
				{
					Changed();
					return true;
				}
			}
		}
	}

	// 2) Find a free spot. Potions go top-down (into the belt); everything else bottom-up.
	if (!Item.InstanceId.IsValid())
	{
		Item.InstanceId = FGuid::NewGuid();
	}
	const bool bTopDown = Item.Kind == ENykesItemKind::Potion;
	const int32 Rows = GetRows();
	for (int32 i = 0; i < Rows; ++i)
	{
		const int32 Y = bTopDown ? i : Rows - 1 - i;
		for (int32 X = 0; X < Columns; ++X)
		{
			if (CanPlaceAt(Item, FIntPoint(X, Y), FGuid()))
			{
				Item.Cell = FIntPoint(X, Y);
				Items.Add(Item);
				Changed();
				return true;
			}
		}
	}
	return false; // Backpack full: the UI should tell the player to rearrange.
}

bool UNykesInventoryComponent::MoveItem(FGuid InstanceId, FIntPoint NewCell)
{
	FNykesItemInstance* Found = Items.FindByPredicate([&](const FNykesItemInstance& It) { return It.InstanceId == InstanceId; });
	if (!Found || !CanPlaceAt(*Found, NewCell, InstanceId))
	{
		return false;
	}
	Found->Cell = NewCell;
	Changed();
	return true;
}

bool UNykesInventoryComponent::RemoveItem(FGuid InstanceId, FNykesItemInstance& OutItem)
{
	const int32 Index = Items.IndexOfByPredicate([&](const FNykesItemInstance& It) { return It.InstanceId == InstanceId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutItem = Items[Index];
	Items.RemoveAt(Index);
	Changed();
	return true;
}

bool UNykesInventoryComponent::GetItemAtCell(FIntPoint Cell, FNykesItemInstance& OutItem) const
{
	for (const FNykesItemInstance& It : Items)
	{
		if (Cell.X >= It.Cell.X && Cell.X < It.Cell.X + It.Width &&
			Cell.Y >= It.Cell.Y && Cell.Y < It.Cell.Y + It.Height)
		{
			OutItem = It;
			return true;
		}
	}
	return false;
}

bool UNykesInventoryComponent::GetBeltItem(int32 SlotIndex, FNykesItemInstance& OutItem) const
{
	if (SlotIndex < 0 || SlotIndex >= Columns)
	{
		return false;
	}
	return GetItemAtCell(FIntPoint(SlotIndex, 0), OutItem);
}

bool UNykesInventoryComponent::ConsumeBeltItem(int32 SlotIndex, FNykesItemInstance& OutUsed)
{
	FNykesItemInstance BeltItem;
	if (!GetBeltItem(SlotIndex, BeltItem) || BeltItem.Kind != ENykesItemKind::Potion)
	{
		return false;
	}
	FNykesItemInstance* Found = Items.FindByPredicate([&](const FNykesItemInstance& It) { return It.InstanceId == BeltItem.InstanceId; });
	OutUsed = *Found;
	Found->StackCount -= 1;
	if (Found->StackCount <= 0)
	{
		Items.RemoveAll([&](const FNykesItemInstance& It) { return It.InstanceId == BeltItem.InstanceId; });
	}
	Changed();
	return true;
}

bool UNykesInventoryComponent::SetExtraRows(int32 NewExtraRows)
{
	NewExtraRows = FMath::Max(0, NewExtraRows);
	const int32 NewRows = BaseRows + NewExtraRows;
	for (const FNykesItemInstance& It : Items)
	{
		if (It.Cell.Y + It.Height > NewRows)
		{
			return false; // Empty the bottom row first.
		}
	}
	ExtraRows = NewExtraRows;
	Changed();
	return true;
}

TArray<FNykesItemInstance> UNykesInventoryComponent::DropEverything()
{
	TArray<FNykesItemInstance> Dropped = MoveTemp(Items);
	Items.Reset();
	Changed();
	return Dropped;
}

void UNykesInventoryComponent::OnRep_Items()
{
	OnInventoryChanged.Broadcast();
}

void UNykesInventoryComponent::Changed()
{
	OnInventoryChanged.Broadcast();
}
