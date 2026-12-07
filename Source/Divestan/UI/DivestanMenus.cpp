#include "DivestanMenus.h"

#include "DivestanUIHelpers.h"
#include "DivestanPlayerController.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanItemDatabase.h"
#include "DivestanInventoryComponent.h"
#include "DivestanCharacter.h"
#include "DivestanGameMode.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/Spacer.h"
#include "Kismet/GameplayStatics.h"

using namespace DivestanUI;

namespace
{
	const FLinearColor Cream(0.90f, 0.85f, 0.72f);
	const FLinearColor Dim(0.60f, 0.56f, 0.48f);
	const FLinearColor Gold(0.86f, 0.70f, 0.36f);
	const FLinearColor PanelColor(0.020f, 0.019f, 0.022f, 0.93f);

	UCanvasPanel* BuildScrim(UUserWidget* Widget)
	{
		UCanvasPanel* Root = Widget->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		Widget->WidgetTree->RootWidget = Root;

		UBorder* Scrim = Widget->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Scrim"));
		Scrim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.62f));
		UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Scrim);
		Slot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		Slot->SetOffsets(FMargin(0.f));
		return Root;
	}

	UBorder* BuildPanel(UWidgetTree* Tree, UCanvasPanel* Root, UVerticalBox*& OutBox, float Width = 640.f)
	{
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(Width);

		UBorder* Panel = MakePanel(Tree, PanelColor);
		OutBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Panel->AddChild(OutBox);
		Size->AddChild(Panel);
		PlaceOnCanvas(Root, Size, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f));
		return Panel;
	}

	void AddTitle(UWidgetTree* Tree, UVerticalBox* Box, const FText& Title, const FText& Subtitle)
	{
		AddBox(Box, MakeText(Tree, Title, 34.f, Cream, ETextJustify::Right, true), 2.f);
		if (!Subtitle.IsEmpty())
		{
			AddBox(Box, MakeText(Tree, Subtitle, 14.f, Dim), 2.f);
		}
		AddBox(Box, MakeSpacer(Tree, 14.f), 0.f);
	}

	UButton* MakeCycleRow(TObjectPtr<UTextBlock>& OutValue, UVerticalBox* Parent, UWidgetTree* Tree, const FText& Label, float ValueWidth = 190.f)
	{
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		UTextBlock* LabelText = MakeText(Tree, Label, 17.f, Cream);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetPadding(FMargin(6.f, 10.f));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.10f, 0.095f, 0.085f, 0.95f));
		OutValue = MakeText(Tree, FText::GetEmpty(), 16.f, Gold, ETextJustify::Center, true);
		USizeBox* ValueSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ValueSize->SetWidthOverride(ValueWidth);
		ValueSize->SetHeightOverride(40.f);
		ValueSize->AddChild(OutValue);
		Button->AddChild(ValueSize);

		if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
			ButtonSlot->SetPadding(FMargin(2.f, 4.f));
		}

		AddBox(Parent, Row, 2.f);
		return Button;
	}

	ADivestanPlayerController* GetDivestanPC(UUserWidget* Widget)
	{
		return Cast<ADivestanPlayerController>(Widget->GetOwningPlayer());
	}
}

// ---------------------------------------------------------------------------
// Pause
// ---------------------------------------------------------------------------
void UDivestanPauseWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 560.f);
	AddTitle(WidgetTree, Box, NSLOCTEXT("DivestanPause", "Title", "توقف"), NSLOCTEXT("DivestanPause", "Sub", "نفس بگیر. سکوت هم صدایی دارد."));

	UButton* Resume = MakeButton(WidgetTree, NSLOCTEXT("DivestanPause", "Resume", "ادامه"));
	Resume->OnClicked.AddDynamic(this, &UDivestanPauseWidget::OnResume);
	AddBox(Box, Resume);

	UButton* Save = MakeButton(WidgetTree, NSLOCTEXT("DivestanPause", "Save", "ذخیرهٔ دستی"));
	Save->OnClicked.AddDynamic(this, &UDivestanPauseWidget::OnSave);
	AddBox(Box, Save);

	UButton* Settings = MakeButton(WidgetTree, NSLOCTEXT("DivestanPause", "Settings", "تنظیمات"));
	Settings->OnClicked.AddDynamic(this, &UDivestanPauseWidget::OnSettings);
	AddBox(Box, Settings);

	UButton* Load = MakeButton(WidgetTree, NSLOCTEXT("DivestanPause", "Load", "بازگشت به آخرین ذخیره"));
	Load->OnClicked.AddDynamic(this, &UDivestanPauseWidget::OnLoadCheckpoint);
	AddBox(Box, Load);

	UButton* Quit = MakeButton(WidgetTree, NSLOCTEXT("DivestanPause", "Quit", "خروج از بازی"));
	Quit->OnClicked.AddDynamic(this, &UDivestanPauseWidget::OnQuit);
	AddBox(Box, Quit);

	StatusText = MakeText(WidgetTree, FText::GetEmpty(), 14.f, Dim);
	AddBox(Box, StatusText, 8.f);
}

