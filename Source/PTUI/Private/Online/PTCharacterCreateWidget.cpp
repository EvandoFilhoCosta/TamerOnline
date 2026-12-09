// Copyright TamerOnline. All Rights Reserved.

#include "Online/PTCharacterCreateWidget.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTAppearanceStudioWidget.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Common/PTIndexedButton.h"
#include "Framework/PTPlayerController.h"
#include "PTOnlineSubsystem.h"
#include "PTOnlineTypes.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ScrollBox.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PointLightComponent.h"
#include "Components/ScaleBox.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/SlateTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace PTCreatePrivate
{
	// The canvas is drawn at 1600 x 900; the screen is scaled to fit. A canvas size in px is a font size x 0.75 in pt.
	const FVector2D Design(1600.0, 900.0);
	const FVector2D ModelSize(380.0, 532.0);
	// Far from any map, where only the model and its two lights are.
	const FVector StageOrigin(0.0, 0.0, 30000.0);
	constexpr int32 ActionGroup = 100;
	constexpr int32 GroupSize = 1000;
	constexpr int32 SlotGroup = 10;
	constexpr int32 FixedChoiceRows = static_cast<int32>(EPTCreateRow::HairColor) + 1;
	enum EAction : int32 { Roll, Back, Create, TurnLeft, TurnRight };

	FText Text(const FString& Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	const UPTAppearanceCatalog* Catalog()
	{
		return GetDefault<UPTAppearanceSettings>()->GetCatalog();
	}

	const UPTBodyPartCatalog* Parts()
	{
		return GetDefault<UPTAppearanceSettings>()->GetBodyParts();
	}

	const TCHAR* SlotKey(EPTOutfitSlot Slot)
	{
		switch (Slot)
		{
		case EPTOutfitSlot::Hair: return TEXT("Create.Slot.Hair");
		case EPTOutfitSlot::Hat: return TEXT("Create.Slot.Hat");
		case EPTOutfitSlot::Top: return TEXT("Create.Slot.Top");
		case EPTOutfitSlot::Bottom: return TEXT("Create.Slot.Bottom");
		case EPTOutfitSlot::Shoes: return TEXT("Create.Slot.Shoes");
		default: return TEXT("Create.Slot.Accessory");
		}
	}

	FButtonStyle Flat(const FSlateBrush& Normal, const FSlateBrush& Hovered)
	{
		FButtonStyle Style;
		Style.SetNormal(Normal);
		Style.SetHovered(Hovered);
		Style.SetPressed(Hovered);
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	/** ".ch" and ".ch.on" of the canvas. */
	FButtonStyle Chip(bool bOn)
	{
		const FSlateBrush Off = PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f);
		const FSlateBrush On = PTUIStyle::Round(PTUIStyle::Gold(0.12f), 10.f, PTUIStyle::Gold(), 1.f);
		return Flat(bOn ? On : Off, On);
	}

	/** ".sw" and ".sw.on": a colour, with the white and gold ring when it is the chosen one. */
	FButtonStyle Swatch(const FLinearColor& Color, bool bOn)
	{
		const FSlateBrush Brush = PTUIStyle::Round(Color, 12.f, bOn ? PTUIStyle::Gold() : FLinearColor::Transparent, 3.f);
		return Flat(Brush, PTUIStyle::Round(Color, 12.f, FLinearColor::White, 2.f));
	}

	/** ".btn" and ".btn.main"; bLit is the line the gamepad is on. */
	FButtonStyle Action(bool bMain, bool bLit)
	{
		const FLinearColor Outline = bLit ? FLinearColor::White : bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.2f);
		const FSlateBrush Brush = PTUIStyle::Round(bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.06f), 14.f, Outline, bLit ? 2.f : 1.f);
		return Flat(Brush, PTUIStyle::Round(bMain ? PTUIStyle::Gold() : FLinearColor(1.f, 1.f, 1.f, 0.12f), 14.f, FLinearColor::White, 1.f));
	}
}

void UPTCharacterCreateWidget::Setup(int32 InWorldId, TFunction<void(bool bCreated)> InDone)
{
	WorldId = InWorldId;
	Done = MoveTemp(InDone);
}

FString UPTCharacterCreateWidget::NameMessageKey(const FString& Name)
{
	switch (PTOnline::CheckCharacterName(Name))
	{
	case EPTNameCheck::Ok:
		return TEXT("Create.Name.Ok");
	case EPTNameCheck::TooShort:
		return TEXT("Create.Name.Short");
	case EPTNameCheck::TooLong:
		return TEXT("Create.Name.Long");
	default:
		return TEXT("Create.Name.Bad");
	}
}

int32 UPTCharacterCreateWidget::Step(int32 Index, int32 Delta, int32 Count)
{
	return Count > 0 ? ((Index + Delta) % Count + Count) % Count : 0;
}

void UPTCharacterCreateWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// A native widget's tree must exist before Slate is built (the HUD's copy stays collapsed unless asked for).
	BuildLayout();
}

void UPTCharacterCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!Done)
	{
		// Not opened by the login screen: the HUD's copy. It shows itself only when the command line asks to look at it.
		if (!FParse::Param(FCommandLine::Get(), TEXT("PTCreateScreen")))
		{
			SetVisibility(ESlateVisibility::Collapsed);
			return;
		}
		bPreviewOnly = true;
	}
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	const TArray<uint8> Bodies = PTCharacterCreation::Bodies(*Catalog);
	Choice = PTCharacterCreation::DefaultChoice(*Catalog, PTCreatePrivate::Parts(), Bodies.Contains(Catalog->DefaultBodyId) ? Catalog->DefaultBodyId : (Bodies.IsEmpty() ? 0 : Bodies[0]));
	BuildPreview();
	RebuildOptions();
	ApplyChoice();
	RefreshName();
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		FPTUiListHandler Handler;
		Handler.Move = [this](int32 Delta)
		{
			PadRow = Step(PadRow, Delta, PTCreatePrivate::FixedChoiceRows + OfferedSlots.Num() * 2 + 3);
			RebuildOptions();
		};
		Handler.Side = [this](int32 Delta)
		{
			if (PadRow < PTCreatePrivate::FixedChoiceRows)
			{
				ChangeRow(static_cast<EPTCreateRow>(PadRow), Delta);
			}
			else if (PadRow < PTCreatePrivate::FixedChoiceRows + OfferedSlots.Num() * 2)
			{
				ChangeSlotRow(PadRow - PTCreatePrivate::FixedChoiceRows, Delta);
			}
			else
			{
				ChangeRow(static_cast<EPTCreateRow>(static_cast<int32>(EPTCreateRow::Turn) + PadRow - PTCreatePrivate::FixedChoiceRows - OfferedSlots.Num() * 2), Delta);
			}
		};
		Handler.Activate = [this]()
		{
			if (PadRow >= PTCreatePrivate::FixedChoiceRows && PadRow < PTCreatePrivate::FixedChoiceRows + OfferedSlots.Num() * 2)
			{
				ChangeSlotRow(PadRow - PTCreatePrivate::FixedChoiceRows, 1);
				return;
			}
			const EPTCreateRow Row = PadRow < PTCreatePrivate::FixedChoiceRows ? static_cast<EPTCreateRow>(PadRow)
				: static_cast<EPTCreateRow>(static_cast<int32>(EPTCreateRow::Turn) + PadRow - PTCreatePrivate::FixedChoiceRows - OfferedSlots.Num() * 2);
			if (Row == EPTCreateRow::Create)
			{
				Confirm();
			}
			else if (Row == EPTCreateRow::Back)
			{
				Leave(false);
			}
			else if (Row == EPTCreateRow::Name)
			{
				AskName(); // the keys on the screen; left / right still offers the random names
			}
			else
			{
				ChangeRow(Row, 1);
			}
		};
		Owner->PushUiList(this, MoveTemp(Handler));
	}
	if (bPreviewOnly && FParse::Param(FCommandLine::Get(), TEXT("PTCreateShots")))
	{
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, this, &ThisClass::TakeShot, 5.f, true);
	}
}

void UPTCharacterCreateWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShotTimer);
	}
	if (APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer()))
	{
		Owner->PopUiList(this);
	}
	if (Model)
	{
		Model->Destroy();
	}
	if (Capture)
	{
		Capture->Destroy();
	}
	Model = nullptr;
	Capture = nullptr;
	Super::NativeDestruct();
}

