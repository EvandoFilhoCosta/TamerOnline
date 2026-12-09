// Copyright TamerOnline. All Rights Reserved.

#include "Social/PTPartyPanelWidget.h"
#include "AbilitySystemComponent.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTSpeciesData.h"
#include "EngineUtils.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace PTPartyPanelPrivate
{
	FText UI(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, Key);
	}

	float HealthOf(const UAbilitySystemComponent* ASC)
	{
		const float Max = ASC ? ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()) : 0.f;
		return Max > 0.f ? FMath::Clamp(ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()) / Max, 0.f, 1.f) : -1.f;
	}

	UProgressBar* MakeBar(UWidgetTree& Tree, const FLinearColor& Fill)
	{
		UProgressBar* Bar = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle Style;
		Style.SetBackgroundImage(PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.08f), 2.f));
		Style.SetFillImage(PTUIStyle::Round(FLinearColor::White, 2.f));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(Fill);
		return Bar;
	}
}

FText UPTPartyPanelWidget::TagOf(const FPTPartyPanelLine& Line)
{
	if (Line.SpeciesId == 0)
	{
		return PTPartyPanelPrivate::UI(TEXT("Party.Panel.NoCreature"));
	}
	return FText::Format(PTPartyPanelPrivate::UI(Line.bLeader ? TEXT("Party.Panel.Leader") : TEXT("Party.Panel.Level")), FText::AsNumber(Line.Level));
}

FLinearColor UPTPartyPanelWidget::HealthColor(float Fraction)
{
	return Fraction > 0.5f ? PTUIStyle::HealthGreen() : Fraction > 0.2f ? PTUIStyle::Gold() : PTUIStyle::Hex(0xff, 0x6b, 0x6b);
}

TArray<FPTPartyPanelLine> UPTPartyPanelWidget::GatherLines() const
{
	TArray<FPTPartyPanelLine> Lines;
	const APTPlayerController* Owner = Cast<APTPlayerController>(GetOwningPlayer());
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!Owner || !GameState || !Owner->PlayerState)
	{
		return Lines;
	}
	const TArray<FString>& Names = Owner->GetPartyNames(); // the leader first
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		if (Names[Index] == Owner->PlayerState->GetPlayerName())
		{
			continue; // the panel shows the others
		}
		FPTPartyPanelLine& Line = Lines.AddDefaulted_GetRef();
		Line.Name = Names[Index];
		Line.bLeader = Index == 0;
		const APTPlayerState* Member = nullptr;
		for (APlayerState* Each : GameState->PlayerArray)
		{
			if (Each && Each->GetPlayerName() == Names[Index])
			{
				Member = Cast<APTPlayerState>(Each);
				break;
			}
		}
		if (!Member)
		{
			continue;
		}
		Line.Level = Member->GetTrainerLevel();
		Line.SpeciesId = Member->GetOutSpecies();
		Line.TrainerHealth = PTPartyPanelPrivate::HealthOf(Member->GetAbilitySystemComponent());
		// Its creature, when its body is in sight on this machine.
		for (TActorIterator<APTCreatureCharacter> It(World); It && Line.SpeciesId != 0; ++It)
		{
			const APawn* Trainer = It->IsPartner() ? It->GetPartnerTrainer() : nullptr;
			if (Trainer && Trainer->GetPlayerState() == Member)
			{
				Line.CreatureHealth = PTPartyPanelPrivate::HealthOf(It->GetAbilitySystemComponent());
				break;
			}
		}
	}
	return Lines;
}

void UPTPartyPanelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTPartyPanelWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = Root;
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Header = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Header->SetText(PTPartyPanelPrivate::UI(TEXT("Party.Panel.Header")));
	Header->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0x93, 0xa3, 0xc7)));
	PTUIStyle::SetFont(Header, EPTFont::Mono, 7, TEXT("Bold"));
	if (UVerticalBoxSlot* HeaderSlot = Column->AddChildToVerticalBox(Header))
	{
		HeaderSlot->SetPadding(FMargin(4.f, 0.f, 0.f, 6.f));
	}
	List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChildToVerticalBox(List);
	// Top left, as screen 2.1 draws it (left 22, top 22).
	if (UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column))
	{
		ColumnSlot->SetHorizontalAlignment(HAlign_Left);
		ColumnSlot->SetVerticalAlignment(VAlign_Top);
		ColumnSlot->SetPadding(FMargin(22.f, 22.f, 0.f, 0.f));
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

UPTPartyPanelWidget::FRow& UPTPartyPanelWidget::RowAt(int32 Index)
{
	while (Rows.Num() <= Index)
	{
		FRow& Row = Rows.AddDefaulted_GetRef();
		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(232.f);
		Row.Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Card->SetBrush(PTUIStyle::GlassPanel(12.f, FLinearColor(1.f, 1.f, 1.f, 0.1f)));
		Row.Card->SetPadding(FMargin(10.f, 8.f));
		CardSize->SetContent(Row.Card);
		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row.Card->SetContent(Line);
		USizeBox* PictureSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		PictureSize->SetWidthOverride(32.f);
		PictureSize->SetHeightOverride(32.f);
		Row.Picture = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Row.PictureMaterial = PTUIStyle::MakeMaterial(this, EPTUIMaterial::Circle);
		PictureSize->SetContent(Row.Picture);
		Line->AddChildToHorizontalBox(PictureSize);
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		if (UHorizontalBoxSlot* TextsSlot = Line->AddChildToHorizontalBox(Texts))
		{
			TextsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextsSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
			TextsSlot->SetVerticalAlignment(VAlign_Center);
		}
		UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row.Name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		PTUIStyle::SetFont(Row.Name, EPTFont::Text, 9, TEXT("Bold"));
		Row.Name->SetColorAndOpacity(FSlateColor(PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
		if (UHorizontalBoxSlot* NameSlot = Top->AddChildToHorizontalBox(Row.Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		Row.Tag = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		PTUIStyle::SetFont(Row.Tag, EPTFont::Mono, 7, TEXT("Bold"));
		if (UHorizontalBoxSlot* TagSlot = Top->AddChildToHorizontalBox(Row.Tag))
		{
			TagSlot->SetVerticalAlignment(VAlign_Center);
		}
		Texts->AddChildToVerticalBox(Top);
		// The trainer's 2 px orange line, then the creature's 4 px bar.
		USizeBox* TrainerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		TrainerSize->SetHeightOverride(2.f);
		Row.TrainerBar = PTPartyPanelPrivate::MakeBar(*WidgetTree, PTUIStyle::Hex(0xff, 0x9a, 0x5a));
		TrainerSize->SetContent(Row.TrainerBar);
		if (UVerticalBoxSlot* TrainerSlot = Texts->AddChildToVerticalBox(TrainerSize))
		{
			TrainerSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
		USizeBox* CreatureSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CreatureSize->SetHeightOverride(4.f);
		Row.CreatureBar = PTPartyPanelPrivate::MakeBar(*WidgetTree, PTUIStyle::HealthGreen());
		CreatureSize->SetContent(Row.CreatureBar);
		if (UVerticalBoxSlot* CreatureSlot = Texts->AddChildToVerticalBox(CreatureSize))
		{
			CreatureSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
		if (UVerticalBoxSlot* CardSlot = List->AddChildToVerticalBox(CardSize))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}
	}
	return Rows[Index];
}

void UPTPartyPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// An ExtraWidgets entry: the controller registers it (hidden behind a full screen) when it adds it.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(Timer, this, &ThisClass::Refresh, 0.25f, /*bLoop*/ true);
	}
	Refresh();
}

void UPTPartyPanelWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPTPartyPanelWidget::Refresh()
{
	const TArray<FPTPartyPanelLine> Lines = GatherLines();
	SetVisibility(Lines.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	for (int32 Index = 0; Index < FMath::Max(Lines.Num(), Rows.Num()); ++Index)
	{
		if (!Lines.IsValidIndex(Index))
		{
			Rows[Index].Card->GetParent()->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FPTPartyPanelLine& Line = Lines[Index];
		FRow& Row = RowAt(Index);
		Row.Card->GetParent()->SetVisibility(ESlateVisibility::HitTestInvisible);
		Row.Name->SetText(FText::AsCultureInvariant(Line.Name));
		Row.Tag->SetText(TagOf(Line));
		Row.Tag->SetColorAndOpacity(FSlateColor(Line.SpeciesId == 0 ? PTUIStyle::Hex(0xff, 0x8f, 0x8f) : Line.bLeader ? PTUIStyle::Gold() : PTUIStyle::Hex(0x93, 0xa3, 0xc7)));
		// A member with nothing out is a target (combate.md §8): the canvas's red border.
		Row.Card->SetBrush(PTUIStyle::GlassPanel(12.f, Line.SpeciesId == 0 ? PTUIStyle::Hex(0xff, 0x5c, 0x7a, 0.6f) : FLinearColor(1.f, 1.f, 1.f, 0.1f)));
		Row.TrainerBar->SetPercent(FMath::Max(Line.TrainerHealth, 0.f));
		Row.CreatureBar->SetPercent(FMath::Max(Line.CreatureHealth, 0.f));
		Row.CreatureBar->SetFillColorAndOpacity(HealthColor(Line.CreatureHealth));
		Row.CreatureBar->SetRenderOpacity(Line.CreatureHealth < 0.f ? 0.35f : 1.f); // not in sight: dim
		if (Row.ShownSpecies != Line.SpeciesId)
		{
			const UPTSpeciesData* Species = Catalog && Line.SpeciesId != 0 ? Catalog->FindLoadedSpecies(Line.SpeciesId) : nullptr;
			if (Catalog && Line.SpeciesId != 0 && !Species)
			{
				Catalog->RequestSpecies({ Line.SpeciesId }, []() {}); // asked again on the next refresh
			}
			UTexture2D* Portrait = Line.SpeciesId != 0 ? PTCreatureArt::Get(Line.SpeciesId, Species, EPTCreatureArt::Portrait) : nullptr;
			if (Portrait && Row.PictureMaterial)
			{
				Row.PictureMaterial->SetTextureParameterValue(TEXT("Picture"), Portrait);
				Row.Picture->SetBrush(PTUIStyle::MaterialBrush(Row.PictureMaterial, 32.f));
				Row.ShownSpecies = Line.SpeciesId;
			}
			else
			{
				Row.Picture->SetBrush(PTUIStyle::Round(Line.SpeciesId == 0 ? PTUIStyle::Hex(0x3a, 0x40, 0x52) : PTUIStyle::Cyan(), 16.f));
				Row.ShownSpecies = Species || Line.SpeciesId == 0 ? Line.SpeciesId : -1; // a portrait may arrive later
			}
			Row.Picture->SetRenderOpacity(Line.SpeciesId == 0 ? 0.5f : 1.f);
		}
	}
}
