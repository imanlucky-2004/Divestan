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

void UDivestanHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRoot"));
	WidgetTree->RootWidget = Root;

	// --- Damage vignette ---------------------------------------------------
	DamageVignette = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DamageVignette"));
	DamageVignette->SetBrushColor(FLinearColor(0.42f, 0.02f, 0.02f, 0.f));
	DamageVignette->SetPadding(FMargin(0.f));
	DamageVignette->SetVisibility(ESlateVisibility::HitTestInvisible);
	{
		UCanvasPanelSlot* Slot = Root->AddChildToCanvas(DamageVignette);
		Slot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		Slot->SetOffsets(FMargin(0.f));
	}

	// --- Vitals (bottom right) --------------------------------------------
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

	HintText = MakeText(WidgetTree,
		NSLOCTEXT("DivestanHUD", "Hint", "Shift دویدن · Ctrl خم‌شدن · Alt گام آرام · E تعامل · F چراغ‌قوه · Tab کیف · Q پرتاب"),
		12.f, FLinearColor(0.55f, 0.52f, 0.45f, 0.85f));
	AddBox(Vitals, HintText, 4.f);

	PlaceOnCanvas(Root, Vitals, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-34.f, -26.f));

	// --- Battery (top right) ----------------------------------------------
	BatteryText = MakeText(WidgetTree, NSLOCTEXT("DivestanHUD", "BatteryDefault", "چراغ‌قوه: خاموش"), 16.f,
		FLinearColor(0.92f, 0.80f, 0.45f), ETextJustify::Right, true);
	PlaceOnCanvas(Root, BatteryText, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-36.f, 26.f));

	// --- Objective (top right) --------------------------------------------
	USizeBox* ObjectiveSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ObjectiveSize->SetWidthOverride(380.f);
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
		ObjectiveSize->AddChild(Panel);
	}
	PlaceOnCanvas(Root, ObjectiveSize, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-36.f, 62.f));

	// --- Crosshair ---------------------------------------------------------
	UTextBlock* Dot = MakeText(WidgetTree, FText::FromString(TEXT("•")), 22.f,
		FLinearColor(0.85f, 0.82f, 0.72f, 0.45f), ETextJustify::Center);
	PlaceOnCanvas(Root, Dot, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f));

	// --- Interaction prompt ------------------------------------------------
	PromptPanel = MakePanel(WidgetTree, FLinearColor(0.f, 0.f, 0.f, 0.62f));
	PromptText = MakeText(WidgetTree, FText::GetEmpty(), 17.f, FLinearColor(0.95f, 0.90f, 0.76f), ETextJustify::Center);
	PromptPanel->AddChild(PromptText);
	PromptPanel->SetVisibility(ESlateVisibility::Collapsed);
	PlaceOnCanvas(Root, PromptPanel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.f), FVector2D(0.f, 78.f));

	// --- Subtitles ---------------------------------------------------------
	USizeBox* SubtitleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SubtitleSize->SetWidthOverride(920.f);
	{
		SubtitlePanel = MakePanel(WidgetTree, FLinearColor(0.01f, 0.01f, 0.012f, 0.78f));
		SubtitleText = MakeText(WidgetTree, FText::GetEmpty(), 19.f, FLinearColor(0.93f, 0.89f, 0.78f), ETextJustify::Center);
		SubtitlePanel->AddChild(SubtitleText);
		SubtitlePanel->SetVisibility(ESlateVisibility::Collapsed);
		SubtitleSize->AddChild(SubtitlePanel);
	}
	PlaceOnCanvas(Root, SubtitleSize, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -54.f));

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