void UPTCharacterCreateWidget::BuildLayout()
{
	using namespace PTCreatePrivate;
	if (bBuilt || !WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	bBuilt = true;
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	// The canvas's background is a radial fade from #1a2a4a to #0b0f1a; one colour between the two here.
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
	Backdrop->SetBrushColor(PTUIStyle::Hex(0x0f, 0x17, 0x2b));
	if (UOverlaySlot* BackSlot = Root->AddChildToOverlay(Backdrop))
	{
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Scale->SetStretch(EStretch::ScaleToFit);
	if (UOverlaySlot* ScaleSlot = Root->AddChildToOverlay(Scale))
	{
		ScaleSlot->SetHorizontalAlignment(HAlign_Fill);
		ScaleSlot->SetVerticalAlignment(VAlign_Fill);
	}
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Design.X);
	Size->SetHeightOverride(Design.Y);
	Scale->AddChild(Size);
	Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Size->AddChild(Canvas);

	const auto Place = [this](UWidget* Widget, FVector2D Position, FVector2D WidgetSize, bool bAutoSize)
	{
		UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Widget);
		PanelSlot->SetPosition(Position);
		PanelSlot->SetSize(WidgetSize);
		PanelSlot->SetAutoSize(bAutoSize);
		return PanelSlot;
	};
	const auto MakeText = [this](const FText& Content, EPTFont Font, int32 Points, const FLinearColor& Color, FName Weight = TEXT("SemiBold"))
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Content);
		Block->SetColorAndOpacity(FSlateColor(Color));
		PTUIStyle::SetFont(Block, Font, Points, Weight);
		return Block;
	};
	const auto MakeButton = [this, &MakeText](int32 Code, const FText& Label, const FButtonStyle& Style, const FMargin& Inner, const FLinearColor& Color, int32 Points)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(Code, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(Style);
		UBorder* Pad = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pad->SetBrushColor(FLinearColor::Transparent);
		Pad->SetPadding(Inner);
		Pad->SetContent(MakeText(Label, EPTFont::Text, Points, Color));
		Button->SetContent(Pad);
		return Button;
	};

	RowLabels.SetNum(static_cast<int32>(EPTCreateRow::Count));
	OptionBoxes.SetNum(static_cast<int32>(EPTCreateRow::Count));
	const auto AddLine = [this, &MakeText](UVerticalBox* Column, EPTCreateRow Row, const TCHAR* Key, UWidget* Content)
	{
		UTextBlock* Label = MakeText(Text(Key).ToUpper(), EPTFont::Mono, 8, PTUIStyle::Label(), TEXT("Bold"));
		RowLabels[static_cast<int32>(Row)] = Label;
		if (UVerticalBoxSlot* LabelSlot = Column->AddChildToVerticalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 18.f, 0.f, 8.f));
		}
		Column->AddChildToVerticalBox(Content);
	};
	const auto MakeOptions = [this](EPTCreateRow Row, bool bVertical)
	{
		UPanelWidget* Box = bVertical ? static_cast<UPanelWidget*>(WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()))
			: static_cast<UPanelWidget*>(WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass()));
		if (UWrapBox* Wrap = Cast<UWrapBox>(Box))
		{
			Wrap->SetInnerSlotPadding(FVector2D(8.0, 8.0));
		}
		OptionBoxes[static_cast<int32>(Row)] = Box;
		return Box;
	};

	// --- Left: the title, the name, the body, the skin, the hair ---
	UVerticalBox* Left = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Left, FVector2D(60.0, 118.0), FVector2D(420.0, 700.0), false);
	Left->AddChildToVerticalBox(MakeText(Text(TEXT("Create.Title")).ToUpper(), EPTFont::Display, 39, FLinearColor::White, TEXT("Bold")));

	UHorizontalBox* NameLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	NameBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	NameBox->SetHintText(Text(TEXT("Create.Name.Hint")));
	NameBox->OnTextChanged.AddDynamic(this, &ThisClass::HandleNameChanged);
	FEditableTextBoxStyle NameStyle = NameBox->WidgetStyle;
	const FSlateBrush NameBrush = PTUIStyle::Round(FLinearColor(0.f, 0.f, 0.f, 0.35f), 12.f, PTUIStyle::Hex(0x6b, 0xe0, 0x8f, 0.7f), 2.f);
	NameStyle.SetBackgroundImageNormal(NameBrush);
	NameStyle.SetBackgroundImageHovered(NameBrush);
	NameStyle.SetBackgroundImageFocused(NameBrush);
	NameStyle.SetBackgroundColor(FLinearColor::White);
	NameStyle.SetForegroundColor(FLinearColor::White);
	NameStyle.SetFocusedForegroundColor(FLinearColor::White);
	NameStyle.SetPadding(FMargin(14.f, 0.f));
	NameStyle.TextStyle.SetFont(PTUIStyle::Font(EPTFont::Text, 15));
	NameStyle.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::White));
	NameBox->WidgetStyle = NameStyle;
	USizeBox* NameSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	NameSize->SetHeightOverride(50.f);
	NameSize->AddChild(NameBox);
	if (UHorizontalBoxSlot* NameSlot = NameLine->AddChildToHorizontalBox(NameSize))
	{
		NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		NameSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	}
	if (UHorizontalBoxSlot* RollSlot = NameLine->AddChildToHorizontalBox(MakeButton(ActionGroup * GroupSize + Roll, Text(TEXT("Create.Roll")), Chip(false), FMargin(14.f, 9.f), PTUIStyle::Hex(0xc7, 0xd2, 0xec), 11)))
	{
		RollSlot->SetVerticalAlignment(VAlign_Center);
	}
	AddLine(Left, EPTCreateRow::Name, TEXT("Create.Name"), NameLine);
	NameMessage = MakeText(FText::GetEmpty(), EPTFont::Text, 10, PTUIStyle::HealthGreen());
	if (UVerticalBoxSlot* MessageSlot = Left->AddChildToVerticalBox(NameMessage))
	{
		MessageSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 4.f));
	}
	UTextBlock* Rules = MakeText(Text(TEXT("Create.Name.Rules")), EPTFont::Text, 9, PTUIStyle::Label(), TEXT("Regular"));
	Rules->SetAutoWrapText(true);
	Left->AddChildToVerticalBox(Rules);
	AddLine(Left, EPTCreateRow::Body, TEXT("Create.Body"), MakeOptions(EPTCreateRow::Body, false));
	AddLine(Left, EPTCreateRow::Skin, TEXT("Create.Skin"), MakeOptions(EPTCreateRow::Skin, false));
	AddLine(Left, EPTCreateRow::Hair, TEXT("Create.Hair"), MakeOptions(EPTCreateRow::Hair, false));
	AddLine(Left, EPTCreateRow::HairColor, TEXT("Create.HairColor"), MakeOptions(EPTCreateRow::HairColor, false));

	// --- Middle: the trainer itself (a render of the game's own character), the floor's glow and the turn buttons ---
	UBorder* Floor = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Floor->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.07f), 35.f, PTUIStyle::Gold(0.35f), 2.f));
	Place(Floor, FVector2D(520.0, 640.0), FVector2D(420.0, 70.0), false);
	UImage* Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Model"));
	ModelPicture = Picture;
	Target = NewObject<UTextureRenderTarget2D>(this);
	Target->RenderTargetFormat = RTF_RGBA16f;
	Target->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	Target->InitAutoFormat(static_cast<int32>(ModelSize.X) * 2, static_cast<int32>(ModelSize.Y) * 2);
	// The capture's alpha says where nothing was drawn: M_PT_UI_Capture shows only the trainer over this screen.
	if (UMaterialInstanceDynamic* Material = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Capture))
	{
		Material->SetTextureParameterValue(TEXT("Picture"), Target);
		Picture->SetBrush(PTUIStyle::MaterialBrush(Material, ModelSize.X));
	}
	Picture->SetDesiredSizeOverride(ModelSize);
	Place(Picture, FVector2D(540.0, 150.0), ModelSize, false);
	UHorizontalBox* Turn = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ActionButtons.SetNum(5);
	ActionButtons[TurnLeft] = MakeButton(ActionGroup * GroupSize + TurnLeft, Text(TEXT("Create.TurnLeft")), Chip(false), FMargin(14.f, 9.f), PTUIStyle::Hex(0xc7, 0xd2, 0xec), 11);
	ActionButtons[TurnRight] = MakeButton(ActionGroup * GroupSize + TurnRight, Text(TEXT("Create.TurnRight")), Chip(false), FMargin(14.f, 9.f), PTUIStyle::Hex(0xc7, 0xd2, 0xec), 11);
	Turn->AddChildToHorizontalBox(ActionButtons[TurnLeft]);
	if (UHorizontalBoxSlot* RightSlot = Turn->AddChildToHorizontalBox(ActionButtons[TurnRight]))
	{
		RightSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	}
	UCanvasPanelSlot* TurnSlot = Place(Turn, FVector2D(730.0, 730.0), FVector2D::ZeroVector, true);
	TurnSlot->SetAlignment(FVector2D(0.5, 0.0));

	// --- Right: each starter piece and its colour, and the note ---
	UVerticalBox* Right = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Right, FVector2D(Design.X - 60.0 - 380.0, 132.0), FVector2D(380.0, 620.0), false);
	// Several pieces, each with its colours: more than the column holds, so it scrolls (wheel, drag on touch).
	SlotRowsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UScrollBox* SlotScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	SlotScroll->AddChild(SlotRowsBox);
	USizeBox* SlotScrollSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SlotScrollSize->SetHeightOverride(520.f);
	SlotScrollSize->AddChild(SlotScroll);
	Right->AddChildToVerticalBox(SlotScrollSize);
	UBorder* Note = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Note->SetBrush(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.04f), 14.f));
	Note->SetPadding(FMargin(14.f));
	UTextBlock* NoteText = MakeText(Text(TEXT("Create.Note")), EPTFont::Text, 10, PTUIStyle::Hex(0xc7, 0xd2, 0xec), TEXT("Regular"));
	NoteText->SetAutoWrapText(true);
	Note->SetContent(NoteText);
	if (UVerticalBoxSlot* NoteSlot = Right->AddChildToVerticalBox(Note))
	{
		NoteSlot->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
	}

	// --- Bottom: what went wrong (left), back and create (right) ---
	Status = MakeText(FText::GetEmpty(), EPTFont::Text, 11, PTUIStyle::Danger());
	Place(Status, FVector2D(60.0, 826.0), FVector2D(700.0, 30.0), false);
	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ActionButtons[Back] = MakeButton(ActionGroup * GroupSize + Back, Text(TEXT("Create.Back")), Action(false, false), FMargin(22.f, 14.f), PTUIStyle::Hex(0xf1, 0xf3, 0xf8), 12);
	ActionButtons[Create] = MakeButton(ActionGroup * GroupSize + Create, Text(TEXT("Create.Confirm")), Action(true, false), FMargin(22.f, 14.f), PTUIStyle::Hex(0x1d, 0x15, 0x00), 12);
	Buttons->AddChildToHorizontalBox(ActionButtons[Back]);
	if (UHorizontalBoxSlot* CreateSlot = Buttons->AddChildToHorizontalBox(ActionButtons[Create]))
	{
		CreateSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	}
	UCanvasPanelSlot* ButtonsSlot = Place(Buttons, FVector2D(Design.X - 60.0, Design.Y - 44.0), FVector2D::ZeroVector, true);
	ButtonsSlot->SetAlignment(FVector2D(1.0, 1.0));
}