void UDivestanPauseWidget::OnResume()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->TogglePauseMenu();
	}
}

void UDivestanPauseWidget::OnSave()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->SaveManualCheckpoint();
		if (StatusText)
		{
			StatusText->SetText(NSLOCTEXT("DivestanPause", "Saved", "ذخیره شد."));
		}
	}
}

void UDivestanPauseWidget::OnSettings()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->OpenSettings();
	}
}

void UDivestanPauseWidget::OnLoadCheckpoint()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->LoadLastCheckpoint();
	}
}

void UDivestanPauseWidget::OnQuit()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->QuitGame();
	}
}

// ---------------------------------------------------------------------------
// Inventory
// ---------------------------------------------------------------------------
void UDivestanInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 660.f);
	AddTitle(WidgetTree, Box, NSLOCTEXT("DivestanInventory", "Title", "کیف"), NSLOCTEXT("DivestanInventory", "Sub", "هر چیزی که داری، روزی تمام می‌شود."));

	CapacityText = MakeText(WidgetTree, FText::GetEmpty(), 14.f, Gold);
	AddBox(Box, CapacityText, 0.f);

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	USizeBox* ScrollSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ScrollSize->SetHeightOverride(300.f);
	ItemBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(ItemBox);
	ScrollSize->AddChild(Scroll);
	AddBox(Box, ScrollSize, 6.f);

	EmptyText = MakeText(WidgetTree, NSLOCTEXT("DivestanInventory", "Empty", "کیف خالی است."), 16.f, Dim, ETextJustify::Center);
	AddBox(Box, EmptyText, 4.f);

	UButton* Medicine = MakeButton(WidgetTree, NSLOCTEXT("DivestanInventory", "UseMedicine", "استفاده از شربت درمان"));
	Medicine->OnClicked.AddDynamic(this, &UDivestanInventoryWidget::OnUseMedicine);
	AddBox(Box, Medicine, 8.f);

	UButton* Battery = MakeButton(WidgetTree, NSLOCTEXT("DivestanInventory", "UseBattery", "گذاشتن باتری در چراغ‌قوه"));
	Battery->OnClicked.AddDynamic(this, &UDivestanInventoryWidget::OnUseBattery);
	AddBox(Box, Battery, 2.f);

	UButton* Close = MakeButton(WidgetTree, NSLOCTEXT("DivestanInventory", "Close", "بستن"));
	Close->OnClicked.AddDynamic(this, &UDivestanInventoryWidget::OnClose);
	AddBox(Box, Close, 10.f);

	Rebuild();
}

