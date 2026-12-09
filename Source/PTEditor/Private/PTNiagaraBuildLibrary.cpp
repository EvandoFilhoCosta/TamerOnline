// Copyright TamerOnline. All Rights Reserved.

#include "PTNiagaraBuildLibrary.h"

#include "AssetToolsModule.h"
#include "EditorAssetLibrary.h"
#include "Engine/StaticMesh.h"
#include "IAssetTools.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraEditorUtilities.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraMeshRendererProperties.h"
#include "NiagaraRibbonRendererProperties.h"
#include "NiagaraScript.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemFactoryNew.h"
#include "NiagaraTypes.h"

namespace PTNiagaraBuild
{
	const FName TintParameter(TEXT("Tint"));

	FNiagaraVariable ColorVariable() { return FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(), TEXT("User.Color")); }
	FNiagaraVariable SizeVariable() { return FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("User.Size")); }

	FString ValueText(const FNiagaraParameterStore& Store, const FNiagaraVariableWithOffset& Variable)
	{
		const FNiagaraTypeDefinition& Type = Variable.GetType();
		const uint8* Data = Store.GetParameterData(Variable);
		if (Data == nullptr)
		{
			return TEXT("?");
		}
		if (Type == FNiagaraTypeDefinition::GetFloatDef())
		{
			return FString::SanitizeFloat(*reinterpret_cast<const float*>(Data));
		}
		if (Type == FNiagaraTypeDefinition::GetIntDef() || Type.IsEnum())
		{
			return FString::FromInt(*reinterpret_cast<const int32*>(Data));
		}
		if (Type == FNiagaraTypeDefinition::GetBoolDef())
		{
			return reinterpret_cast<const FNiagaraBool*>(Data)->GetValue() ? TEXT("1") : TEXT("0");
		}
		if (Type == FNiagaraTypeDefinition::GetVec2Def())
		{
			const FVector2f& Value = *reinterpret_cast<const FVector2f*>(Data);
			return FString::Printf(TEXT("%g,%g"), Value.X, Value.Y);
		}
		if (Type == FNiagaraTypeDefinition::GetVec3Def() || Type == FNiagaraTypeDefinition::GetPositionDef())
		{
			const FVector3f& Value = *reinterpret_cast<const FVector3f*>(Data);
			return FString::Printf(TEXT("%g,%g,%g"), Value.X, Value.Y, Value.Z);
		}
		if (Type == FNiagaraTypeDefinition::GetColorDef() || Type == FNiagaraTypeDefinition::GetVec4Def())
		{
			const FVector4f& Value = *reinterpret_cast<const FVector4f*>(Data);
			return FString::Printf(TEXT("%g,%g,%g,%g"), Value.X, Value.Y, Value.Z, Value.W);
		}
		return FString::Printf(TEXT("<%s>"), *Type.GetName());
	}

	/** Writes Text into Variable's slot of Store; false when the type is not one this tool sets. */
	bool SetValue(FNiagaraParameterStore& Store, const FNiagaraVariableBase& Base, const FString& Text)
	{
		const FNiagaraTypeDefinition& Type = Base.GetType();
		const FNiagaraVariable Variable(Type, Base.GetName());
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT(","));
		auto Part = [&Parts](int32 Index) { return Parts.IsValidIndex(Index) ? FCString::Atof(*Parts[Index]) : 0.f; };
		if (Type == FNiagaraTypeDefinition::GetFloatDef())
		{
			return Store.SetParameterValue(Part(0), Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetIntDef() || Type.IsEnum())
		{
			return Store.SetParameterValue(FCString::Atoi(*Text), Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetBoolDef())
		{
			FNiagaraBool Value;
			Value.SetValue(FCString::Atoi(*Text) != 0);
			return Store.SetParameterValue(Value, Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetVec2Def())
		{
			return Store.SetParameterValue(FVector2f(Part(0), Part(1)), Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetVec3Def() || Type == FNiagaraTypeDefinition::GetPositionDef())
		{
			return Store.SetParameterValue(FVector3f(Part(0), Part(1), Part(2)), Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetColorDef())
		{
			return Store.SetParameterValue(FLinearColor(Part(0), Part(1), Part(2), Parts.Num() > 3 ? Part(3) : 1.f), Variable);
		}
		if (Type == FNiagaraTypeDefinition::GetVec4Def())
		{
			return Store.SetParameterValue(FVector4f(Part(0), Part(1), Part(2), Part(3)), Variable);
		}
		return false;
	}

	void CollectScripts(UNiagaraSystem& System, const FNiagaraEmitterHandle* Handle, TArray<UNiagaraScript*>& OutScripts)
	{
		if (Handle == nullptr)
		{
			OutScripts.Add(System.GetSystemSpawnScript());
			OutScripts.Add(System.GetSystemUpdateScript());
			return;
		}
		if (const FVersionedNiagaraEmitterData* Data = Handle->GetEmitterData())
		{
			Data->GetScripts(OutScripts, false);
		}
	}

	FNiagaraMaterialAttributeBinding TintBinding()
	{
		FNiagaraMaterialAttributeBinding Binding;
		Binding.MaterialParameterName = TintParameter;
		Binding.NiagaraVariable = ColorVariable();
		return Binding;
	}

	void AddTintBinding(FNiagaraRendererMaterialParameters& Parameters, const UNiagaraEmitterBase* Emitter)
	{
		Parameters.AttributeBindings.RemoveAll([](const FNiagaraMaterialAttributeBinding& Binding)
		{
			return Binding.MaterialParameterName == TintParameter;
		});
		FNiagaraMaterialAttributeBinding& Binding = Parameters.AttributeBindings.Add_GetRef(TintBinding());
		Binding.CacheValues(Emitter);
	}
}

FString UPTNiagaraBuildLibrary::DescribeNiagaraSystem(UNiagaraSystem* System)
{
	if (System == nullptr)
	{
		return FString();
	}
	TArray<FString> Lines;
	auto DescribeScripts = [&Lines, System](const FNiagaraEmitterHandle* Handle)
	{
		TArray<UNiagaraScript*> Scripts;
		PTNiagaraBuild::CollectScripts(*System, Handle, Scripts);
		for (const UNiagaraScript* Script : Scripts)
		{
			if (Script == nullptr)
			{
				continue;
			}
			for (const FNiagaraVariableWithOffset& Variable : Script->RapidIterationParameters.ReadParameterVariables())
			{
				Lines.Add(FString::Printf(TEXT("  const %s=%s"), *Variable.GetName().ToString(),
					*PTNiagaraBuild::ValueText(Script->RapidIterationParameters, Variable)));
			}
		}
	};
	Lines.Add(FString::Printf(TEXT("system %s"), *System->GetPathName()));
	DescribeScripts(nullptr);
	for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		const FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
		Lines.Add(FString::Printf(TEXT("emitter %s enabled=%d stateful=%d local=%d"), *Handle.GetName().ToString(),
			Handle.GetIsEnabled() ? 1 : 0, Data != nullptr ? 1 : 0, Data != nullptr && Data->bLocalSpace ? 1 : 0));
		if (Data == nullptr)
		{
			continue;
		}
		for (const UNiagaraRendererProperties* Renderer : Data->GetRenderers())
		{
			Lines.Add(FString::Printf(TEXT("  renderer %s"), Renderer != nullptr ? *Renderer->GetClass()->GetName() : TEXT("null")));
		}
		DescribeScripts(&Handle);
	}
	return FString::Join(Lines, TEXT("\n"));
}

FString UPTNiagaraBuildLibrary::BuildTintedSystem(const TArray<FString>& Templates, const FString& DestPath,
	UMaterialInterface* Material, bool bLocalSpace, const TArray<FString>& Overrides, const TArray<FString>& DisabledEmitters)
{
	if (Templates.IsEmpty() || Material == nullptr)
	{
		return TEXT("ERROR no template or no material");
	}
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	const FString AssetName = FPackageName::GetShortName(DestPath);
	const FString PackagePath = FPackageName::GetLongPackagePath(DestPath);
	UNiagaraSystem* TemplateSystem = Templates.Num() == 1 ? Cast<UNiagaraSystem>(LoadObject<UObject>(nullptr, *Templates[0])) : nullptr;
	// An older copy is emptied and refilled, never deleted: a package deleted in this session can't be made again.
	UNiagaraSystem* System = Cast<UNiagaraSystem>(UEditorAssetLibrary::LoadAsset(DestPath));
	if (System != nullptr && TemplateSystem != nullptr)
	{
		return FString::Printf(TEXT("ERROR %s exists: a copy of a template system is only made once"), *DestPath);
	}
	if (TemplateSystem != nullptr)
	{
		System = Cast<UNiagaraSystem>(AssetTools.DuplicateAsset(AssetName, PackagePath, TemplateSystem));
	}
	else
	{
		if (System == nullptr)
		{
			System = Cast<UNiagaraSystem>(AssetTools.CreateAsset(AssetName, PackagePath, UNiagaraSystem::StaticClass(),
				NewObject<UNiagaraSystemFactoryNew>()));
		}
		else
		{
			TSet<FGuid> OldEmitters;
			for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
			{
				OldEmitters.Add(Handle.GetId());
			}
			System->RemoveEmitterHandlesById(OldEmitters);
		}
		for (const FString& TemplatePath : Templates)
		{
			UNiagaraEmitter* Emitter = LoadObject<UNiagaraEmitter>(nullptr, *TemplatePath);
			if (System == nullptr || Emitter == nullptr)
			{
				return FString::Printf(TEXT("ERROR could not make %s from %s"), *DestPath, *TemplatePath);
			}
			FNiagaraEditorUtilities::AddEmitterToSystem(*System, *Emitter, Emitter->GetExposedVersion().VersionGuid);
		}
	}
	if (System == nullptr)
	{
		return FString::Printf(TEXT("ERROR could not make %s"), *DestPath);
	}

	TArray<FString> Report;
	FNiagaraUserRedirectionParameterStore& Exposed = System->GetExposedParameters();
	for (const FNiagaraVariable& Variable : { PTNiagaraBuild::ColorVariable(), PTNiagaraBuild::SizeVariable() })
	{
		if (Exposed.IndexOf(Variable) == INDEX_NONE)
		{
			Exposed.AddParameter(Variable, true, true);
		}
	}
	Exposed.SetParameterValue(FLinearColor::White, PTNiagaraBuild::ColorVariable());
	Exposed.SetParameterValue(1.f, PTNiagaraBuild::SizeVariable());

	TArray<FString> Applied;
	auto ApplyOverrides = [&Overrides, &Applied, System](const FNiagaraEmitterHandle* Handle)
	{
		TArray<UNiagaraScript*> Scripts;
		PTNiagaraBuild::CollectScripts(*System, Handle, Scripts);
		const FString EmitterName = Handle != nullptr ? Handle->GetName().ToString() : FString(TEXT("System"));
		for (UNiagaraScript* Script : Scripts)
		{
			if (Script == nullptr)
			{
				continue;
			}
			const TArray<FNiagaraVariableWithOffset> Variables(Script->RapidIterationParameters.ReadParameterVariables());
			for (const FString& Override : Overrides)
			{
				FString Key, Value;
				if (!Override.Split(TEXT("="), &Key, &Value))
				{
					continue;
				}
				FString OnlyEmitter, Suffix = Key;
				if (Key.Split(TEXT(":"), &OnlyEmitter, &Suffix) && OnlyEmitter != EmitterName)
				{
					continue;
				}
				for (const FNiagaraVariableWithOffset& Variable : Variables)
				{
					if (Variable.GetName().ToString().EndsWith(Suffix)
						&& PTNiagaraBuild::SetValue(Script->RapidIterationParameters, Variable, Value))
					{
						Applied.AddUnique(Override);
					}
				}
			}
		}
	};

	ApplyOverrides(nullptr);
	for (FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		if (DisabledEmitters.Contains(Handle.GetName().ToString()))
		{
			Handle.SetIsEnabled(false, *System, false);
			continue;
		}
		FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
		if (Data == nullptr)
		{
			Report.Add(FString::Printf(TEXT("ERROR emitter %s is stateless (pick a stateful template)"), *Handle.GetName().ToString()));
			continue;
		}
		Data->bLocalSpace = bLocalSpace;
		for (const FString& Override : Overrides)
		{
			const FString EmitterKey = Handle.GetName().ToString() + TEXT(":LocalSpace=");
			if (Override.StartsWith(EmitterKey))
			{
				Data->bLocalSpace = Override.RightChop(EmitterKey.Len()) != TEXT("0");
				Applied.AddUnique(Override);
			}
		}
		const UNiagaraEmitterBase* EmitterBase = Handle.GetEmitterBase();
		for (UNiagaraRendererProperties* Renderer : Data->GetRenderers())
		{
			if (UNiagaraSpriteRendererProperties* Sprite = Cast<UNiagaraSpriteRendererProperties>(Renderer))
			{
				Sprite->Material = Material;
				PTNiagaraBuild::AddTintBinding(Sprite->MaterialParameters, EmitterBase);
			}
			else if (UNiagaraRibbonRendererProperties* Ribbon = Cast<UNiagaraRibbonRendererProperties>(Renderer))
			{
				Ribbon->Material = Material;
				PTNiagaraBuild::AddTintBinding(Ribbon->MaterialParameters, EmitterBase);
			}
			else if (UNiagaraMeshRendererProperties* Mesh = Cast<UNiagaraMeshRendererProperties>(Renderer))
			{
				Mesh->bOverrideMaterials = true;
				Mesh->OverrideMaterials.Reset();
				FNiagaraMeshMaterialOverride& Override = Mesh->OverrideMaterials.AddDefaulted_GetRef();
				Override.ExplicitMat = Material;
				PTNiagaraBuild::AddTintBinding(Mesh->MaterialParameters, EmitterBase);
			}
			else if (Renderer != nullptr)
			{
				Renderer->SetIsEnabled(false);
			}
		}
		ApplyOverrides(&Handle);
	}
	for (const FString& Override : Overrides)
	{
		if (!Applied.Contains(Override))
		{
			Report.Add(FString::Printf(TEXT("ERROR no constant matched %s"), *Override));
		}
	}

	System->RequestCompile(true);
	System->WaitForCompilationComplete(true, false);
	System->MarkPackageDirty();
	if (!UEditorAssetLibrary::SaveLoadedAsset(System, false))
	{
		Report.Add(FString::Printf(TEXT("ERROR could not save %s"), *DestPath));
	}
	Report.Sort([](const FString& A, const FString& B) { return A.StartsWith(TEXT("ERROR")) && !B.StartsWith(TEXT("ERROR")); });
	Report.Add(FString::Printf(TEXT("built %s from %s (%d overrides)"), *DestPath, *FString::Join(Templates, TEXT(" + ")), Applied.Num()));
	return FString::Join(Report, TEXT("\n"));
}

int32 UPTNiagaraBuildLibrary::SetSystemMesh(UNiagaraSystem* System, UStaticMesh* Mesh)
{
	if (System == nullptr || Mesh == nullptr)
	{
		return 0;
	}
	int32 Changed = 0;
	for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		const FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
		if (Data == nullptr)
		{
			continue;
		}
		for (UNiagaraRendererProperties* Renderer : Data->GetRenderers())
		{
			UNiagaraMeshRendererProperties* MeshRenderer = Cast<UNiagaraMeshRendererProperties>(Renderer);
			if (MeshRenderer == nullptr)
			{
				continue;
			}
			MeshRenderer->Modify();
			for (FNiagaraMeshRendererMeshProperties& Entry : MeshRenderer->Meshes)
			{
				Entry.Mesh = Mesh;
			}
			// The pack's fish material does not fit another mesh: the mesh's own materials.
			MeshRenderer->bOverrideMaterials = false;
			MeshRenderer->OverrideMaterials.Reset();
			MeshRenderer->OnMeshChanged();
			++Changed;
		}
	}
	System->RequestCompile(true);
	System->WaitForCompilationComplete(true, false);
	System->MarkPackageDirty();
	UEditorAssetLibrary::SaveLoadedAsset(System, false);
	return Changed;
}
