// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceStudioWidget.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Common/PTIndexedButton.h"
#include "PTUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "InputCoreTypes.h"

namespace
{
	FText StudioText(const TCHAR* Key)
	{
		return FText::FromStringTable(PTUIStringTables::UI, FString(TEXT("Studio.")) + Key);
	}
}

APTAppearancePreviewActor::APTAppearancePreviewActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetReplicates(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Appearance = CreateDefaultSubobject<UPTAppearanceComponent>(TEXT("Appearance"));
}

bool UPTAppearanceStudioWidget::IsDevelopmentEnabled()
{
#if WITH_EDITOR
	return UPTAppearanceSettings::IsLocalCatalogActive();
#else
	return false;
#endif
}

void UPTAppearanceStudioWidget::ConfigureCreation(TFunction<void(const FPTAppearance&, const FString&)> InConfirm)
{
	bCreation = true;
	Confirm = MoveTemp(InConfirm);
	if (Name)
	{
		Name->SetVisibility(ESlateVisibility::Visible);
	}
	if (Buttons.IsValidIndex(16))
	{
		if (UTextBlock* Label = Cast<UTextBlock>(Buttons[16]->GetContent()))
		{
			Label->SetText(StudioText(TEXT("Confirm")));
		}
	}
}

void UPTAppearanceStudioWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// A native widget's tree must exist before Slate is built. NativeConstruct is too late to replace an empty tree.
	// The HUD also creates one (ExtraWidgets): that one only builds its scene when the studio was asked for.
	if (IsDevelopmentEnabled() && FParse::Param(FCommandLine::Get(), TEXT("PTModularStudio")))
	{
		Build();
	}
}

void UPTAppearanceStudioWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!IsDevelopmentEnabled() || (!bCreation && !FParse::Param(FCommandLine::Get(), TEXT("PTModularStudio"))))
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	if (!bBuilt)
	{
		Build();
	}
	APlayerController* PC = GetOwningPlayer();
	PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(TakeWidget()));
	PC->bShowMouseCursor = true;
	SetKeyboardFocus();
	GetWorld()->GetTimerManager().SetTimer(AnimationTimer, this, &ThisClass::Animate, .05f, true);
	if (FParse::Param(FCommandLine::Get(), TEXT("PTModularShots")))
	{
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, this, &ThisClass::CaptureStep, 6.f, true);
	}
}

void UPTAppearanceStudioWidget::Build()
{
	if (bBuilt || !GetOwningPlayer())
	{
		return;
	}
	bBuilt = true;
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	SetIsFocusable(true);
	UBorder* Root = WidgetTree->ConstructWidget<UBorder>();
	Root->SetBrushColor(FLinearColor(.018f, .028f, .06f, 1));
	Root->SetPadding(FMargin(20));
	WidgetTree->RootWidget = Root;
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Root->SetContent(Row);
	UVerticalBox* Controls = WidgetTree->ConstructWidget<UVerticalBox>();
	Row->AddChildToHorizontalBox(Controls);
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(StudioText(TEXT("Title")));
	Controls->AddChild(Title);
	Name = WidgetTree->ConstructWidget<UEditableTextBox>();
	Name->SetHintText(StudioText(TEXT("Name")));
	Name->SetVisibility(bCreation ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Controls->AddChild(Name);
	const TCHAR* Labels[] = { TEXT("Male"), TEXT("Female"), TEXT("Skin"), TEXT("Hair"), TEXT("Eyes"), TEXT("Shirt"), TEXT("Pants"), TEXT("ShirtColor"), TEXT("PantsColor"), TEXT("Left"), TEXT("Right"), TEXT("Closer"), TEXT("Farther"), TEXT("Animation"), TEXT("Reset"), TEXT("Old"), TEXT("Close") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Labels); ++Index)
	{
		UPTIndexedButton* Button = WidgetTree->ConstructWidget<UPTIndexedButton>();
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(StudioText(bCreation && Index == 16 ? TEXT("Confirm") : Labels[Index]));
		Button->SetContent(Label);
		Button->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::Act));
		Controls->AddChild(Button);
		Buttons.Add(Button);
	}
	Status = WidgetTree->ConstructWidget<UTextBlock>();
	Status->SetAutoWrapText(true);
	Controls->AddChild(Status);
	UImage* Image = WidgetTree->ConstructWidget<UImage>();
	UHorizontalBoxSlot* ImageSlot = Row->AddChildToHorizontalBox(Image);
	ImageSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Target = NewObject<UTextureRenderTarget2D>(this);
	Target->InitAutoFormat(1200, 900);
	Target->ClearColor = FLinearColor(.025f, .04f, .08f);
	Image->SetBrushResourceObject(Target);
	const FVector Origin(0, 0, 5000);
	Model = GetWorld()->SpawnActor<APTAppearancePreviewActor>(Origin + FVector(0, -85, 0), FRotator::ZeroRotator);
	Npc = GetWorld()->SpawnActor<APTAppearancePreviewActor>(Origin + FVector(0, 120, 0), FRotator::ZeroRotator);
	Model->GetCharacterMovement()->DisableMovement();
	Npc->GetCharacterMovement()->DisableMovement();
	Capture = GetWorld()->SpawnActor<ASceneCapture2D>();
	USceneCaptureComponent2D* CameraComponent = Capture->GetCaptureComponent2D();
	CameraComponent->TextureTarget = Target;
	CameraComponent->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	CameraComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	CameraComponent->ShowOnlyActors = { Model, Npc };
	CameraComponent->FOVAngle = 40;
	Draft = Catalog->MakeStarterAppearance(Catalog->FindBody(3) ? 3 : Catalog->DefaultBodyId);
	Npc->Appearance->ServerSetAppearance(Catalog->MakeStarterAppearance(Catalog->FindBody(4) ? 4 : Catalog->DefaultBodyId));
	Apply();
	Camera();
}