void UDivestanInventoryWidget::Rebuild()
{
	if (!ItemBox)
	{
		return;
	}

	ItemBox->ClearChildren();

	ADivestanCharacter* Character = Cast<ADivestanCharacter>(GetOwningPlayerPawn());
	UDivestanInventoryComponent* Inventory = Character ? Character->GetInventoryComponent() : nullptr;
	UDivestanItemDatabase* DB = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanItemDatabase>() : nullptr;

	if (!Inventory)
	{
		return;
	}

	if (CapacityText)
	{
		CapacityText->SetText(FText::FromString(TEXT("ظرفیت: ") + FaNumber(Inventory->GetUsedSlots()) + TEXT(" از ") + FaNumber(Inventory->Capacity)));
	}

	const TArray<FDivestanInventoryEntry>& Entries = Inventory->GetEntries();
	if (Entries.Num() == 0)
	{
		if (EmptyText)
		{
			EmptyText->SetVisibility(ESlateVisibility::Visible);
		}
		return;
	}
	if (EmptyText)
	{
		EmptyText->SetVisibility(ESlateVisibility::Collapsed);
	}

	for (const FDivestanInventoryEntry& Entry : Entries)
	{
		const FDivestanItemDef Def = DB ? DB->GetDefinition(Entry.Item) : FDivestanItemDef();

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		UTextBlock* Name = MakeText(WidgetTree,
			FText::FromString((Def.DisplayName.IsEmpty() ? FString(TEXT("آیتم")) : Def.DisplayName.ToString()) + TEXT("  ×") + FaNumber(Entry.Count)),
			17.f, Cream);
		if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			NameSlot->SetPadding(FMargin(4.f, 6.f));
		}

		UTextBlock* Desc = MakeText(WidgetTree, Def.Description, 12.f, Dim);
		if (UHorizontalBoxSlot* DescSlot = Row->AddChildToHorizontalBox(Desc))
		{
			DescSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			DescSlot->SetPadding(FMargin(4.f, 6.f));
		}

		AddBox(ItemBox, Row, 2.f);
	}
}

void UDivestanInventoryWidget::OnUseMedicine()
{
	if (ADivestanCharacter* Character = Cast<ADivestanCharacter>(GetOwningPlayerPawn()))
	{
		if (UDivestanInventoryComponent* Inventory = Character->GetInventoryComponent())
		{
			Inventory->UseItem(EDivestanItem::Medicine);
		}
	}
	Rebuild();
}

void UDivestanInventoryWidget::OnUseBattery()
{
	if (ADivestanCharacter* Character = Cast<ADivestanCharacter>(GetOwningPlayerPawn()))
	{
		if (UDivestanInventoryComponent* Inventory = Character->GetInventoryComponent())
		{
			Inventory->UseItem(EDivestanItem::Battery);
		}
	}
	Rebuild();
}

void UDivestanInventoryWidget::OnClose()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->ToggleInventory();
	}
}

// ---------------------------------------------------------------------------
// Note
// ---------------------------------------------------------------------------
void UDivestanNoteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 760.f);

	TitleText = MakeText(WidgetTree, NSLOCTEXT("DivestanNote", "FallbackTitle", "یادداشت"), 26.f, Gold, ETextJustify::Right, true);
	AddBox(Box, TitleText, 2.f);

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	USizeBox* ScrollSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ScrollSize->SetHeightOverride(420.f);
	BodyText = MakeText(WidgetTree, FText::GetEmpty(), 18.f, Cream);
	Scroll->AddChild(BodyText);
	ScrollSize->AddChild(Scroll);
	AddBox(Box, ScrollSize, 8.f);

	UButton* Close = MakeButton(WidgetTree, NSLOCTEXT("DivestanNote", "Close", "بستن یادداشت"));
	Close->OnClicked.AddDynamic(this, &UDivestanNoteWidget::OnClose);
	AddBox(Box, Close, 8.f);

	if (!PendingTitle.IsEmpty())
	{
		TitleText->SetText(PendingTitle);
	}
	if (!PendingBody.IsEmpty())
	{
		BodyText->SetText(PendingBody);
	}
}

void UDivestanNoteWidget::SetContent(const FText& InTitle, const FText& InBody)
{
	PendingTitle = InTitle;
	PendingBody = InBody;
	if (TitleText)
	{
		TitleText->SetText(InTitle);
	}
	if (BodyText)
	{
		BodyText->SetText(InBody);
	}
}

void UDivestanNoteWidget::OnClose()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->CloseNote();
	}
}

