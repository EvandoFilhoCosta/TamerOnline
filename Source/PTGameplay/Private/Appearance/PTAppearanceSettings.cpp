// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTBodyParts.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"

UPTAppearanceSettings::UPTAppearanceSettings()
{
	RegionMaterialSlots = { TEXT("Head"), TEXT("Body"), TEXT("Legs"), TEXT("Feet") };
}

namespace
{
	const TCHAR* LocalCatalogPath = TEXT("/Game/_LocalModularCharacter/DA_DevelopmentCatalog");
	const TCHAR* LocalPartsPath = TEXT("/Game/_LocalModularCharacter/DA_DevelopmentParts");
}

bool UPTAppearanceSettings::IsLocalCatalogActive()
{
	static const bool bActive = []()
	{
		const TCHAR* CommandLine = FCommandLine::Get();
		if (FParse::Param(CommandLine, TEXT("PTGrayTrainer")))
		{
			return false;
		}
		const bool bWanted = FParse::Param(CommandLine, TEXT("PTModularCatalog")) || !FApp::IsUnattended();
		return bWanted && FPackageName::DoesPackageExist(LocalCatalogPath) && FPackageName::DoesPackageExist(LocalPartsPath);
	}();
	return bActive;
}

const UPTAppearanceCatalog* UPTAppearanceSettings::GetCatalog() const
{
	if (!LoadedCatalog && !Catalog.IsNull())
	{
		// Small asset (definitions and palettes; meshes stay soft), loaded once per process on first use.
		ThisClass* Self = const_cast<ThisClass*>(this);
		Self->LoadedCatalog = Catalog.LoadSynchronous();
		if (IsLocalCatalogActive())
		{
			if (UPTAppearanceCatalog* Local = LoadObject<UPTAppearanceCatalog>(nullptr, *FString::Printf(TEXT("%s.DA_DevelopmentCatalog"), LocalCatalogPath)))
			{
				Self->LoadedCatalog = Local;
			}
		}
		// The settings object lives outside the garbage collector in a packaged game: what it holds must be rooted
		// (it is kept for the whole process anyway), or the first map change ends the game.
		if (LoadedCatalog)
		{
			LoadedCatalog->AddToRoot();
		}
	}
	return LoadedCatalog;
}

FName UPTAppearanceSettings::GetRegionMaterialSlot(EPTAppearanceRegion Region) const
{
	const int32 Index = static_cast<int32>(Region);
	return RegionMaterialSlots.IsValidIndex(Index) ? RegionMaterialSlots[Index] : NAME_None;
}

const UPTBodyPartCatalog* UPTAppearanceSettings::GetBodyParts() const
{
	if (!LoadedBodyParts && !BodyParts.IsNull())
	{
		ThisClass* Self = const_cast<ThisClass*>(this);
		Self->LoadedBodyParts = BodyParts.LoadSynchronous();
		if (IsLocalCatalogActive())
		{
			if (UPTBodyPartCatalog* Local = LoadObject<UPTBodyPartCatalog>(nullptr, *FString::Printf(TEXT("%s.DA_DevelopmentParts"), LocalPartsPath)))
			{
				Self->LoadedBodyParts = Local;
			}
		}
		if (LoadedBodyParts)
		{
			LoadedBodyParts->AddToRoot(); // see GetCatalog
		}
	}
	return LoadedBodyParts;
}
