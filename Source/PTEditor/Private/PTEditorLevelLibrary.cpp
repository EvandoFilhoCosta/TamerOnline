// Copyright TamerOnline. All Rights Reserved.

#include "PTEditorLevelLibrary.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/FontFace.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "RHIGlobals.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Components/SkeletalMeshComponent.h"
#include "EditorAssetLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "LandscapeProxy.h"
#include "MeshUtilities.h"
#include "InstancedFoliage.h"
#include "InstancedFoliageActor.h"

void UPTEditorLevelLibrary::FinishCompilation()
{
	if (GShaderCompilingManager)
	{
		GShaderCompilingManager->FinishAllCompilation();
	}
	FAssetCompilingManager::Get().FinishAllCompilation();
}

FString UPTEditorLevelLibrary::GetMaterialCompileErrors(UMaterial* Material)
{
	if (!Material)
	{
		return TEXT("no material");
	}
	FinishCompilation();
	const FMaterialResource* Resource = Material->GetMaterialResource(GMaxRHIShaderPlatform);
	if (!Resource)
	{
		return TEXT("no material resource for this shader platform (run without -nullrhi)");
	}
	return FString::Join(Resource->GetCompileErrors(), TEXT(" | "));
}

bool UPTEditorLevelLibrary::BuildNavigationNow(UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	UNavigationSystemV1* Navigation = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Navigation)
	{
		return false;
	}
	// The editor holds an AsyncLoadLock until assets finish compiling, released on a later tick; headless, no tick comes.
	// Finish the compilation here, then release that lock (no rebuild yet: Build below does it, synchronously).
	FAssetCompilingManager::Get().FinishAllCompilation();
	Navigation->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
	// A map made a moment ago has no navigation data yet (the editor creates it on a later tick): create it now.
	Navigation->GetDefaultNavDataInstance(FNavigationSystem::Create);
	Navigation->Build(); // blocks until every navigation data finished (EnsureBuildCompletion)
	return true;
}

bool UPTEditorLevelLibrary::ImportFontFace(const FString& TtfPath, const FString& AssetPath)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *TtfPath) || Bytes.IsEmpty())
	{
		return false;
	}
	const FString AssetName = FPackageName::GetShortName(AssetPath);
	UPackage* Package = CreatePackage(*AssetPath);
	Package->FullyLoad();
	UFontFace* Face = FindObject<UFontFace>(Package, *AssetName);
	const bool bNew = Face == nullptr;
	if (bNew)
	{
		Face = NewObject<UFontFace>(Package, *AssetName, RF_Public | RF_Standalone);
	}
	Face->InitializeFromBulkData(TtfPath, EFontHinting::Default, Bytes.GetData(), Bytes.Num());
	Face->LoadingPolicy = EFontLoadingPolicy::Inline; // the bytes travel in the asset: no loose file to stage
	Face->CacheSubFaces();
	if (bNew)
	{
		FAssetRegistryModule::AssetCreated(Face);
	}
	Package->MarkPackageDirty();
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	return UPackage::SavePackage(Package, Face, *FPackageName::LongPackageNameToFilename(AssetPath, FPackageName::GetAssetPackageExtension()), Args);
}

AActor* UPTEditorLevelLibrary::SpawnInstances(UObject* WorldContextObject, UStaticMesh* Mesh, const TArray<FTransform>& Transforms, const FString& Label, bool bCollision, bool bFoliage)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || !Mesh || Transforms.IsEmpty())
	{
		return nullptr;
	}
	AActor* Actor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	if (!Actor)
	{
		return nullptr;
	}
	UHierarchicalInstancedStaticMeshComponent* Copies = NewObject<UHierarchicalInstancedStaticMeshComponent>(Actor, TEXT("Copies"), RF_Transactional);
	Copies->SetMobility(EComponentMobility::Static);
	Copies->SetStaticMesh(Mesh);
	Copies->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Copies->SetCanEverAffectNavigation(bCollision);
	if (bFoliage)
	{
		Copies->bEnableDensityScaling = true;
		Copies->SetCastShadow(false);
		Copies->SetCullDistances(4000, 6000);
	}
	Actor->SetRootComponent(Copies);
	Actor->AddInstanceComponent(Copies);
	Copies->RegisterComponent();
	Copies->AddInstances(Transforms, /*bShouldReturnIndices*/ false, /*bWorldSpace*/ true);
	Actor->SetActorLabel(Label);
	return Actor;
}

namespace PTEditorGround
{
	bool TraceGround(UObject* WorldContextObject, float X, float Y, float Top, FHitResult& Hit)
	{
		UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
		FCollisionQueryParams Params(TEXT("PTGroundAt"), /*bTraceComplex*/ true);
		Params.bReturnFaceIndex = true;
		return World && World->LineTraceSingleByChannel(Hit, FVector(X, Y, Top), FVector(X, Y, -100000.0), ECC_Visibility, Params) && Hit.GetComponent();
	}

	/** A texture's first mip, decoded once per texture (editor scripts read many points of the same picture). */
	const FImage* Picture(UTexture2D* Texture)
	{
		static TMap<TWeakObjectPtr<UTexture2D>, TSharedPtr<FImage>> Cache;
		if (TSharedPtr<FImage>* Found = Cache.Find(Texture))
		{
			return Found->Get();
		}
		TSharedPtr<FImage> Image = MakeShared<FImage>();
		if (!Texture->Source.IsValid() || !Texture->Source.GetMipImage(*Image, 0, 0, 0))
		{
			Image.Reset();
		}
		else
		{
			Image->ChangeFormat(ERawImageFormat::RGBA32F, EGammaSpace::Linear);
		}
		Cache.Add(Texture, Image);
		return Image.Get();
	}
}

