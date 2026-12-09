// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PTAttributeLayer.generated.h"

/**
 * Foundation F6: the order in which attribute layers stack (ADR-005). The species base is the attribute's base value;
 * every other layer is a GAS modifier evaluation channel, and channels are evaluated in this order, each on the result
 * of the one before. Designers pick a layer on a UPTGameplayEffect, never a channel.
 */
UENUM(BlueprintType)
enum class EPTAttributeLayer : uint8
{
	/** Shiny, Leader, Shadow captain: stronger versions of a species. */
	Variant,
	/** Creatures have no level of their own; their power scales with the trainer level. */
	TrainerLevel,
	/** Rolled when a creature is captured. */
	Potential,
	/** Upgrades applied to one creature. */
	Enhancement,
	HeldItem,
	Form,
	/** Account-wide bonus from the collection. */
	CollectionBonus,
	/** Buffs, debuffs and status conditions. Always last. */
	Temporary,

	Count UMETA(Hidden)
};

namespace PTAttributeLayers
{
	/** The GAS evaluation channel index (EGameplayModEvaluationChannel) of a layer. The only mapping in the project. */
	constexpr int32 ToChannelIndex(EPTAttributeLayer Layer)
	{
		return static_cast<int32>(Layer);
	}

	/** Number of channels the layers use (must stay within GAS's 10). */
	constexpr int32 NumLayers = static_cast<int32>(EPTAttributeLayer::Count);
	static_assert(NumLayers <= 10, "GAS has 10 modifier evaluation channels");
}
