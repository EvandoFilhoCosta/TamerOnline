// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Appearance/PTAppearanceTypes.h"
#include "PTMirrorWidget.generated.h"

class APTMirrorActor;
class UBorder;
class UPTAppearanceCatalog;
class UPTBodyPartCatalog;
class UTextBlock;
class UVerticalBox;

/** One line of the mirror: a slot of clothes, or the hair (pure; the tests build them too). */
struct FPTMirrorRow
{
	/** EPTOutfitSlot, or HairRow. */
	int32 Kind = 0;
	/** What the line can show, in order: outfit ids (0 = nothing), or hair part ids. */
	TArray<int32> Choices;
};

/**
 * The mirror (ui.md 6.4, WardrobeC.dc.html; "a rever": PROVISIONAL): pieces and colours around a captured preview while the player looks
 * at their own character. One line per piece (on the head, glasses, top, bottom, shoes, hair) turned with ‹ ›, and the
 * colours of the chosen line. Every change is sent at once (Net.Action.MirrorLook; the server decides and the body
 * shows it); "Leave without saving" sends the look it opened with. Only what the catalog has for this body and the
 * character owns is offered. Gamepad: up / down the lines, left / right the piece, LB / RB the colour.
 */
UCLASS()
class PTUI_API UPTMirrorWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 HairRow = 100;
	static constexpr int32 SaveIndex = 1000;
	static constexpr int32 LeaveIndex = 1001;
	static constexpr int32 CloseIndex = 1002;
	static constexpr int32 ColourBase = 2000;
	static constexpr int32 MaxColours = 14;

	/** The lines the mirror offers this body (pure). A slot nothing fits is left out. */
	static TArray<FPTMirrorRow> BuildRows(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, uint8 BodyId);
	/** The look with line Row turned by Delta (wraps); the top, bottom and shoes are never left empty (pure). */
	static FPTAppearance Turn(const FPTAppearance& Look, const FPTMirrorRow& Row, int32 Delta, const UPTAppearanceCatalog& Catalog);
	/** Which choice of the line the look shows now (INDEX_NONE: none of them). */
	static int32 CurrentChoice(const FPTAppearance& Look, const FPTMirrorRow& Row, const UPTAppearanceCatalog& Catalog);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildPreview();
	void DestroyPreview();

	UPROPERTY(Transient)
	TObjectPtr<class APTAppearancePreviewActor> PreviewModel;
	UPROPERTY(Transient)
	TObjectPtr<class ASceneCapture2D> PreviewCapture;
	UPROPERTY(Transient)
	TObjectPtr<class UTextureRenderTarget2D> PreviewTarget;
	void BuildLayout();
	void Open(APTMirrorActor* Mirror);
	void Close(bool bKeep);
	void Refresh();
	void HandleClicked(int32 Index);
	void HandlePanelShouldClose(const UObject* Panel);
	void Send();
	void TurnRow(int32 RowIndex, int32 Delta);
	void StepColour(int32 Delta);
	/** The colours the selected line offers and the one it has. */
	TArray<FLinearColor> RowColours(int32& OutCurrent) const;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Lines;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> LineFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineNames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LineLabels;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ColourTitle;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Swatches;

	TWeakObjectPtr<APTMirrorActor> Mirror;
	TArray<FPTMirrorRow> Rows;
	FPTAppearance Original;
	FPTAppearance Draft;
	int32 Selected = 0;
	bool bOpen = false;
	bool bPreview = false;
	FDelegateHandle OpenHandle;
	FDelegateHandle CloseHandle;
};
