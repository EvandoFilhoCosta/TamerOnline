// Copyright TamerOnline. All Rights Reserved.

#include "Common/PTWheelLook.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace PTWheelLookPrivate
{
	// Wheels.dc.html: the ring's hole is 31.5 % of the wheel, the faces 62 px, the middle 150 px.
	constexpr float Hole = 0.16f;
	constexpr float FaceSize = 62.f;
	constexpr float EntrySize = 104.f;
	constexpr float MiddleSize = 150.f;

	FButtonStyle ClearButton()
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		FButtonStyle Style;
		Style.SetNormal(None);
		Style.SetHovered(None);
		Style.SetPressed(None);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	UImage* RingImage(UWidgetTree& Tree, UObject& Outer, float Size, const FLinearColor& Tint, float Inner, UMaterialInstanceDynamic*& OutMaterial)
	{
		UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		OutMaterial = PTUIStyle::MakeMaterial(&Outer, EPTUIMaterial::Radial);
		if (OutMaterial)
		{
			OutMaterial->SetScalarParameterValue(TEXT("Inner"), Inner);
			OutMaterial->SetScalarParameterValue(TEXT("Outer"), 0.5f);
			OutMaterial->SetScalarParameterValue(TEXT("Fraction"), 1.f);
			OutMaterial->SetScalarParameterValue(TEXT("Sweep"), 1.f);
			OutMaterial->SetVectorParameterValue(TEXT("Tint"), Tint);
			Image->SetBrush(PTUIStyle::MaterialBrush(OutMaterial, Size));
		}
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Image;
	}
}

FVector2D FPTWheelLook::EntryOffset(int32 Index, int32 InCount, float InRadius)
{
	const float Angle = InCount > 0 ? UE_TWO_PI * Index / InCount : 0.f;
	return FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * InRadius;
}

void FPTWheelLook::Build(UWidgetTree& Tree, UObject& Outer, UOverlay& Root, int32 MaxEntries, FPTOnIndexedButtonClicked OnClicked)
{
	using namespace PTWheelLookPrivate;
	USizeBox* Box = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Box->SetWidthOverride(Size);
	Box->SetHeightOverride(Size);
	if (UOverlaySlot* BoxSlot = Root.AddChildToOverlay(Box))
	{
		BoxSlot->SetHorizontalAlignment(HAlign_Center);
		BoxSlot->SetVerticalAlignment(VAlign_Center);
	}
	UOverlay* Wheel = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Box->AddChild(Wheel);
	const auto AddFill = [Wheel](UWidget* Child)
	{
		if (UOverlaySlot* ChildSlot = Wheel->AddChildToOverlay(Child))
		{
			ChildSlot->SetHorizontalAlignment(HAlign_Fill);
			ChildSlot->SetVerticalAlignment(VAlign_Fill);
		}
	};
	// The ring, its edge, and the wedge of the entry pointed at.
	UMaterialInstanceDynamic* Back = nullptr;
	AddFill(RingImage(Tree, Outer, Size, PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.86f), Hole, Back));
	UMaterialInstanceDynamic* Edge = nullptr;
	UImage* EdgeImage = RingImage(Tree, Outer, Size, PTUIStyle::Cyan(0.3f), 0.497f, Edge);
	AddFill(EdgeImage);
	UMaterialInstanceDynamic* Lit = nullptr;
	UImage* WedgeImage = RingImage(Tree, Outer, Size, PTUIStyle::Gold(0.28f), Hole + 0.005f, Lit);
	Wedge = Lit;
	AddFill(WedgeImage);

	const auto Centered = [Wheel](UWidget* Child)
	{
		if (UOverlaySlot* ChildSlot = Wheel->AddChildToOverlay(Child))
		{
			ChildSlot->SetHorizontalAlignment(HAlign_Center);
			ChildSlot->SetVerticalAlignment(VAlign_Center);
		}
	};
	for (int32 Index = 0; Index < MaxEntries; ++Index)
	{
		UPTIndexedButton* Button = Tree.ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Index, OnClicked);
		Button->SetStyle(ClearButton());
		USizeBox* EntryBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		EntryBox->SetWidthOverride(EntrySize);
		EntryBox->SetHeightOverride(EntrySize);
		UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UBorder* Face = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		Face->SetHorizontalAlignment(HAlign_Center);
		Face->SetVerticalAlignment(VAlign_Center);
		UImage* Picture = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		Picture->SetVisibility(ESlateVisibility::Collapsed);
		Face->SetContent(Picture);
		USizeBox* FaceBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		FaceBox->SetWidthOverride(FaceSize);
		FaceBox->SetHeightOverride(FaceSize);
		FaceBox->AddChild(Face);
		if (UVerticalBoxSlot* FaceSlot = Column->AddChildToVerticalBox(FaceBox))
		{
			FaceSlot->SetHorizontalAlignment(HAlign_Center);
		}
		UTextBlock* Name = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Name->SetJustification(ETextJustify::Center);
		Name->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		PTUIStyle::SetFont(Name, EPTFont::Text, 10, TEXT("SemiBold"));
		if (UVerticalBoxSlot* NameSlot = Column->AddChildToVerticalBox(Name))
		{
			NameSlot->SetHorizontalAlignment(HAlign_Center);
			NameSlot->SetPadding(FMargin(0.f, 5.f, 0.f, 0.f));
		}
		EntryBox->AddChild(Column);
		if (UButtonSlot* Content = Cast<UButtonSlot>(Button->SetContent(EntryBox)))
		{
			Content->SetPadding(FMargin(0.f));
		}
		Centered(Button);
		Buttons.Add(Button);
		Faces.Add(Face);
		Pictures.Add(Picture);
		Names.Add(Name);
	}

	// The middle: what is pointed at.
	UPTIndexedButton* Middle = Tree.ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
	Middle->Setup(CenterIndex, OnClicked);
	Middle->SetStyle(ClearButton());
	UBorder* Disc = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
	Disc->SetBrush(PTUIStyle::Round(PTUIStyle::Hex(0x09, 0x0e, 0x1e, 0.92f), MiddleSize * 0.5f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f));
	Disc->SetHorizontalAlignment(HAlign_Center);
	Disc->SetVerticalAlignment(VAlign_Center);
	USizeBox* DiscBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	DiscBox->SetWidthOverride(MiddleSize);
	DiscBox->SetHeightOverride(MiddleSize);
	DiscBox->AddChild(Disc);
	UVerticalBox* Lines = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Disc->SetContent(Lines);
	const auto Line = [&Tree, Lines](EPTFont Font, int32 Points, const FLinearColor& Colour, FName Weight)
	{
		UTextBlock* Text = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetJustification(ETextJustify::Center);
		Text->SetAutoWrapText(true);
		Text->SetColorAndOpacity(FSlateColor(Colour));
		PTUIStyle::SetFont(Text, Font, Points, Weight);
		if (UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Text))
		{
			LineSlot->SetHorizontalAlignment(HAlign_Center);
			LineSlot->SetPadding(FMargin(10.f, 1.f));
		}
		return Text;
	};
	CenterTop = Line(EPTFont::Mono, 7, PTUIStyle::Label(), TEXT("Bold"));
	CenterName = Line(EPTFont::Display, 15, FLinearColor::White, TEXT("Bold"));
	CenterSub = Line(EPTFont::Text, 9, PTUIStyle::Hex(0xc7, 0xd2, 0xec), TEXT("Medium"));
	if (UButtonSlot* Content = Cast<UButtonSlot>(Middle->SetContent(DiscBox)))
	{
		Content->SetPadding(FMargin(0.f));
	}
	Centered(Middle);
}