// ---------------------------------------------------------------------------
// Death
// ---------------------------------------------------------------------------
void UDivestanDeathWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 680.f);

	AddBox(Box, MakeText(WidgetTree, NSLOCTEXT("DivestanDeath", "Title", "تو مردی"), 44.f, FLinearColor(0.62f, 0.12f, 0.10f), ETextJustify::Center, true), 4.f);
	AddBox(Box, MakeText(WidgetTree, NSLOCTEXT("DivestanDeath", "Sub", "سرزمین فراموش‌شده یک نام دیگر هم دارد."), 15.f, Dim, ETextJustify::Center), 0.f);

	CauseText = MakeText(WidgetTree, NSLOCTEXT("DivestanDeath", "DefaultCause", "تاریکی تو را بلعید."), 18.f, Cream, ETextJustify::Center);
	AddBox(Box, CauseText, 10.f);

	UButton* Retry = MakeButton(WidgetTree, NSLOCTEXT("DivestanDeath", "Retry", "تلاش مجدد"));
	Retry->OnClicked.AddDynamic(this, &UDivestanDeathWidget::OnRetry);
	AddBox(Box, Retry, 8.f);

	UButton* Load = MakeButton(WidgetTree, NSLOCTEXT("DivestanDeath", "Load", "بازگشت به آخرین ذخیره"));
	Load->OnClicked.AddDynamic(this, &UDivestanDeathWidget::OnLoadLastSave);
	AddBox(Box, Load);

	UButton* Settings = MakeButton(WidgetTree, NSLOCTEXT("DivestanDeath", "Settings", "تنظیمات و درجه سختی"));
	Settings->OnClicked.AddDynamic(this, &UDivestanDeathWidget::OnSettings);
	AddBox(Box, Settings);

	UButton* Quit = MakeButton(WidgetTree, NSLOCTEXT("DivestanDeath", "Quit", "خروج از بازی"));
	Quit->OnClicked.AddDynamic(this, &UDivestanDeathWidget::OnQuit);
	AddBox(Box, Quit, 2.f);

	if (!PendingCause.IsEmpty() && CauseText)
	{
		CauseText->SetText(PendingCause);
	}
}

void UDivestanDeathWidget::SetCause(const FText& InCause)
{
	PendingCause = InCause;
	if (CauseText)
	{
		CauseText->SetText(InCause);
	}
}

void UDivestanDeathWidget::OnRetry()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->LoadLastCheckpoint();
	}
}

void UDivestanDeathWidget::OnLoadLastSave()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->LoadLastCheckpoint();
	}
}

void UDivestanDeathWidget::OnSettings()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->OpenSettings();
	}
}

void UDivestanDeathWidget::OnQuit()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->QuitGame();
	}
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------
void UDivestanMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 620.f);

	AddBox(Box, MakeText(WidgetTree, NSLOCTEXT("DivestanMenu", "Title", "دیوستان"), 52.f, Gold, ETextJustify::Center, true), 2.f);
	AddBox(Box, MakeText(WidgetTree, NSLOCTEXT("DivestanMenu", "Sub", "نفرین سرزمین فراموش‌شده"), 18.f, Cream, ETextJustify::Center), 0.f);
	AddBox(Box, MakeSpacer(WidgetTree, 22.f), 0.f);

	UButton* NewGame = MakeButton(WidgetTree, NSLOCTEXT("DivestanMenu", "New", "شروع تازه"));
	NewGame->OnClicked.AddDynamic(this, &UDivestanMainMenuWidget::OnNewGame);
	AddBox(Box, NewGame);

	UButton* Continue = MakeButton(WidgetTree, NSLOCTEXT("DivestanMenu", "Continue", "ادامه"));
	Continue->OnClicked.AddDynamic(this, &UDivestanMainMenuWidget::OnContinue);
	AddBox(Box, Continue);

	UButton* Settings = MakeButton(WidgetTree, NSLOCTEXT("DivestanMenu", "Settings", "تنظیمات"));
	Settings->OnClicked.AddDynamic(this, &UDivestanMainMenuWidget::OnSettings);
	AddBox(Box, Settings);

	UButton* Quit = MakeButton(WidgetTree, NSLOCTEXT("DivestanMenu", "Quit", "خروج"));
	Quit->OnClicked.AddDynamic(this, &UDivestanMainMenuWidget::OnQuit);
	AddBox(Box, Quit);

	ContinueHint = MakeText(WidgetTree, FText::GetEmpty(), 13.f, Dim, ETextJustify::Center);
	AddBox(Box, ContinueHint, 8.f);

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		if (!Save->HasAnySave())
		{
			Continue->SetIsEnabled(false);
			ContinueHint->SetText(NSLOCTEXT("DivestanMenu", "NoSave", "هنوز ذخیره‌ای نداری."));
		}
		else
		{
			ContinueHint->SetText(FText::FromString(TEXT("آخرین ذخیره: ") + Save->GetLastSaveLabel()));
		}
	}
}

void UDivestanMainMenuWidget::OnNewGame()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->StartNewGame();
	}
}

void UDivestanMainMenuWidget::OnContinue()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->ContinueGame();
	}
}