void UPTAppearanceStudioWidget::Apply()
{
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	FString Reason;
	if (!PTAppearance::Validate(Draft, *Catalog, Reason) || !PTBodyParts::Validate(Draft, GetDefault<UPTAppearanceSettings>()->GetBodyParts(), Reason))
	{
		Status->SetText(StudioText(TEXT("Invalid")));
		return;
	}
	Model->Appearance->ServerSetAppearance(Draft);
	Status->SetText(FText::Format(StudioText(TEXT("Status")), FText::AsNumber(Draft.BodyId), FText::AsNumber(Motion)));
	UE_LOG(LogPTUI, Display, TEXT("Studio draft validated: %s"), *Draft.ToString());
}

void UPTAppearanceStudioWidget::Camera()
{
	const FVector Center = FVector(0, 20, 5000);
	Capture->SetActorLocation(Center + FRotator(0, Yaw, 0).Vector() * Distance + FVector(0, 0, 5));
	Capture->SetActorRotation((Center - Capture->GetActorLocation()).Rotation());
}

void UPTAppearanceStudioWidget::Act(int32 Action)
{
	const UPTAppearanceCatalog* Catalog = GetDefault<UPTAppearanceSettings>()->GetCatalog();
	const UPTBodyPartCatalog* Parts = GetDefault<UPTAppearanceSettings>()->GetBodyParts();
	if (Action == 0 || Action == 1 || Action == 14 || Action == 15)
	{
		uint8 Id = Action == 0 ? 3 : Action == 1 ? 4 : Action == 15 ? Catalog->DefaultBodyId : Draft.BodyId;
		if (Catalog->FindBody(Id))
		{
			Draft = Catalog->MakeStarterAppearance(Id);
		}
	}
	else if (Action == 2)
	{
		Draft.SkinTone = (Draft.SkinTone + 1) % Catalog->SkinPalette.Num();
	}
	else if (Action == 3 && Parts)
	{
		Draft.HairColor = (Draft.HairColor + 1) % Parts->HairPalette.Num();
	}
	else if (Action == 4 && Parts)
	{
		Draft.EyeColor = (Draft.EyeColor + 1) % Parts->EyePalette.Num();
	}
	else if (Action == 5 || Action == 6)
	{
		const uint16 Id = Action == 5 ? 6 : 7;
		bool Found = false;
		for (uint16& Worn : Draft.Worn)
		{
			if (Worn == Id)
			{
				Worn = 0;
				Found = true;
				break;
			}
		}
		if (!Found && Catalog->FindOutfit(Id) && Catalog->FindOutfit(Id)->SupportsBody(Draft.BodyId))
		{
			for (uint16& Worn : Draft.Worn)
			{
				if (Worn == 0)
				{
					Worn = Id;
					break;
				}
			}
		}
	}
	else if (Action == 7 || Action == 8)
	{
		const int32 Region = Action == 7 ? 1 : 2;
		Draft.Dye[Region] = (Draft.Dye[Region] + 13) % Catalog->DyePalette.Num();
	}
	else if (Action == 9 || Action == 10)
	{
		Yaw += Action == 9 ? -20 : 20;
	}
	else if (Action == 11 || Action == 12)
	{
		Distance = FMath::Clamp(Distance + (Action == 11 ? -40 : 40), 240.f, 700.f);
	}
	else if (Action == 13)
	{
		Motion = (Motion + 1) % 3;
	}
	else if (Action == 16)
	{
		if (bCreation && Confirm)
		{
			if (!bSubmitting)
			{
				bSubmitting = true;
				Confirm(Draft, Name->GetText().ToString());
			}
		}
		else
		{
			RemoveFromParent();
		}
		return;
	}
	Apply();
	Camera();
}

