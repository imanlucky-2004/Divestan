#include "DivestanAIController.h"

#include "DivestanCreatureBase.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Hearing.h"
#include "Divestan.h"

ADivestanAIController::ADivestanAIController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SetPerceptionComponent(*Perception);

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 3200.f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;
	HearingConfig->SetMaxAge(6.f);

	Perception->ConfigureSense(*HearingConfig);
	Perception->SetDominantSense(HearingConfig->GetSenseImplementation());

	bAttachToPawn = false;
}

void ADivestanAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Creature = Cast<ADivestanCreatureBase>(InPawn);

	if (Perception)
	{
		Perception->OnTargetPerceptionUpdated.AddDynamic(this, &ADivestanAIController::HandlePerceptionUpdated);
	}

	if (Creature.IsValid())
	{
		ConfigureHearing(Creature->HearingRange * Creature->HearingSensitivity, Creature->LoseSightTime);
	}

	UE_LOG(LogDivestan, Log, TEXT("AI possessed %s"), *GetNameSafe(InPawn));
}

void ADivestanAIController::OnUnPossess()
{
	if (Perception)
	{
		Perception->OnTargetPerceptionUpdated.RemoveDynamic(this, &ADivestanAIController::HandlePerceptionUpdated);
	}
	Super::OnUnPossess();
}

void ADivestanAIController::ConfigureHearing(float Range, float LoseSightAge)
{
	if (HearingConfig)
	{
		HearingConfig->HearingRange = FMath::Max(200.f, Range);
		HearingConfig->SetMaxAge(FMath::Max(1.f, LoseSightAge));
		if (Perception)
		{
			Perception->ConfigureSense(*HearingConfig);
		}
	}
}

void ADivestanAIController::HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Creature.IsValid() || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>())
	{
		// Loudness arrives as the stimulus strength; the creature itself decides
		// whether that is worth leaving its route for.
		Creature->OnHeardNoise(Stimulus.StimulusLocation, Stimulus.Strength, Actor);
	}
}
