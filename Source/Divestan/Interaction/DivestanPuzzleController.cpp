#include "DivestanPuzzleController.h"

#include "DivestanBrazier.h"
#include "DivestanDoor.h"
#include "DivestanGameMode.h"
#include "DivestanPlayerController.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanAssets.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

ADivestanPuzzleController::ADivestanPuzzleController()
{
	PrimaryActorTick.bCanEverTick = false;
	SolvedText = NSLOCTEXT("DivestanPuzzle", "Solved", "سه شعله در هم پیچیدند و درِ دخمه نفس کشید.");
	ResetText = NSLOCTEXT("DivestanPuzzle", "Reset", "شعله‌ها خاموش شدند. ترتیب اشتباه بود.");
	SolvedObjective = NSLOCTEXT("DivestanPuzzle", "Objective", "به دخمهٔ زیر معبد برو.");
}

void ADivestanPuzzleController::BeginPlay()
{
	Super::BeginPlay();
}

void ADivestanPuzzleController::RegisterBrazier(ADivestanBrazier* Brazier)
{
	if (Brazier && !Braziers.Contains(Brazier))
	{
		Braziers.Add(Brazier);
		Brazier->Puzzle = this;
	}
}

void ADivestanPuzzleController::RestoreState()
{
	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		bSolved = Save->GetFlag(TEXT("Puzzle_Solved"));
		Step = FMath::Clamp(Save->GetCounter(ProgressKey, 0), 0, CorrectOrder.Num());
	}
	else
	{
		Step = 0;
	}

	if (bSolved)
	{
		for (ADivestanBrazier* Brazier : Braziers)
		{
			if (Brazier)
			{
				Brazier->LightUp(false);
			}
		}
		if (RewardDoor)
		{
			RewardDoor->SetOpen(true, true);
		}
		return;
	}

	// Rebuild the exact visual state of the puzzle from the save counter.
	for (ADivestanBrazier* Brazier : Braziers)
	{
		if (Brazier)
		{
			Brazier->Extinguish();
		}
	}

	for (int32 i = 0; i < Step && i < CorrectOrder.Num(); ++i)
	{
		for (ADivestanBrazier* Brazier : Braziers)
		{
			if (Brazier && Brazier->OrderIndex == CorrectOrder[i])
			{
				Brazier->LightUp(false);
			}
		}
	}
}

void ADivestanPuzzleController::NotifyLit(ADivestanBrazier* Brazier)
{
	if (!Brazier || bSolved || CorrectOrder.Num() == 0)
	{
		return;
	}

	if (Step < CorrectOrder.Num() && Brazier->OrderIndex == CorrectOrder[Step])
	{
		++Step;
		if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
		{
			Save->SetCounter(ProgressKey, Step);
		}

		if (Step >= CorrectOrder.Num())
		{
			Solve();
		}
	}
	else
	{
		ResetPuzzle(true);
	}
}

void ADivestanPuzzleController::Solve()
{
	bSolved = true;

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetFlag(TEXT("Puzzle_Solved"), true);
		Save->SetCounter(ProgressKey, CorrectOrder.Num());
	}

	if (RewardDoor)
	{
		RewardDoor->SetOpen(true);
	}

	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowSubtitle(SolvedText, 6.f);
		if (USoundBase* Sound = UDivestanAssets::Growl())
		{
			UGameplayStatics::PlaySound2D(this, Sound, 0.4f, 0.6f);
		}
	}

	if (ADivestanGameMode* GM = Cast<ADivestanGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (!SolvedObjective.IsEmpty())
		{
			GM->SetObjective(SolvedObjective);
		}
		GM->RequestCheckpoint(TEXT("دخمه گشوده شد"));
	}

	UE_LOG(LogDivestan, Log, TEXT("Brazier puzzle solved"));
}

void ADivestanPuzzleController::ResetPuzzle(bool bShowMessage)
{
	Step = 0;
	for (ADivestanBrazier* Brazier : Braziers)
	{
		if (Brazier)
		{
			Brazier->Extinguish();
		}
	}

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetCounter(ProgressKey, 0);
	}

	if (bShowMessage)
	{
		if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PC->ShowSubtitle(ResetText, 4.f);
		}
		if (USoundBase* Sound = UDivestanAssets::Impact())
		{
			UGameplayStatics::PlaySound2D(this, Sound, 0.6f, 0.5f);
		}
	}
}
