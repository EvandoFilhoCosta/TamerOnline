// Copyright TamerOnline. All Rights Reserved.

#include "Interaction/PTDialogueData.h"

const FName UPTDialogueSet::StartNode(TEXT("start"));
const FName PTDialogue::TableId(TEXT("PTDialogue"));

const FPTDialogueNode* UPTDialogueSet::FindNode(FName DialogueId, FName NodeId) const
{
	return Nodes.FindByPredicate([DialogueId, NodeId](const FPTDialogueNode& Node) { return Node.DialogueId == DialogueId && Node.NodeId == NodeId; });
}

TArray<FString> UPTDialogueSet::Validate(TFunctionRef<bool(FName)> HasText, TConstArrayView<FName> KnownActions) const
{
	TArray<FString> Problems;
	TSet<FName> Dialogues;
	TSet<FString> Seen;
	for (const FPTDialogueNode& Node : Nodes)
	{
		const FString Where = FString::Printf(TEXT("%s/%s"), *Node.DialogueId.ToString(), *Node.NodeId.ToString());
		Dialogues.Add(Node.DialogueId);
		bool bTwice = false;
		Seen.Add(Where, &bTwice);
		if (bTwice)
		{
			Problems.Add(Where + TEXT(": the node is there twice"));
		}
		if (Node.DialogueId.IsNone() || Node.NodeId.IsNone())
		{
			Problems.Add(Where + TEXT(": a node needs a dialogue id and a node id"));
		}
		if (Node.TextKey.IsNone() || !HasText(Node.TextKey))
		{
			Problems.Add(FString::Printf(TEXT("%s: no text for '%s'"), *Where, *Node.TextKey.ToString()));
		}
		if (Node.Options.IsEmpty() || Node.Options.Num() > MaxOptions)
		{
			Problems.Add(FString::Printf(TEXT("%s: %d answers (1 to %d)"), *Where, Node.Options.Num(), MaxOptions));
		}
		for (const FPTDialogueOption& Option : Node.Options)
		{
			if (Option.TextKey.IsNone() || !HasText(Option.TextKey))
			{
				Problems.Add(FString::Printf(TEXT("%s: no text for the answer '%s'"), *Where, *Option.TextKey.ToString()));
			}
			if (!Option.NextNode.IsNone() && !FindNode(Node.DialogueId, Option.NextNode))
			{
				Problems.Add(FString::Printf(TEXT("%s: an answer leads to '%s', which is not there"), *Where, *Option.NextNode.ToString()));
			}
			if (!Option.Action.IsNone() && !KnownActions.Contains(Option.Action))
			{
				Problems.Add(FString::Printf(TEXT("%s: unknown action '%s'"), *Where, *Option.Action.ToString()));
			}
		}
	}
	for (const FName Dialogue : Dialogues)
	{
		if (!FindNode(Dialogue, StartNode))
		{
			Problems.Add(FString::Printf(TEXT("%s: no 'start' node"), *Dialogue.ToString()));
		}
	}
	return Problems;
}

const TArray<FName>& PTDialogue::KnownActions()
{
	static const TArray<FName> Actions = { TEXT("Heal"), TEXT("Shop"), TEXT("Depot"), TEXT("Starter"), TEXT("Rival"), TEXT("Battle"), TEXT("Dungeon"), TEXT("Citizenship") };
	return Actions;
}

FText PTDialogue::Resolve(FName TextKey, const FText& PlayerName)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Player"), PlayerName);
	return FText::Format(FText::FromStringTable(TableId, TextKey.ToString()), Args);
}