void UPTCharacterCreateWidget::BuildPreview()
{
	using namespace PTCreatePrivate;
	UWorld* World = GetWorld();
	if (Model || !World || !Target)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Model = World->SpawnActor<APTAppearancePreviewActor>(StageOrigin, FRotator::ZeroRotator, Params);
	Capture = World->SpawnActor<ASceneCapture2D>(StageOrigin + FVector(430.0, 0.0, 0.0), FRotator(0.0, 180.0, 0.0), Params);
	if (!Model || !Capture)
	{
		return;
	}
	Model->GetCharacterMovement()->DisableMovement();
	USceneCaptureComponent2D* Camera = Capture->GetCaptureComponent2D();
	Camera->TextureTarget = Target;
	// Scene colour with the alpha of what was drawn: the screen's own background shows around the trainer.
	Camera->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->ShowOnlyActors = { Model };
	Camera->FOVAngle = 20.f;
	Camera->bCaptureEveryFrame = true;
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetFog(false);
	const auto AddLight = [this](const FVector& Offset, float Intensity)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(Capture);
		Light->SetupAttachment(Capture->GetRootComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Unitless);
		Light->SetIntensity(Intensity);
		Light->SetAttenuationRadius(1500.f);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		Light->SetWorldLocation(StageOrigin + Offset);
	};
	AddLight(FVector(300.0, -220.0, 160.0), 9000.f);
	AddLight(FVector(260.0, 260.0, 20.0), 4000.f);
}