void UDivestanMainMenuWidget::OnSettings()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->OpenSettings();
	}
}

void UDivestanMainMenuWidget::OnQuit()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->QuitGame();
	}
}

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
void UDivestanSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Working = Save->GetSettings();
	}

	UCanvasPanel* Root = BuildScrim(this);

	UVerticalBox* Box = nullptr;
	BuildPanel(WidgetTree, Root, Box, 720.f);
	AddTitle(WidgetTree, Box, NSLOCTEXT("DivestanSettings", "Title", "تنظیمات"), NSLOCTEXT("DivestanSettings", "Sub", "کیفیت را با سخت‌افزارت هماهنگ کن؛ ترس به رزولوشن نیست."));

	UButton* PresetBtn = MakeCycleRow(PresetValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Preset", "کیفیت گرافیک"));
	PresetBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnPresetNext);

	UButton* ResBtn = MakeCycleRow(ResolutionValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Resolution", "وضوح تصویر"));
	ResBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnResolutionNext);

	UButton* DiffBtn = MakeCycleRow(DifficultyValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Difficulty", "درجه سختی"));
	DiffBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnDifficultyNext);

	UButton* SensBtn = MakeCycleRow(SensitivityValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Sensitivity", "حساسیت ماوس"));
	SensBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnSensitivityUp);

	UButton* VolBtn = MakeCycleRow(VolumeValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Volume", "بلندی صدا"));
	VolBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnVolumeUp);

	UButton* SubBtn = MakeCycleRow(SubtitleValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "Subtitles", "زیرنویس"));
	SubBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnSubtitleToggle);

	UButton* InvertBtn = MakeCycleRow(InvertValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "InvertY", "معکوس محور عمودی"));
	InvertBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnInvertToggle);

	UButton* VSyncBtn = MakeCycleRow(VSyncValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "VSync", "همگام‌سازی عمودی"));
	VSyncBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnVSyncToggle);

	UButton* FrameBtn = MakeCycleRow(FrameLimitValue, Box, WidgetTree, NSLOCTEXT("DivestanSettings", "FPS", "محدودیت فریم"));
	FrameBtn->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnFrameLimitNext);

	AddBox(Box, MakeSpacer(WidgetTree, 8.f), 0.f);

	UButton* Close = MakeButton(WidgetTree, NSLOCTEXT("DivestanSettings", "Close", "بازگشت"));
	Close->OnClicked.AddDynamic(this, &UDivestanSettingsWidget::OnClose);
	AddBox(Box, Close, 6.f);

	AddBox(Box, MakeText(WidgetTree,
		NSLOCTEXT("DivestanSettings", "Note", "تغییرات بلافاصله ذخیره می‌شوند. بازگشت به ذخیرهٔ قبلی از منوی توقف انجام می‌شود."),
		12.f, Dim, ETextJustify::Center), 8.f);

	RefreshLabels();
}

FText UDivestanSettingsWidget::EnabledText(bool bEnabled) const
{
	return bEnabled ? NSLOCTEXT("DivestanSettings", "On", "روشن") : NSLOCTEXT("DivestanSettings", "Off", "خاموش");
}

void UDivestanSettingsWidget::RefreshLabels()
{
	if (PresetValue)      PresetValue->SetText(UDivestanSettingsLibrary::GetPresetName(Working.Preset));
	if (ResolutionValue)  ResolutionValue->SetText(FText::FromString(FaNumber(Working.ResolutionX) + TEXT(" × ") + FaNumber(Working.ResolutionY)));
	if (DifficultyValue)
	{
		FText Difficulty = NSLOCTEXT("DivestanSettings", "Normal", "معمولی");
		if (Working.Difficulty == EDivestanDifficulty::Story)     Difficulty = NSLOCTEXT("DivestanSettings", "Story", "داستان");
		if (Working.Difficulty == EDivestanDifficulty::Nightmare) Difficulty = NSLOCTEXT("DivestanSettings", "Nightmare", "کابوس");
		DifficultyValue->SetText(Difficulty);
	}
	if (SubtitleValue)    SubtitleValue->SetText(EnabledText(Working.bSubtitles));
	if (InvertValue)      InvertValue->SetText(EnabledText(Working.bInvertY));
	if (SensitivityValue) SensitivityValue->SetText(FText::FromString(FaNumber(FMath::RoundToInt(Working.MouseSensitivity * 100.f)) + TEXT("٪")));
	if (VolumeValue)      VolumeValue->SetText(FText::FromString(FaNumber(FMath::RoundToInt(Working.MasterVolume * 100.f)) + TEXT("٪")));
	if (VSyncValue)       VSyncValue->SetText(EnabledText(Working.bVSync));
	if (FrameLimitValue)  FrameLimitValue->SetText(FText::FromString(FaNumber(Working.FrameLimit) + TEXT(" فریم")));
}