void FPTWheelLook::Layout(int32 InCount)
{
	Count = FMath::Clamp(InCount, 0, Buttons.Num());
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		const bool bShown = Index < Count;
		Buttons[Index]->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShown)
		{
			Buttons[Index]->SetRenderTranslation(EntryOffset(Index, Count, Radius));
		}
	}
	Point(INDEX_NONE);
}

void FPTWheelLook::Point(int32 Index)
{
	if (Wedge)
	{
		const bool bOn = Count > 0 && Index >= 0 && Index < Count;
		const float Step = Count > 0 ? 1.f / Count : 1.f;
		Wedge->SetScalarParameterValue(TEXT("Start"), bOn ? Index * Step - Step * 0.5f : 0.f);
		Wedge->SetScalarParameterValue(TEXT("Sweep"), bOn ? Step : 0.f);
	}
	for (int32 Entry = 0; Entry < Faces.Num(); ++Entry)
	{
		// The pointed face gets the gold ring of the canvas.
		Faces[Entry]->SetBrush(PTUIStyle::Round(FaceColours.IsValidIndex(Entry) ? FaceColours[Entry] : PTUIStyle::Ink(), PTWheelLookPrivate::FaceSize * 0.5f,
			Entry == Index ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.12f), Entry == Index ? 4.f : 1.f));
	}
}

void FPTWheelLook::SetEntry(int32 Index, const FText& Name, UTexture2D* Picture, const FLinearColor& Colour, bool bDim)
{
	if (!Faces.IsValidIndex(Index))
	{
		return;
	}
	if (FaceColours.Num() < Faces.Num())
	{
		FaceColours.SetNum(Faces.Num());
	}
	FaceColours[Index] = Colour;
	Faces[Index]->SetBrush(PTUIStyle::Round(Colour, PTWheelLookPrivate::FaceSize * 0.5f, FLinearColor(1.f, 1.f, 1.f, 0.12f), 1.f));
	Names[Index]->SetText(Name);
	Buttons[Index]->SetRenderOpacity(bDim ? 0.45f : 1.f);
	if (Picture)
	{
		PTUIStyle::SetPictureFit(Pictures[Index], Picture, PTWheelLookPrivate::FaceSize * 0.74f);
		Pictures[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Pictures[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void FPTWheelLook::SetCenter(const FText& Top, const FText& Name, const FText& Sub)
{
	CenterTop->SetText(Top.ToUpper());
	CenterName->SetText(Name);
	CenterSub->SetText(Sub);
	CenterSub->SetVisibility(Sub.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