void UPTCharacterCreateWidget::RebuildOptions()
{
	using namespace PTCreatePrivate;
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog || !bBuilt)
	{
		return;
	}
	const UPTBodyPartCatalog* Parts = PTCreatePrivate::Parts();
	const auto Box = [this](EPTCreateRow Row)
	{
		UPanelWidget* Panel = OptionBoxes[static_cast<int32>(Row)];
		Panel->ClearChildren();
		return Panel;
	};
	const auto Code = [](EPTCreateRow Row, int32 Index) { return static_cast<int32>(Row) * GroupSize + Index; };
	const auto MakeChip = [this](int32 ChipCode, const FText& Label, bool bOn)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(ChipCode, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(Chip(bOn));
		UBorder* Pad = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pad->SetBrushColor(FLinearColor::Transparent);
		Pad->SetPadding(FMargin(14.f, 9.f));
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Label);
		Block->SetColorAndOpacity(FSlateColor(bOn ? FLinearColor::White : PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
		PTUIStyle::SetFont(Block, EPTFont::Text, 11);
		Pad->SetContent(Block);
		Button->SetContent(Pad);
		return Button;
	};
	const auto MakeSwatch = [this](int32 SwatchCode, const FLinearColor& Color, bool bOn)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
		Button->Setup(SwatchCode, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
		Button->SetStyle(Swatch(Color, bOn));
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(40.f);
		Size->SetHeightOverride(40.f);
		Button->SetContent(Size);
		return Button;
	};

	UPanelWidget* Bodies = Box(EPTCreateRow::Body);
	for (const uint8 BodyId : PTCharacterCreation::Bodies(*Catalog))
	{
		const FPTBodyEntry* Body = Catalog->FindBody(BodyId);
		const FText Name = Body && !Body->DisplayName.IsEmpty() ? Body->DisplayName : FText::Format(Text(TEXT("Create.Body.Number")), FText::AsNumber(BodyId));
		Bodies->AddChild(MakeChip(Code(EPTCreateRow::Body, BodyId), Name, BodyId == Choice.BodyId));
	}
	UPanelWidget* Skins = Box(EPTCreateRow::Skin);
	for (int32 Index = 0; Index < Catalog->SkinPalette.Num(); ++Index)
	{
		Skins->AddChild(MakeSwatch(Code(EPTCreateRow::Skin, Index), Catalog->SkinPalette[Index], Index == Choice.SkinTone));
	}
	UPanelWidget* Hairs = Box(EPTCreateRow::Hair);
	const TArray<uint8> HairIds = PTCharacterCreation::HairParts(Parts, Choice.BodyId);
	for (int32 Index = 0; Index < HairIds.Num(); ++Index)
	{
		const FText Name = HairIds[Index] == 0 ? Text(TEXT("Create.Hair.None")) : FText::Format(Text(TEXT("Create.Hair.Number")), FText::AsNumber(Index + 1));
		Hairs->AddChild(MakeChip(Code(EPTCreateRow::Hair, HairIds[Index]), Name, HairIds[Index] == Choice.HairPart));
	}
	UPanelWidget* HairColors = Box(EPTCreateRow::HairColor);
	for (int32 Index = 0; Parts && Index < Parts->HairPalette.Num(); ++Index)
	{
		HairColors->AddChild(MakeSwatch(Code(EPTCreateRow::HairColor, Index), Parts->HairPalette[Index], Index == Choice.HairColor));
	}
	// A line with nothing to choose (one hair, no palette) is not shown.
	const bool bHairs = HairIds.Num() > 1;
	const bool bHairColors = Parts && Parts->HairPalette.Num() > 1;
	OptionBoxes[static_cast<int32>(EPTCreateRow::Hair)]->SetVisibility(bHairs ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	RowLabels[static_cast<int32>(EPTCreateRow::Hair)]->SetVisibility(bHairs ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	OptionBoxes[static_cast<int32>(EPTCreateRow::HairColor)]->SetVisibility(bHairColors ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	RowLabels[static_cast<int32>(EPTCreateRow::HairColor)]->SetVisibility(bHairColors ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	RebuildSlotRows();

	// The line the gamepad is on: its label in gold, or the lit button for the lines that are only a button.
	for (int32 Row = 0; Row < RowLabels.Num(); ++Row)
	{
		if (RowLabels[Row])
		{
			RowLabels[Row]->SetColorAndOpacity(FSlateColor(FixedNavigationRow(static_cast<EPTCreateRow>(Row)) == PadRow ? PTUIStyle::Gold() : PTUIStyle::Label()));
		}
	}
	const bool bTurn = PadRow == FixedNavigationRow(EPTCreateRow::Turn);
	ActionButtons[TurnLeft]->SetStyle(Chip(bTurn));
	ActionButtons[TurnRight]->SetStyle(Chip(bTurn));
	ActionButtons[Create]->SetStyle(Action(true, PadRow == FixedNavigationRow(EPTCreateRow::Create)));
	ActionButtons[Back]->SetStyle(Action(false, PadRow == FixedNavigationRow(EPTCreateRow::Back)));
}

void UPTCharacterCreateWidget::RebuildSlotRows()
{
	using namespace PTCreatePrivate;
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog || !SlotRowsBox)
	{
		return;
	}
	SlotRowsBox->ClearChildren();
	SlotOptionBoxes.Reset();
	SlotRowLabels.Reset();
	OfferedSlots.Reset();
	const TArray<FPTCreationSlot> Slots = PTCharacterCreation::Slots(*Catalog, Choice.BodyId);
	PadRow = FMath::Min(PadRow, FixedChoiceRows + Slots.Num() * 2 + 2);
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FPTCreationSlot& Offered = Slots[SlotIndex];
		OfferedSlots.Add(Offered.Slot);
		for (int32 Line = 0; Line < 2; ++Line)
		{
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Text(Line == 0 ? SlotKey(Offered.Slot) : TEXT("Create.SlotColor")).ToUpper());
			Label->SetColorAndOpacity(FSlateColor(PadRow == FixedChoiceRows + SlotIndex * 2 + Line ? PTUIStyle::Gold() : PTUIStyle::Label()));
			PTUIStyle::SetFont(Label, EPTFont::Mono, 8, TEXT("Bold"));
			SlotRowLabels.Add(Label);
			if (UVerticalBoxSlot* LabelSlot = SlotRowsBox->AddChildToVerticalBox(Label))
			{
				LabelSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 6.f));
			}
			UWrapBox* Options = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
			Options->SetInnerSlotPadding(FVector2D(8.0, 8.0));
			SlotOptionBoxes.Add(Options);
			SlotRowsBox->AddChildToVerticalBox(Options);
		}

		UPanelWidget* Pieces = SlotOptionBoxes[SlotIndex * 2];
		const uint16 Chosen = Choice.Outfits[static_cast<int32>(Offered.Slot)];
		for (int32 Index = 0; Index < Offered.OutfitIds.Num(); ++Index)
		{
			const uint16 OutfitId = Offered.OutfitIds[Index];
			const UPTOutfitDefinition* Outfit = Catalog->FindOutfit(OutfitId);
			const FText Name = OutfitId == 0 ? Text(TEXT("Create.None"))
				: (Outfit && !Outfit->DisplayName.IsEmpty() ? Outfit->DisplayName : FText::AsNumber(OutfitId));
			UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Button->Setup((SlotGroup + SlotIndex * 2) * GroupSize + Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Button->SetStyle(Chip(OutfitId == Chosen));
			UBorder* Pad = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Pad->SetBrushColor(FLinearColor::Transparent);
			Pad->SetPadding(FMargin(14.f, 9.f));
			UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Block->SetText(Name);
			Block->SetColorAndOpacity(FSlateColor(OutfitId == Chosen ? FLinearColor::White : PTUIStyle::Hex(0xc7, 0xd2, 0xec)));
			PTUIStyle::SetFont(Block, EPTFont::Text, 11);
			Pad->SetContent(Block);
			Button->SetContent(Pad);
			Pieces->AddChild(Button);
		}

		UPanelWidget* Colors = SlotOptionBoxes[SlotIndex * 2 + 1];
		const EPTAppearanceRegion Region = PTCharacterCreation::RegionForSlot(Offered.Slot);
		const uint8 ChosenColor = Choice.Dye[static_cast<int32>(Region)];
		for (const uint8 Color : PTCharacterCreation::ShownColours(*Catalog, Region))
		{
			UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Button->Setup((SlotGroup + SlotIndex * 2 + 1) * GroupSize + Color, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Button->SetStyle(Swatch(Catalog->DyePalette[Color], Color == ChosenColor));
			USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Size->SetWidthOverride(40.f);
			Size->SetHeightOverride(40.f);
			Button->SetContent(Size);
			Colors->AddChild(Button);
		}
	}
}

int32 UPTCharacterCreateWidget::FixedNavigationRow(EPTCreateRow Row) const
{
	const int32 Value = static_cast<int32>(Row);
	return Value < PTCreatePrivate::FixedChoiceRows ? Value
		: PTCreatePrivate::FixedChoiceRows + OfferedSlots.Num() * 2 + Value - static_cast<int32>(EPTCreateRow::Turn);
}

void UPTCharacterCreateWidget::AskName()
{
	APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	if (!Owner || !NameBox)
	{
		return;
	}
	FPTDialogue Box;
	Box.Body = PTCreatePrivate::Text(TEXT("Create.Name.Ask"));
	Box.bAskText = true;
	Box.TextHint = PTCreatePrivate::Text(TEXT("Create.Name.Hint"));
	Box.TextMaxLen = PTOnline::MaxNameLength;
	Box.Options = { PTCreatePrivate::Text(TEXT("Create.Name.Done")) };
	Box.InitialText = NameBox->GetText().ToString();
	Owner->OpenDialogue(Box, [WeakThis = TWeakObjectPtr<UPTCharacterCreateWidget>(this)](int32 Pick)
	{
		UPTCharacterCreateWidget* Screen = WeakThis.Get();
		const APTPlayerController* PickOwner = Screen ? Cast<APTPlayerController>(Screen->GetOwningPlayer()) : nullptr;
		if (Screen && PickOwner && Screen->NameBox)
		{
			Screen->NameBox->SetText(FText::FromString(PickOwner->GetDialogueText().TrimStartAndEnd()));
			Screen->RefreshName(); // the same check as typing it with a keyboard
		}
	});
}

FReply UPTCharacterCreateWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && ModelPicture && Model
		&& ModelPicture->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		bTurning = true;
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPTCharacterCreateWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bTurning && Model)
	{
		Yaw = FRotator::NormalizeAxis(Yaw - InMouseEvent.GetCursorDelta().X * GetDefault<UPTCharacterCreateSettings>()->DragDegreesPerPixel);
		Model->SetActorRotation(FRotator(0.0, Yaw, 0.0));
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UPTCharacterCreateWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bTurning)
	{
		bTurning = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UPTCharacterCreateWidget::ApplyChoice()
{
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog || !Model)
	{
		return;
	}
	Model->Appearance->ServerSetAppearance(PTCharacterCreation::MakeAppearance(*Catalog, PTCreatePrivate::Parts(), Choice));
	Model->SetActorRotation(FRotator(0.0, Yaw, 0.0));
}