void UDivestanSettingsWidget::Store()
{
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->UpdateSettings(Working);
	}
	RefreshLabels();
}

void UDivestanSettingsWidget::OnClose()
{
	if (ADivestanPlayerController* PC = GetDivestanPC(this))
	{
		PC->CloseSettings();
	}
}

void UDivestanSettingsWidget::OnPresetNext()
{
	const int32 Next = (static_cast<int32>(Working.Preset) + 1) % 5;
	Working.Preset = static_cast<EDivestanGraphicsPreset>(Next);
	Store();
}

void UDivestanSettingsWidget::OnPresetPrev()
{
	const int32 Prev = (static_cast<int32>(Working.Preset) + 4) % 5;
	Working.Preset = static_cast<EDivestanGraphicsPreset>(Prev);
	Store();
}

void UDivestanSettingsWidget::OnResolutionNext()
{
	static const FIntPoint Modes[] = { {1280,720}, {1600,900}, {1920,1080}, {2560,1440} };
	int32 Index = 0;
	for (int32 i = 0; i < 4; ++i)
	{
		if (Modes[i].X == Working.ResolutionX) { Index = i; break; }
	}
	const FIntPoint Next = Modes[(Index + 1) % 4];
	Working.ResolutionX = Next.X;
	Working.ResolutionY = Next.Y;
	Store();
}

void UDivestanSettingsWidget::OnResolutionPrev()
{
	static const FIntPoint Modes[] = { {1280,720}, {1600,900}, {1920,1080}, {2560,1440} };
	int32 Index = 0;
	for (int32 i = 0; i < 4; ++i)
	{
		if (Modes[i].X == Working.ResolutionX) { Index = i; break; }
	}
	const FIntPoint Prev = Modes[(Index + 3) % 4];
	Working.ResolutionX = Prev.X;
	Working.ResolutionY = Prev.Y;
	Store();
}

void UDivestanSettingsWidget::OnDifficultyNext()
{
	const int32 Next = (static_cast<int32>(Working.Difficulty) + 1) % 3;
	Working.Difficulty = static_cast<EDivestanDifficulty>(Next);
	Store();
}

void UDivestanSettingsWidget::OnSubtitleToggle()
{
	Working.bSubtitles = !Working.bSubtitles;
	Store();
}

void UDivestanSettingsWidget::OnInvertToggle()
{
	Working.bInvertY = !Working.bInvertY;
	Store();
}

void UDivestanSettingsWidget::OnSensitivityDown()
{
	Working.MouseSensitivity = FMath::Clamp(Working.MouseSensitivity - 0.1f, 0.2f, 2.f);
	Store();
}

void UDivestanSettingsWidget::OnSensitivityUp()
{
	Working.MouseSensitivity = FMath::Clamp(Working.MouseSensitivity + 0.1f, 0.2f, 2.f);
	Store();
}

void UDivestanSettingsWidget::OnVolumeDown()
{
	Working.MasterVolume = FMath::Clamp(Working.MasterVolume - 0.1f, 0.f, 1.f);
	Store();
}

void UDivestanSettingsWidget::OnVolumeUp()
{
	Working.MasterVolume = FMath::Clamp(Working.MasterVolume + 0.1f, 0.f, 1.f);
	Store();
}

void UDivestanSettingsWidget::OnVSyncToggle()
{
	Working.bVSync = !Working.bVSync;
	Store();
}

void UDivestanSettingsWidget::OnFrameLimitNext()
{
	static const int32 Limits[] = { 30, 45, 60, 90, 120, 0 };
	int32 Index = 0;
	for (int32 i = 0; i < 6; ++i)
	{
		if (Limits[i] == Working.FrameLimit) { Index = i; break; }
	}
	Working.FrameLimit = Limits[(Index + 1) % 6];
	Store();
}
