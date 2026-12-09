// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTDialogueData.generated.h"

/** One answer the player may give. */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTDialogueOption
{
	GENERATED_BODY()

	/** The answer's text: an entry of the PTDialogue String Table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName TextKey;

	/** The node shown next; None ends the conversation (after the action, if any). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NextNode;

	/**
	 * What the answer asks of the one spoken to (Heal, Shop, Depot, Starter, Rival, Battle, Dungeon): sent to the server, which checks
	 * that this NPC really does that and that the player stands by it (Net.Action.DialogueAction). None = just talk.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Action;
};

/** One thing said, with its answers (one to four; a single answer is "go on"). */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName DialogueId;

	/** "start" is where a conversation begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NodeId;

	/** Who speaks: an entry of the PTWorld String Table ("Name.Npc_Professor"), or None for a sign. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName SpeakerKey;

	/** What is said: an entry of the PTDialogue String Table; {Player} is the character's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName TextKey;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FPTDialogueOption> Options;
};

/**
 * Every conversation of the game, as data (rule 4; docs/gdd/dialogo.md): generated from Tools/unreal/data/dialogues.csv
 * by Tools/unreal/m6_dialogue_data.py (edit the CSV, never the asset). The texts are String Table entries
 * (Content/Localization/StringTables/PTDialogue.csv). A conversation only shows text and asks: whatever changes the
 * game is an action the server validates.
 */
UCLASS()
class PTGAMEPLAY_API UPTDialogueSet : public UDataAsset
{
	GENERATED_BODY()

public:
	static const FName StartNode;
	static constexpr int32 MaxOptions = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FPTDialogueNode> Nodes;

	const FPTDialogueNode* FindNode(FName DialogueId, FName NodeId) const;
	bool HasDialogue(FName DialogueId) const { return FindNode(DialogueId, StartNode) != nullptr; }

	/**
	 * What is wrong with the data, one line each (empty = fine): a conversation with no "start", a node with no text or
	 * with more than MaxOptions answers or none, an answer with no text, an answer that leads to a node that is not there,
	 * a text key HasText does not know, an action that is not one of KnownActions.
	 */
	TArray<FString> Validate(TFunctionRef<bool(FName)> HasText, TConstArrayView<FName> KnownActions) const;
};

namespace PTDialogue
{
	/** The String Table of the conversations' texts. */
	PTGAMEPLAY_API extern const FName TableId;
	/** Everything an answer may ask of an NPC (APTNpcActor::ServerRunAction). */
	PTGAMEPLAY_API const TArray<FName>& KnownActions();
	/** The text of a key with its variables filled in ({Player}). */
	PTGAMEPLAY_API FText Resolve(FName TextKey, const FText& PlayerName);
}