void UPTCharacterCreateWidget::RefreshName()
{
	if (!NameBox || !NameMessage)
	{
		return;
	}
	const FString Name = NameBox->GetText().ToString();
	const FString Key = NameMessageKey(Name);
	NameMessage->SetText(Name.IsEmpty() ? FText::GetEmpty() : PTCreatePrivate::Text(Key));
	NameMessage->SetColorAndOpacity(FSlateColor(Key == TEXT("Create.Name.Ok") ? PTUIStyle::HealthGreen() : PTUIStyle::Hex(0xff, 0x8f, 0x8f)));
	ActionButtons[PTCreatePrivate::Create]->SetRenderOpacity(Key == TEXT("Create.Name.Ok") ? 1.f : 0.4f);
}

void UPTCharacterCreateWidget::HandleNameChanged(const FText& Text)
{
	RefreshName();
}

void UPTCharacterCreateWidget::HandleClicked(int32 Code)
{
	using namespace PTCreatePrivate;
	const int32 Group = Code / GroupSize;
	const int32 Index = Code % GroupSize;
	if (Group == ActionGroup)
	{
		switch (Index)
		{
		case Roll:
			ChangeRow(EPTCreateRow::Name, 1);
			break;
		case Back:
			Leave(false);
			break;
		case Create:
			Confirm();
			break;
		case TurnLeft:
			ChangeRow(EPTCreateRow::Turn, -1);
			break;
		default:
			ChangeRow(EPTCreateRow::Turn, 1);
			break;
		}
		return;
	}
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog)
	{
		return;
	}
	if (Group >= SlotGroup && Group < SlotGroup + OfferedSlots.Num() * 2)
	{
		const int32 Row = Group - SlotGroup;
		const int32 SlotIndex = Row / 2;
		const EPTOutfitSlot SlotKind = OfferedSlots[SlotIndex];
		if (Row % 2 == 0)
		{
			const TArray<FPTCreationSlot> Slots = PTCharacterCreation::Slots(*Catalog, Choice.BodyId);
			if (Slots.IsValidIndex(SlotIndex) && Slots[SlotIndex].OutfitIds.IsValidIndex(Index))
			{
				Choice.Outfits[static_cast<int32>(SlotKind)] = Slots[SlotIndex].OutfitIds[Index];
			}
		}
		else
		{
			const EPTAppearanceRegion Region = PTCharacterCreation::RegionForSlot(SlotKind);
			if (PTCharacterCreation::Colours(*Catalog, Region).Contains(static_cast<uint8>(Index)))
			{
				Choice.Dye[static_cast<int32>(Region)] = static_cast<uint8>(Index);
			}
		}
		RebuildOptions();
		ApplyChoice();
		return;
	}
	switch (static_cast<EPTCreateRow>(Group))
	{
	case EPTCreateRow::Body:
		if (Index != Choice.BodyId)
		{
			// A new body starts from its own defaults; the skin and the hair colour are kept.
			FPTCreationChoice Next = PTCharacterCreation::DefaultChoice(*Catalog, PTCreatePrivate::Parts(), static_cast<uint8>(Index));
			Next.SkinTone = Choice.SkinTone;
			Next.HairColor = Choice.HairColor;
			Choice = Next;
		}
		break;
	case EPTCreateRow::Skin:
		Choice.SkinTone = static_cast<uint8>(Index);
		break;
	case EPTCreateRow::Hair:
		Choice.HairPart = static_cast<uint8>(Index);
		break;
	case EPTCreateRow::HairColor:
		Choice.HairColor = static_cast<uint8>(Index);
		break;
	default:
		break;
	}
	RebuildOptions();
	ApplyChoice();
}

