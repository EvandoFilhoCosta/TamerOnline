// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SceneUtils.h"
#include "PTRenderingSettings.generated.h"

/**
 * Rendering settings that the scalability system cannot express on its own.
 *
 * r.AntiAliasingMethod is not an ECVF_Scalability cvar, so Scalability.ini refuses it (ADR-001).
 * PTCore applies AntiAliasingMethodPerQuality whenever sg.AntiAliasingQuality changes, at
 * SetByGameSetting priority. For that to work r.AntiAliasingMethod must NOT be set in
 * Project Settings (SetByProjectSetting would win).
 * Desktop only: the hook is compiled only when PLATFORM_DESKTOP. Mobile AA is r.Mobile.AntiAliasing.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Rendering"))
class PTCORE_API UPTRenderingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Desktop anti-aliasing method per sg.AntiAliasingQuality level: 0 = Low, 1 = Medium, 2 = High, 3 = Epic, 4 = Cine. */
	UPROPERTY(config, EditAnywhere, Category = "Anti-Aliasing")
	TArray<TEnumAsByte<EAntiAliasingMethod>> AntiAliasingMethodPerQuality;

	/** Looks up the method for a quality level. Returns false if the table has no entry for it. */
	bool GetAntiAliasingMethodForQuality(int32 QualityLevel, EAntiAliasingMethod& OutMethod) const;

	/** Sets r.AntiAliasingMethod from the table for the given quality level. */
	static void ApplyAntiAliasingForQuality(int32 QualityLevel);

	/** Names over bodies hide beyond this distance (cm) from the local player's body: fewer text widgets on a phone. */
	UPROPERTY(config, EditAnywhere, Category = "Nameplates", meta = (ClampMin = "0"))
	float NameplateMaxDistance = 2000.f;

	/** How often (s) each body checks that distance: a timer, never a tick. */
	UPROPERTY(config, EditAnywhere, Category = "Nameplates", meta = (ClampMin = "0.1"))
	float NameplateCheckInterval = 0.5f;
};
