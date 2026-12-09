// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "PTItemDragOperation.generated.h"

/**
 * An item dragged with the mouse out of the bag or the item depot (itens.md §9): where it is dropped decides the
 * request (the depot, the bag, another stack, a quick slot). It carries only what the player sees; the server decides.
 */
UCLASS()
class PTUI_API UPTItemDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	FGuid InstanceId;
	int32 ItemId = 0;
	int32 Count = 0;
	/** Dragged out of the item depot (else the bag or a backpack). */
	bool bFromDepot = false;
};
