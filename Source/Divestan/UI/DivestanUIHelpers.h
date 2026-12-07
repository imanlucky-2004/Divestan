#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/Spacer.h"
#include "DivestanAssets.h"

/** Small, dependency-free UMG construction helpers (all Persian/RTL by default). */
namespace DivestanUI
{
	/** Converts a number to Persian digits for the RTL interface. */
	inline FString FaNumber(int32 Value)
	{
		const TCHAR* Digits[] = { TEXT("۰"), TEXT("۱"), TEXT("۲"), TEXT("۳"), TEXT("۴"), TEXT("۵"), TEXT("۶"), TEXT("۷"), TEXT("۸"), TEXT("۹") };
		FString Raw = FString::FromInt(FMath::Abs(Value));
		FString Out;
		Out.Reserve(Raw.Len() + 1);
		if (Value < 0)
		{
			Out += TEXT("−");
		}
		for (const TCHAR Ch : Raw)
		{
			const int32 Index = Ch - '0';
			Out += (Index >= 0 && Index <= 9) ? Digits[Index] : FString::Chr(Ch);
		}
		return Out;
	}

	inline UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, float Size, const FLinearColor& Color,
		ETextJustify::Type Justify = ETextJustify::Right, bool bBold = false)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		Block->SetFont(UDivestanAssets::PersianFont(Size, bBold));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(Justify);
		Block->SetAutoWrapText(true);
		Block->SetShadowOffset(FVector2D(1.f, 1.f));
		Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
		return Block;
	}

	inline UButton* MakeButton(UWidgetTree* Tree, const FText& Label, float Height = 52.f)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.075f, 0.07f, 0.065f, 0.96f));

		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetHeightOverride(Height);
		Box->AddChild(MakeText(Tree, Label, 20.f, FLinearColor(0.90f, 0.85f, 0.72f), ETextJustify::Center));
		Button->AddChild(Box);
		return Button;
	}

	inline UBorder* MakePanel(UWidgetTree* Tree, const FLinearColor& Color)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrushColor(Color);
		Border->SetPadding(FMargin(26.f));
		return Border;
	}

	inline USizeBox* MakeBar(UWidgetTree* Tree, const FLinearColor& Fill, float Width, float Height, UProgressBar*& OutBar)
	{
		UProgressBar* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		Bar->SetFillColorAndOpacity(Fill);
		Bar->SetPercent(1.f);
		Bar->SetBarFillType(EProgressBarFillType::LeftToRight);

		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Width);
		Box->SetHeightOverride(Height);
		Box->AddChild(Bar);

		OutBar = Bar;
		return Box;
	}

	inline USpacer* MakeSpacer(UWidgetTree* Tree, float Height)
	{
		USpacer* Spacer = Tree->ConstructWidget<USpacer>(USpacer::StaticClass());
		Spacer->SetSize(FVector2D(1.f, Height));
		return Spacer;
	}

	inline void AddBox(UVerticalBox* Box, UWidget* Child, float Padding = 6.f)
	{
		if (!Box || !Child)
		{
			return;
		}
		UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Child);
		if (Slot)
		{
			Slot->SetPadding(FMargin(0.f, Padding * 0.5f));
			Slot->SetHorizontalAlignment(HAlign_Fill);
			Slot->SetVerticalAlignment(VAlign_Top);
		}
	}

	inline void PlaceOnCanvas(UCanvasPanel* Canvas, UWidget* Child, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Position, const FVector2D& Size = FVector2D::ZeroVector)
	{
		if (!Canvas || !Child)
		{
			return;
		}
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Child);
		if (!Slot)
		{
			return;
		}
		Slot->SetAnchors(Anchors);
		Slot->SetAlignment(Alignment);
		Slot->SetPosition(Position);
		if (Size.IsNearlyZero())
		{
			Slot->SetAutoSize(true);
		}
		else
		{
			Slot->SetSize(Size);
		}
	}
}
