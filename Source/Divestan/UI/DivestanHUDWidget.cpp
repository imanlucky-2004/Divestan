#include "DivestanHUDWidget.h"

#include "DivestanUIHelpers.h"
#include "DivestanCharacter.h"
#include "DivestanHealthComponent.h"
#include "DivestanStaminaComponent.h"
#include "DivestanFlashlightComponent.h"
#include "DivestanInteractionComponent.h"
#include "DivestanInteractable.h"
#include "Divestan.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"

using namespace DivestanUI;

void UDivestanHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRoot"));
	WidgetTree->RootWidget = Root;


	// --- Damage vignette ---------------------------------------------------
	DamageVignette = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DamageVignette"));
	DamageVignette->SetBrushColor(FLinearColor(0.42f, 0.02f, 0.02f, 0.f));
	DamageVignette->SetPadding(FMargin(0.f));
	DamageVignette->SetVisibility(ESlateVisibility::HitTestInvisible);
	{
		UCanvasPanelSlot* VignetteSlot = Root->AddChildToCanvas(DamageVignette);
		VignetteSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		VignetteSlot->SetOffsets(FMargin(0.f));
	}

	auto Stretch = [this, Root](UWidget* W, const FAnchors& A, const FMargin& M)
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(W);
		S->SetAnchors(A);
		S->SetOffsets(M);
		S->SetAlignment(FVector2D(0.f, 0.f));
		S->SetAutoSize(false);
	};

	// --- Vitals (bottom right region) -------------------------------------
	UVerticalBox* Vitals = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Vitals"));

	AddBox(Vitals, MakeText(WidgetTree, NSLOCTEXT("DivestanHUD", "Health", "سلامت"), 15.f, FLinearColor(0.72f, 0.68f, 0.56f), ETextJustify::Right, true), 0.f);

	UProgressBar* Health = nullptr;
	AddBox(Vitals, MakeBar(WidgetTree, FLinearColor(0.55f, 0.10f, 0.09f, 0.95f), 320.f, 12.f, Health), 2.f);
	HealthBar = Health;

	UProgressBar* Stamina = nullptr;
	AddBox(Vitals, MakeBar(WidgetTree, FLinearColor(0.20f, 0.45f, 0.42f, 0.9f), 320.f, 7.f, Stamina), 2.f);
	StaminaBar = Stamina;

	HealthText = MakeText(WidgetTree, FText::GetEmpty(), 14.f, FLinearColor(0.80f, 0.76f, 0.64f));
	AddBox(Vitals, HealthText, 2.f);

	Stretch(Vitals, FAnchors(0.60f, 0.72f, 1.f, 0.92f), FMargin(0.f, 0.f, -40.f, 0.f));

	// --- Battery (top right region) ---------------------------------------
	BatteryText = MakeText(WidgetTree, NSLOCTEXT("DivestanHUD", "BatteryDefault", "چراغ‌قوه: خاموش"), 16.f,
		FLinearColor(0.92f, 0.80f, 0.45f), ETextJustify::Right, true);
	Stretch(BatteryText, FAnchors(0.60f, 0.f, 1.f, 0.08f), FMargin(0.f, 22.f, -40.f, 0.f));

	// --- Objective (top right region) -------------------------------------
	{
		UBorder* Panel = MakePanel(WidgetTree, FLinearColor(0.015f, 0.015f, 0.02f, 0.72f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		AddBox(Box, MakeText(WidgetTree, NSLOCTEXT("DivestanHUD", "ObjectiveTitle", "هدف"), 12.f,
			FLinearColor(0.62f, 0.52f, 0.34f), ETextJustify::Right, true), 0.f);
		ObjectiveText = MakeText(WidgetTree,
			NSLOCTEXT("DivestanHUD", "ObjectiveDefault", "روستا را بگرد و نشانه‌ای از زنده‌ها پیدا کن."),
			17.f, FLinearColor(0.88f, 0.83f, 0.70f));
		AddBox(Box, ObjectiveText, 2.f);
		Panel->AddChild(Box);
		Stretch(Panel, FAnchors(0.56f, 0.09f, 1.f, 0.36f), FMargin(0.f, 0.f, -40.f, 0.f));
	}

	// --- Crosshair ---------------------------------------------------------
	UTextBlock* Dot = MakeText(WidgetTree, FText::FromString(TEXT("•")), 22.f,
		FLinearColor(0.85f, 0.82f, 0.72f, 0.45f), ETextJustify::Center);
	Stretch(Dot, FAnchors(0.49f, 0.49f, 0.51f, 0.51f), FMargin(0.f));

	// --- Interaction prompt ------------------------------------------------
	PromptPanel = MakePanel(WidgetTree, FLinearColor(0.f, 0.f, 0.f, 0.62f));
	PromptText = MakeText(WidgetTree, FText::GetEmpty(), 17.f, FLinearColor(0.95f, 0.90f, 0.76f), ETextJustify::Center);
	PromptPanel->AddChild(PromptText);
	PromptPanel->SetVisibility(ESlateVisibility::Collapsed);
	Stretch(PromptPanel, FAnchors(0.32f, 0.55f, 0.68f, 0.65f), FMargin(0.f));

	// --- Subtitles ---------------------------------------------------------
	SubtitlePanel = MakePanel(WidgetTree, FLinearColor(0.01f, 0.01f, 0.012f, 0.78f));
	SubtitleText = MakeText(WidgetTree, FText::GetEmpty(), 19.f, FLinearColor(0.93f, 0.89f, 0.78f), ETextJustify::Center);
	SubtitlePanel->AddChild(SubtitleText);
	SubtitlePanel->SetVisibility(ESlateVisibility::Collapsed);
	Stretch(SubtitlePanel, FAnchors(0.12f, 0.84f, 0.88f, 0.97f), FMargin(0.f));

	SetObjective(NSLOCTEXT("DivestanHUD", "ObjectiveStart", "از جادهٔ خاکی به روستای خاموش برو."));
}

void UDivestanHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!CachedCharacter.IsValid())
	{
		CachedCharacter = Cast<ADivestanCharacter>(GetOwningPlayerPawn());
	}

	if (ADivestanCharacter* Character = CachedCharacter.Get())
	{
		if (const UDivestanHealthComponent* Health = Character->GetHealthComponent())
		{
			const float Percent = Health->GetHealthPercent();
			if (HealthBar)
			{
				HealthBar->SetPercent(Percent);
			}
			if (LastHealth >= 0.f && Health->CurrentHealth < LastHealth - 0.5f)
			{
				FlashDamage(FMath::Clamp((LastHealth - Health->CurrentHealth) / 40.f, 0.25f, 1.f));
			}
			LastHealth = Health->CurrentHealth;
			if (HealthText)
			{
				HealthText->SetText(FText::FromString(TEXT("سلامت ") + FaNumber(FMath::RoundToInt(Percent * 100.f)) + TEXT("٪")));
			}
		}

		if (const UDivestanStaminaComponent* Stamina = Character->GetStaminaComponent())
		{
			if (StaminaBar)
			{
				StaminaBar->SetPercent(Stamina->GetStaminaPercent());
			}
		}

		if (const UDivestanFlashlightComponent* Flashlight = Character->GetFlashlightComponent())
		{
			if (BatteryText)
			{
				const int32 Percent = FMath::RoundToInt(Flashlight->GetBatteryPercent() * 100.f);
				FText Text = Flashlight->IsOn()
					? FText::FromString(TEXT("چراغ‌قوه: ") + FaNumber(Percent) + TEXT("٪"))
					: FText::FromString(TEXT("چراغ‌قوه: خاموش"));
				BatteryText->SetText(Text);
				BatteryText->SetColorAndOpacity(FSlateColor(Percent < 22 ? FLinearColor(0.85f, 0.35f, 0.25f) : FLinearColor(0.92f, 0.80f, 0.45f)));
			}
		}

		if (const UDivestanInteractionComponent* Interaction = Character->GetInteractionComponent())
		{
			AActor* Focus = Interaction->GetFocusedActor();
			FText Prompt = FText::GetEmpty();
			if (Focus && Focus->Implements<UDivestanInteractable>())
			{
				Prompt = IDivestanInteractable::Execute_GetInteractionPrompt(Focus, Character);
			}
			if (PromptPanel && PromptText)
			{
				PromptText->SetText(Prompt);
				PromptPanel->SetVisibility(Prompt.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
			}
		}
	}

	if (SubtitleTimer > 0.f)
	{
		SubtitleTimer -= InDeltaTime;
		if (SubtitleTimer <= 0.f && SubtitlePanel)
		{
			SubtitlePanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (DamageAlpha > 0.f)
	{
		DamageAlpha = FMath::Max(0.f, DamageAlpha - InDeltaTime * 0.85f);
		if (DamageVignette)
		{
			DamageVignette->SetBrushColor(FLinearColor(0.42f, 0.02f, 0.02f, DamageAlpha));
		}
	}
}

void UDivestanHUDWidget::ShowSubtitle(const FText& Text, float Duration)
{
	if (!SubtitlePanel || !SubtitleText)
	{
		return;
	}
	SubtitleText->SetText(Text);
	SubtitlePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	SubtitleTimer = FMath::Max(1.f, Duration);
}

void UDivestanHUDWidget::SetObjective(const FText& Text)
{
	if (ObjectiveText && !Text.IsEmpty())
	{
		ObjectiveText->SetText(Text);
	}
}

void UDivestanHUDWidget::FlashDamage(float Amount)
{
	DamageAlpha = FMath::Clamp(DamageAlpha + Amount * 0.55f, 0.f, 0.8f);
}