void UPTCharacterCreateWidget::ChangeRow(EPTCreateRow Row, int32 Delta)
{
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (!Catalog)
	{
		return;
	}
	const UPTBodyPartCatalog* Parts = PTCreatePrivate::Parts();
	const auto Code = [](EPTCreateRow OfRow, int32 Index) { return static_cast<int32>(OfRow) * PTCreatePrivate::GroupSize + Index; };
	switch (Row)
	{
	case EPTCreateRow::Name:
	{
		const TArray<FString>& Names = GetDefault<UPTCharacterCreateSettings>()->RandomNames;
		if (!Names.IsEmpty() && NameBox)
		{
			NameIndex = NameIndex == INDEX_NONE ? FMath::RandHelper(Names.Num()) : Step(NameIndex, Delta, Names.Num());
			NameBox->SetText(FText::FromString(Names[NameIndex]));
			RefreshName();
		}
		break;
	}
	case EPTCreateRow::Body:
	{
		const TArray<uint8> Bodies = PTCharacterCreation::Bodies(*Catalog);
		if (!Bodies.IsEmpty())
		{
			HandleClicked(Code(Row, Bodies[Step(Bodies.IndexOfByKey(Choice.BodyId), Delta, Bodies.Num())]));
		}
		break;
	}
	case EPTCreateRow::Skin:
		HandleClicked(Code(Row, Step(Choice.SkinTone, Delta, Catalog->SkinPalette.Num())));
		break;
	case EPTCreateRow::Hair:
	{
		const TArray<uint8> Hairs = PTCharacterCreation::HairParts(Parts, Choice.BodyId);
		HandleClicked(Code(Row, Hairs[Step(Hairs.IndexOfByKey(Choice.HairPart), Delta, Hairs.Num())]));
		break;
	}
	case EPTCreateRow::HairColor:
		if (Parts)
		{
			HandleClicked(Code(Row, Step(Choice.HairColor, Delta, Parts->HairPalette.Num())));
		}
		break;
	case EPTCreateRow::Turn:
		Yaw = FRotator::NormalizeAxis(Yaw + Delta * GetDefault<UPTCharacterCreateSettings>()->TurnStep);
		ApplyChoice();
		break;
	default:
		break;
	}
}