void UPTAppearanceStudioWidget::Animate()
{
	// Studio locomotion is an in-place preview. It does not move a gameplay capsule or bypass CharacterMovement.
#if WITH_EDITOR
	if (!RequestError.IsEmpty() && Status)
	{
		Status->SetText(RequestError);
	}
	if (!Model || Draft.BodyId < 3 || Draft.BodyId > 4)
	{
		return;
	}
	const FString Gender = Draft.BodyId == 3 ? TEXT("M") : TEXT("F");
	const TCHAR* Clips[] = { TEXT("MM_Idle"), TEXT("MF_Unarmed_Walk_Fwd"), TEXT("MF_Unarmed_Jog_Fwd") };
	const FString Path = FString::Printf(TEXT("/Game/_LocalModularCharacter/Prepared/Animations/%s/%s_%s"), *Gender, *Gender, Clips[Motion]);
	const auto Preview = [](APTAppearancePreviewActor& Actor, const FString& ClipPath, bool bLog)
	{
		USkeletalMeshComponent* Mesh = Actor.GetMesh();
		UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *ClipPath); // cached after the first request
		UAnimSingleNodeInstance* Node = Mesh->GetSingleNodeInstance();
		if (Clip && (Mesh->GetAnimationMode() != EAnimationMode::AnimationSingleNode || !Node || Node->GetCurrentAsset() != Clip))
		{
			Mesh->PlayAnimation(Clip, true);
			if (bLog)
			{
				UE_LOG(LogPTUI, Display, TEXT("Studio animation: %s"), *Clip->GetName());
			}
		}
		// The source locomotion contains pelvis travel. Gameplay movement still belongs to CharacterMovement; counter
		// that visual-only travel here so walk/run can be inspected without leaving the turntable.
		if (Mesh->GetBoneIndex(TEXT("CC_Base_Hip")) != INDEX_NONE)
		{
			const FVector Hip = Mesh->GetBoneLocation(TEXT("CC_Base_Hip"), EBoneSpaces::ComponentSpace);
			const FVector Shift = Mesh->GetRelativeRotation().RotateVector(FVector(-Hip.X, -Hip.Y, 0));
			Mesh->SetRelativeLocation(FVector(0, 0, -90) + Shift);
		}
	};
	Preview(*Model, Path, true);
	Preview(*Npc, TEXT("/Game/_LocalModularCharacter/Prepared/Animations/F/F_MM_Idle"), false);
#endif
}

void UPTAppearanceStudioWidget::CaptureStep()
{
	if (Shot == 0 || Shot == 2 || Shot == 4 || Shot == 6)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/TamerOnline_Local/ModularStudio/%d.png"), Shot), true, false);
	}
	else if (Shot == 1)
	{
		Act(1);
	}
	else if (Shot == 3)
	{
		Act(2);
		Act(7);
		Act(13);
	}
	else if (Shot == 5)
	{
		Act(5);
		Act(6);
	}
	else if (Shot == 7)
	{
		UE_LOG(LogPTUI, Display, TEXT("Studio capture sequence finished"));
		FPlatformMisc::RequestExit(false);
	}
	++Shot;
}

FReply UPTAppearanceStudioWidget::NativeOnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up)
	{
		Selection = (Selection + Buttons.Num() - 1) % Buttons.Num();
	}
	else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down)
	{
		Selection = (Selection + 1) % Buttons.Num();
	}
	else if (K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom)
	{
		Act(Selection);
	}
	else if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
	{
		RemoveFromParent();
		return FReply::Handled();
	}
	else
	{
		return Super::NativeOnKeyDown(G, E);
	}
	for (int32 I = 0; I < Buttons.Num(); ++I)
	{
		Buttons[I]->SetBackgroundColor(I == Selection ? FLinearColor(.8f, .5f, .1f) : FLinearColor(.08f, .12f, .2f));
	}
	return FReply::Handled();
}

void UPTAppearanceStudioWidget::NativeDestruct()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AnimationTimer);
		GetWorld()->GetTimerManager().ClearTimer(ShotTimer);
	}
	if (Model)
	{
		Model->Destroy();
	}
	if (Npc)
	{
		Npc->Destroy();
	}
	if (Capture)
	{
		Capture->Destroy();
	}
	if (bBuilt && GetOwningPlayer())
	{
		GetOwningPlayer()->SetInputMode(FInputModeGameAndUI());
	}
	Super::NativeDestruct();
}
