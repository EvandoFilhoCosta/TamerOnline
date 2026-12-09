// Copyright TamerOnline. All Rights Reserved.

#include "PTPartnerStateTreeBuilder.h"
#include "Creatures/PTPartnerAIController.h"
#include "Creatures/PTWildAIController.h"
#include "AssetToolsModule.h"
#include "Components/StateTreeAIComponentSchema.h"
#include "EditorAssetLibrary.h"
#include "IAssetTools.h"
#include "StateTree.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditingSubsystem.h"
#include "StateTreeEditorData.h"
#include "StateTreeFactory.h"
#include "StateTreeState.h"

namespace PTStateTreeBuilderPrivate
{
	/** Loads or creates an AI-schema StateTree at PackagePath; returns its editor data, or null (with a report line). */
	UStateTreeEditorData* LoadOrCreate(const FString& PackagePath, UStateTree*& OutTree, TArray<FString>& Report)
	{
		const FString Folder = FPaths::GetPath(PackagePath);
		const FString Name = FPaths::GetBaseFilename(PackagePath);
		// The engine's own factory: the editor data, the AI schema and its editor schema, as the "new StateTree" menu does.
		OutTree = Cast<UStateTree>(UEditorAssetLibrary::LoadAsset(PackagePath));
		if (!OutTree)
		{
			UStateTreeFactory* Factory = NewObject<UStateTreeFactory>();
			Factory->SetSchemaClass(UStateTreeAIComponentSchema::StaticClass());
			OutTree = Cast<UStateTree>(FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get()
				.CreateAsset(Name, Folder, UStateTree::StaticClass(), Factory));
			Report.Add(FString::Printf(TEXT("created %s"), *PackagePath));
		}
		UStateTreeEditorData* EditorData = OutTree ? Cast<UStateTreeEditorData>(OutTree->EditorData) : nullptr;
		if (!EditorData || EditorData->SubTrees.IsEmpty())
		{
			Report.Add(FString::Printf(TEXT("ERROR %s: no StateTree editor data (schema missing?)"), *PackagePath));
			return nullptr;
		}
		// Rebuilt every time (idempotent): the states below the root are generated, never edited by hand.
		EditorData->SubTrees[0]->Children.Reset();
		return EditorData;
	}

	/** Compiles and saves; false with an ERROR report line on failure. */
	bool CompileAndSave(UStateTree* Tree, const FString& PackagePath, TArray<FString>& Report)
	{
		FStateTreeCompilerLog Log;
		if (!UStateTreeEditingSubsystem::CompileStateTree(Tree, Log))
		{
			Report.Add(FString::Printf(TEXT("ERROR %s did not compile (see the log)"), *PackagePath));
			Log.DumpToLog(LogTemp);
			return false;
		}
		if (!UEditorAssetLibrary::SaveLoadedAsset(Tree, /*bOnlyIfIsDirty*/ false))
		{
			Report.Add(FString::Printf(TEXT("ERROR %s was not saved"), *PackagePath));
			return false;
		}
		return true;
	}
}

FString UPTPartnerStateTreeBuilder::BuildPartnerStateTree(const FString& PackagePath)
{
	TArray<FString> Report;
	UStateTree* Tree = nullptr;
	UStateTreeEditorData* EditorData = PTStateTreeBuilderPrivate::LoadOrCreate(PackagePath, Tree, Report);
	if (!EditorData)
	{
		return FString::Join(Report, TEXT("\n"));
	}
	// Root -> Follow, which runs the follow task (S6 commands moves through the controller; a Fight state can come later).
	UStateTreeState& Follow = EditorData->SubTrees[0]->AddChildState(FName(TEXT("Follow")));
	Follow.AddTask<FPTStateTreeFollowOwnerTask>();
	if (PTStateTreeBuilderPrivate::CompileAndSave(Tree, PackagePath, Report))
	{
		Report.Add(FString::Printf(TEXT("%s: Root -> Follow (FPTStateTreeFollowOwnerTask), compiled and saved"), *PackagePath));
	}
	return FString::Join(Report, TEXT("\n"));
}

FString UPTPartnerStateTreeBuilder::BuildWildStateTree(const FString& PackagePath)
{
	TArray<FString> Report;
	UStateTree* Tree = nullptr;
	UStateTreeEditorData* EditorData = PTStateTreeBuilderPrivate::LoadOrCreate(PackagePath, Tree, Report);
	if (!EditorData)
	{
		return FString::Join(Report, TEXT("\n"));
	}
	// Vol. 2 ch. 8.2: Idle -> Fight -> Return -> Idle; each task succeeds to hand over to the next state.
	UStateTreeState& Root = *EditorData->SubTrees[0];
	UStateTreeState& Idle = Root.AddChildState(FName(TEXT("Idle")));
	UStateTreeState& Fight = Root.AddChildState(FName(TEXT("Fight")));
	UStateTreeState& Return = Root.AddChildState(FName(TEXT("Return")));
	Idle.AddTask<FPTStateTreeWildIdleTask>();
	Fight.AddTask<FPTStateTreeWildFightTask>();
	Return.AddTask<FPTStateTreeWildReturnTask>();
	Idle.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &Fight);
	Fight.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &Return);
	Return.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &Idle);
	if (PTStateTreeBuilderPrivate::CompileAndSave(Tree, PackagePath, Report))
	{
		Report.Add(FString::Printf(TEXT("%s: Root -> Idle -> Fight -> Return (FPTStateTreeWild*Task), compiled and saved"), *PackagePath));
	}
	return FString::Join(Report, TEXT("\n"));
}