void UPTCharacterCreateWidget::ChangeSlotRow(int32 Row, int32 Delta)
{
	using namespace PTCreatePrivate;
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	const int32 SlotIndex = Row / 2;
	if (!Catalog || !OfferedSlots.IsValidIndex(SlotIndex))
	{
		return;
	}
	const EPTOutfitSlot SlotKind = OfferedSlots[SlotIndex];
	if (Row % 2 == 0)
	{
		const TArray<FPTCreationSlot> Slots = PTCharacterCreation::Slots(*Catalog, Choice.BodyId);
		if (Slots.IsValidIndex(SlotIndex))
		{
			const TArray<uint16>& Ids = Slots[SlotIndex].OutfitIds;
			const int32 Next = Step(Ids.IndexOfByKey(Choice.Outfits[static_cast<int32>(SlotKind)]), Delta, Ids.Num());
			HandleClicked((SlotGroup + Row) * GroupSize + Next);
		}
	}
	else
	{
		const EPTAppearanceRegion Region = PTCharacterCreation::RegionForSlot(SlotKind);
		const TArray<uint8> Colors = PTCharacterCreation::ShownColours(*Catalog, Region);
		const int32 Next = Step(Colors.IndexOfByKey(Choice.Dye[static_cast<int32>(Region)]), Delta, Colors.Num());
		if (Colors.IsValidIndex(Next))
		{
			HandleClicked((SlotGroup + Row) * GroupSize + Colors[Next]);
		}
	}
}

void UPTCharacterCreateWidget::Confirm()
{
	const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
	if (bBusy || !Catalog || !NameBox)
	{
		return;
	}
	const FString Name = NameBox->GetText().ToString();
	const FString NameKey = NameMessageKey(Name);
	if (NameKey != TEXT("Create.Name.Ok"))
	{
		Status->SetText(PTCreatePrivate::Text(Name.IsEmpty() ? FString(TEXT("Create.Name.Short")) : NameKey));
		return;
	}
	const FPTAppearance Look = PTCharacterCreation::MakeAppearance(*Catalog, PTCreatePrivate::Parts(), Choice);
	UPTOnlineSubsystem* Online = UPTOnlineSubsystem::Get(this);
	if (bPreviewOnly || !Online)
	{
		UE_LOG(LogPTUI, Display, TEXT("Character creation (look only, nothing sent): \"%s\" %s"), *Name, *Look.ToString());
		return;
	}
	bBusy = true;
	Status->SetText(FText::GetEmpty());
	Online->CreateCharacterWithAppearance(WorldId, Name, Look, [WeakThis = TWeakObjectPtr<ThisClass>(this)](bool bOk, const FString& Error)
	{
		ThisClass* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		Self->bBusy = false;
		if (bOk)
		{
			Self->Leave(true);
		}
		else
		{
			// A refused name (taken, not allowed) is fixed right away: the box gets the keyboard back (F14 of 18/10).
			Self->Status->SetText(PTCreatePrivate::Text(Error));
			Self->NameBox->SetKeyboardFocus();
		}
	});
}

void UPTCharacterCreateWidget::Leave(bool bCreated)
{
	if (bPreviewOnly)
	{
		return;
	}
	TFunction<void(bool)> Then = MoveTemp(Done);
	Done = nullptr;
	RemoveFromParent();
	if (Then)
	{
		Then(bCreated);
	}
}

void UPTCharacterCreateWidget::TakeShot()
{
	// -PTCreateShots: three pictures of the screen (the default, the other body, another set of clothes and a turn),
	// local only, then the game closes.
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Screenshots/TamerOnline_Local/CharCreate");
	// -PTNpcShots: instead, the model wears each NPC look of the catalog in turn (a picture each, "npc_<key>.png"):
	// the same rule the NPCs use, seen from close.
	if (FParse::Param(FCommandLine::Get(), TEXT("PTNpcShots")))
	{
		const UPTAppearanceCatalog* Catalog = PTCreatePrivate::Catalog();
		const int32 Index = Shot / 3;
		if (!Catalog || !Catalog->NpcLooks.IsValidIndex(Index) || !Model)
		{
			FPlatformMisc::RequestExit(false);
		}
		else if (Shot % 3 == 0)
		{
			Model->Appearance->ServerSetAppearance(PTCharacterCreation::MakeNpcAppearance(*Catalog, PTCreatePrivate::Parts(), Catalog->NpcLooks[Index]));
		}
		else if (Shot % 3 == 1)
		{
			// Three steps per NPC: the look, then its own stance (the model is a character, whose animation blueprint
			// would idle its own way once the look is built), then the picture.
			if (UAnimSequenceBase* Stance = Catalog->NpcLooks[Index].Idle.LoadSynchronous())
			{
				Model->GetMesh()->PlayAnimation(Stance, /*bLooping*/ true);
			}
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("npc_%s.png"), *Catalog->NpcLooks[Index].Key.ToString()), true, false);
		}
		++Shot;
		return;
	}
	if (Shot % 2 == 0)
	{
		FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("%d.png"), Shot / 2), true, false);
	}
	else if (Shot == 1)
	{
		ChangeRow(EPTCreateRow::Body, 1);
		ChangeRow(EPTCreateRow::Name, 1);
	}
	else if (Shot == 3)
	{
		ChangeSlotRow(0, 1);
		ChangeSlotRow(8, 1); // the glasses' line, where the catalog has one (2026-10-14)
		ChangeRow(EPTCreateRow::Hair, 1);
		ChangeRow(EPTCreateRow::HairColor, 2);
		ChangeRow(EPTCreateRow::Skin, 2);
		ChangeRow(EPTCreateRow::Turn, 1);
	}
	else
	{
		UE_LOG(LogPTUI, Display, TEXT("Character creation shots finished"));
		FPlatformMisc::RequestExit(false);
	}
	++Shot;
}
