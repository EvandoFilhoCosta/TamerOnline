// Copyright TamerOnline. All Rights Reserved.

#include "Common/PTOnScreenKeyboard.h"
#include "Blueprint/WidgetTree.h"
#include "Common/PTIndexedButton.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "PTUI.h"

namespace PTKeyboardPrivate
{
	constexpr int32 Columns = 10;
	const FString Erase(TEXT("\b"));
	const FString Shift(TEXT("^"));

	FButtonStyle KeyStyle(bool bLit)
	{
		const FSlateBrush Plain = PTUIStyle::Round(FLinearColor(1.f, 1.f, 1.f, 0.05f), 8.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 1.f);
		const FSlateBrush Gold = PTUIStyle::Round(PTUIStyle::Gold(0.16f), 8.f, PTUIStyle::Gold(), 1.f);
		FButtonStyle Style;
		Style.SetNormal(bLit ? Gold : Plain);
		Style.SetHovered(Gold);
		Style.SetPressed(Gold);
		Style.SetNormalPadding(FMargin(4.f, 5.f));
		Style.SetPressedPadding(FMargin(4.f, 6.f, 4.f, 4.f));
		return Style;
	}
}

const TArray<TArray<FString>>& UPTOnScreenKeyboard::Layout()
{
	static const TArray<TArray<FString>> Rows = []()
	{
		TArray<TArray<FString>> Result;
		for (const TCHAR* Letters : { TEXT("ABCDEFGHIJ"), TEXT("KLMNOPQRST"), TEXT("UVWXYZ") })
		{
			TArray<FString>& Line = Result.AddDefaulted_GetRef();
			for (const TCHAR* Each = Letters; *Each; ++Each)
			{
				Line.Add(FString(1, Each));
			}
		}
		Result.Add({ PTKeyboardPrivate::Shift, TEXT(" "), PTKeyboardPrivate::Erase });
		return Result;
	}();
	return Rows;
}

TCHAR UPTOnScreenKeyboard::KeyChar(const FString& Key, bool bInUpper)
{
	if (Key == PTKeyboardPrivate::Erase)
	{
		return 0;
	}
	const TCHAR Char = Key.IsEmpty() ? TEXT(' ') : Key[0];
	return bInUpper ? FChar::ToUpper(Char) : FChar::ToLower(Char);
}

void UPTOnScreenKeyboard::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UPTOnScreenKeyboard::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	Grid->SetSlotPadding(FMargin(2.f));
	Grid->SetMinDesiredSlotWidth(40.f);
	WidgetTree->RootWidget = Grid;
	const TArray<TArray<FString>>& Rows = Layout();
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		for (int32 ColumnIndex = 0; ColumnIndex < Rows[RowIndex].Num(); ++ColumnIndex)
		{
			const int32 Index = RowIndex * PTKeyboardPrivate::Columns + ColumnIndex;
			UPTIndexedButton* Key = WidgetTree->ConstructWidget<UPTIndexedButton>(UPTIndexedButton::StaticClass());
			Key->Setup(Index, FPTOnIndexedButtonClicked::CreateUObject(this, &ThisClass::HandleClicked));
			Key->SetStyle(PTKeyboardPrivate::KeyStyle(false));
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetJustification(ETextJustify::Center);
			PTUIStyle::SetFont(Label, EPTFont::Text, 13, TEXT("SemiBold"));
			Key->SetContent(Label);
			if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Label->Slot))
			{
				LabelSlot->SetHorizontalAlignment(HAlign_Center);
			}
			// The last row's keys are wide: the case switch, the space bar, erase.
			const bool bWide = RowIndex == Rows.Num() - 1;
			if (UUniformGridSlot* KeySlot = Grid->AddChildToUniformGrid(Key, RowIndex, bWide ? ColumnIndex * 3 + (ColumnIndex > 0 ? 1 : 0) : ColumnIndex))
			{
				KeySlot->SetHorizontalAlignment(HAlign_Fill);
			}
			Keys.SetNum(FMath::Max(Keys.Num(), Index + 1));
			Labels.SetNum(FMath::Max(Labels.Num(), Index + 1));
			Keys[Index] = Key;
			Labels[Index] = Label;
		}
	}
	Paint();
}

bool UPTOnScreenKeyboard::Move(int32 DeltaRow)
{
	const int32 Next = Row + DeltaRow;
	if (Next < 0 || Next >= Layout().Num())
	{
		return false;
	}
	Row = Next;
	Column = FMath::Min(Column, Layout()[Row].Num() - 1);
	Paint();
	return true;
}

void UPTOnScreenKeyboard::Side(int32 DeltaColumn)
{
	const int32 Count = Layout()[Row].Num();
	Column = ((Column + DeltaColumn) % Count + Count) % Count;
	Paint();
}

void UPTOnScreenKeyboard::Press()
{
	HandleClicked(Row * PTKeyboardPrivate::Columns + Column);
}

void UPTOnScreenKeyboard::SetLit(bool bInLit)
{
	bLit = bInLit;
	Paint();
}

void UPTOnScreenKeyboard::Enter(bool bFromTop)
{
	Row = bFromTop ? 0 : Layout().Num() - 1;
	Column = FMath::Min(Column, Layout()[Row].Num() - 1);
	SetLit(true);
}

void UPTOnScreenKeyboard::HandleClicked(int32 Index)
{
	const int32 KeyRow = Index / PTKeyboardPrivate::Columns;
	const int32 KeyColumn = Index % PTKeyboardPrivate::Columns;
	if (!Layout().IsValidIndex(KeyRow) || !Layout()[KeyRow].IsValidIndex(KeyColumn))
	{
		return;
	}
	Row = KeyRow;
	Column = KeyColumn;
	const FString& Key = Layout()[KeyRow][KeyColumn];
	if (Key == PTKeyboardPrivate::Shift)
	{
		bUpper = !bUpper;
	}
	else if (OnKey)
	{
		OnKey(KeyChar(Key, bUpper));
		bUpper = false; // a capital starts a name; the letters after it are small until the switch is pressed again
	}
	Paint();
}

void UPTOnScreenKeyboard::Paint()
{
	const TArray<TArray<FString>>& Rows = Layout();
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		for (int32 ColumnIndex = 0; ColumnIndex < Rows[RowIndex].Num(); ++ColumnIndex)
		{
			const int32 Index = RowIndex * PTKeyboardPrivate::Columns + ColumnIndex;
			if (!Keys.IsValidIndex(Index) || !Keys[Index] || !Labels[Index])
			{
				continue;
			}
			const FString& Key = Rows[RowIndex][ColumnIndex];
			const FText Shown = Key == PTKeyboardPrivate::Erase ? FText::FromStringTable(PTUIStringTables::UI, TEXT("Keyboard.Erase"))
				: Key == PTKeyboardPrivate::Shift ? FText::FromStringTable(PTUIStringTables::UI, bUpper ? TEXT("Keyboard.Lower") : TEXT("Keyboard.Upper"))
				: Key == TEXT(" ") ? FText::FromStringTable(PTUIStringTables::UI, TEXT("Keyboard.Space"))
				: FText::FromString(FString::Chr(KeyChar(Key, bUpper)));
			Labels[Index]->SetText(Shown);
			const bool bThisLit = bLit && RowIndex == Row && ColumnIndex == Column;
			Labels[Index]->SetColorAndOpacity(FSlateColor(bThisLit ? PTUIStyle::Gold() : PTUIStyle::Hex(0xf1, 0xf3, 0xf8)));
			Keys[Index]->SetStyle(PTKeyboardPrivate::KeyStyle(bThisLit));
		}
	}
}
