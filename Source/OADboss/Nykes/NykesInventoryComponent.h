// Nykes Invasion - Diablo-style grid backpack.
// Every item has a width and height in cells and must fit. Row 0 is the belt (keys 1-9).
// Potions fill from the top (into the belt); bigger loot fills from the bottom up, as in the prototype.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NykesInventoryComponent.generated.h"

UENUM(BlueprintType)
enum class ENykesItemKind : uint8
{
	Potion,
	Treasure,
	Gear,
	Weapon,
	Card,
	Quest
};

/** One item sitting in the backpack grid. */
USTRUCT(BlueprintType)
struct FNykesItemInstance
{
	GENERATED_BODY()

	/** Row name in the item / gear / weapon DataTable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ENykesItemKind Kind = ENykesItemKind::Treasure;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) int32 Width = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) int32 Height = 1;
	/** Top-left cell. Set by the component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FIntPoint Cell = FIntPoint::ZeroValue;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StackCount = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MaxStack = 1;
	/** Unique id so the UI can track an item while it is dragged. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FGuid InstanceId;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNykesInventoryChanged);

UCLASS(ClassGroup = (Nykes), meta = (BlueprintSpawnableComponent))
class OADBOSS_API UNykesInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNykesInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Grid width in cells. The design doc asks for a 6 x 9 backpack (6 tall, 9 wide); the top row is the belt. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	int32 Columns = 9;

	/** Base grid height. Backpack gear with the Pack Mule perk adds rows through SetExtraRows. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	int32 BaseRows = 6;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FNykesInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetRows() const { return BaseRows + ExtraRows; }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<FNykesItemInstance> GetItems() const { return Items; }

	/** True if Item fits with its top-left at Cell. IgnoreId lets an item be tested against its own old spot while moving. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool CanPlaceAt(const FNykesItemInstance& Item, FIntPoint Cell, FGuid IgnoreId) const;

	/** Stacks onto a matching item or finds the first free spot. Returns false if the backpack is full. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool TryAddItem(FNykesItemInstance Item);

	/** Moves an item to a new top-left cell if it fits there. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveItem(FGuid InstanceId, FIntPoint NewCell);

	/** Removes an item and returns it (for dropping or equipping). */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(FGuid InstanceId, FNykesItemInstance& OutItem);

	/** The item covering a cell, if any. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool GetItemAtCell(FIntPoint Cell, FNykesItemInstance& OutItem) const;

	/** The item in belt slot 0-8 (row 0). Use it from the 1-9 key bindings. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool GetBeltItem(int32 SlotIndex, FNykesItemInstance& OutItem) const;

	/** Uses one charge of a stackable belt item; removes it when the stack runs out. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ConsumeBeltItem(int32 SlotIndex, FNykesItemInstance& OutUsed);

	/** Called when backpack gear is equipped or removed. Fails if it would cut off an occupied row. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool SetExtraRows(int32 NewExtraRows);

	/** The design doc's death rule: everything on your person is lost. Returns what was dropped. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FNykesItemInstance> DropEverything();

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Items)
	TArray<FNykesItemInstance> Items;

	UPROPERTY(Replicated)
	int32 ExtraRows = 0;

	UFUNCTION()
	void OnRep_Items();

private:
	bool IsCellFree(FIntPoint Cell, const FGuid& IgnoreId) const;
	void Changed();
};
