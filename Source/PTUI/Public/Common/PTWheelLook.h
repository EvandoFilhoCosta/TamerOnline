// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Common/PTIndexedButton.h"
#include "PTWheelLook.generated.h"

class UBorder;
class UImage;
class UMaterialInstanceDynamic;
class UOverlay;
class UTextBlock;
class UTexture2D;
class UWidgetTree;

/**
 * The look of a wheel (ui.md 4.5, Wheels.dc.html): a dark ring with a gold wedge on the entry pointed at, round faces
 * (a picture or a colour) with their names around it, and a disc in the middle with three lines. Built in code once;
 * the wheel widgets (emotes, quick items) fill it. Only the look: what an entry does is the widget's.
 */
USTRUCT()
struct PTUI_API FPTWheelLook
{
	GENERATED_BODY()

	/** Entry 0 at the top, the others clockwise; the center is the last button (index CenterIndex). */
	static constexpr int32 CenterIndex = 100;

	void Build(UWidgetTree& Tree, UObject& Outer, UOverlay& Root, int32 MaxEntries, FPTOnIndexedButtonClicked OnClicked);
	/** Shows Count entries around the ring. */
	void Layout(int32 Count);
	/** Index INDEX_NONE: nothing pointed at. */
	void Point(int32 Index);
	void SetEntry(int32 Index, const FText& Name, UTexture2D* Picture, const FLinearColor& Colour, bool bDim);
	void SetCenter(const FText& Top, const FText& Name, const FText& Sub);

	/** Where entry Index of Count sits from the center (layout units; Y down). */
	static FVector2D EntryOffset(int32 Index, int32 Count, float Radius);

	float Size = 520.f;
	float Radius = 186.f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> Buttons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Faces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Pictures;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> Names;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Wedge;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterTop;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterSub;

	int32 Count = 0;
	TArray<FLinearColor> FaceColours;
};