FString UPTEditorLevelLibrary::SurfaceAt(UObject* WorldContextObject, float X, float Y, float Top)
{
	FHitResult Hit;
	if (!PTEditorGround::TraceGround(WorldContextObject, X, Y, Top, Hit))
	{
		return FString();
	}
	int32 Section = 0;
	const UMaterialInterface* Material = Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section);
	return Material ? Material->GetName() : FString();
}

FLinearColor UPTEditorLevelLibrary::GroundColorAt(UObject* WorldContextObject, float X, float Y, float Top)
{
	FHitResult Hit;
	FVector2D UV;
	if (!PTEditorGround::TraceGround(WorldContextObject, X, Y, Top, Hit) || !UGameplayStatics::FindCollisionUV(Hit, 0, UV))
	{
		return FLinearColor(0.f, 0.f, 0.f, -1.f);
	}
	int32 Section = 0;
	UMaterialInterface* Material = Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section);
	UTexture* Texture = nullptr;
	for (const TCHAR* Name : { TEXT("BakedTex"), TEXT("DiffuseColorMap"), TEXT("BaseColorTex"), TEXT("BaseColor") })
	{
		if (Material && Material->GetTextureParameterValue(FHashedMaterialParameterInfo(Name), Texture) && Texture)
		{
			break;
		}
	}
	const FImage* Image = Cast<UTexture2D>(Texture) ? PTEditorGround::Picture(Cast<UTexture2D>(Texture)) : nullptr;
	if (!Image || Image->SizeX <= 0 || Image->SizeY <= 0)
	{
		return FLinearColor(0.f, 0.f, 0.f, -1.f);
	}
	const double U = UV.X - FMath::FloorToDouble(UV.X);
	const double V = UV.Y - FMath::FloorToDouble(UV.Y);
	const int32 PX = FMath::Clamp(static_cast<int32>(U * Image->SizeX), 0, Image->SizeX - 1);
	const int32 PY = FMath::Clamp(static_cast<int32>(V * Image->SizeY), 0, Image->SizeY - 1);
	return Image->AsRGBA32F()[static_cast<int64>(PY) * Image->SizeX + PX];
}

int32 UPTEditorLevelLibrary::RenewLandscapeGuids(UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	ULevel* Level = World ? World->GetCurrentLevel() : nullptr;
	if (!Level)
	{
		return 0;
	}
	// One new identity shared by every proxy of the level (proxies of one landscape keep one).
	const FGuid Guid = FGuid::NewGuid();
	int32 Changed = 0;
	for (AActor* Actor : Level->Actors)
	{
		if (ALandscapeProxy* Proxy = Cast<ALandscapeProxy>(Actor))
		{
			Proxy->Modify();
			Proxy->SetLandscapeGuid(Guid, false);
			++Changed;
		}
	}
	return Changed;
}

UStaticMesh* UPTEditorLevelLibrary::MakeStaticMeshFromSkeletal(UObject* WorldContextObject, USkeletalMesh* Mesh, FRotator Rotation, float Scale, const FString& PackageName)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || !Mesh || PackageName.IsEmpty())
	{
		return nullptr;
	}
	if (UEditorAssetLibrary::DoesAssetExist(PackageName))
	{
		UEditorAssetLibrary::DeleteAsset(PackageName);
	}
	USkeletalMeshComponent* Component = NewObject<USkeletalMeshComponent>(GetTransientPackage());
	Component->SetSkeletalMesh(Mesh);
	Component->SetWorldTransform(FTransform(Rotation, FVector::ZeroVector, FVector(Scale)));
	Component->RegisterComponentWithWorld(World);
	Component->RefreshBoneTransforms();
	IMeshUtilities& MeshUtilities = FModuleManager::Get().LoadModuleChecked<IMeshUtilities>("MeshUtilities");
	UStaticMesh* StaticMesh = MeshUtilities.ConvertMeshesToStaticMesh({ Component }, FTransform::Identity, PackageName);
	Component->UnregisterComponent();
	Component->MarkAsGarbage();
	if (StaticMesh)
	{
		UEditorAssetLibrary::SaveLoadedAsset(StaticMesh, false);
	}
	return StaticMesh;
}

int32 UPTEditorLevelLibrary::RemoveFoliageNear(UObject* WorldContextObject, FVector Center, float Radius)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	ULevel* Level = World ? World->GetCurrentLevel() : nullptr;
	if (!Level)
	{
		return 0;
	}
	int32 Removed = 0;
	const double RadiusSquared = FMath::Square(static_cast<double>(Radius));
	for (AActor* Actor : Level->Actors)
	{
		AInstancedFoliageActor* Foliage = Cast<AInstancedFoliageActor>(Actor);
		if (!Foliage)
		{
			continue;
		}
		Foliage->Modify();
		Foliage->ForEachFoliageInfo([&](UFoliageType*, FFoliageInfo& Info)
		{
			TArray<int32> Near;
			for (int32 Index = 0; Index < Info.Instances.Num(); ++Index)
			{
				if (FVector::DistSquared2D(Info.Instances[Index].Location, Center) <= RadiusSquared)
				{
					Near.Add(Index);
				}
			}
			if (Near.Num() > 0)
			{
				Info.RemoveInstances(Near, true);
				Removed += Near.Num();
			}
			return true;
		});
	}
	return Removed;
}
