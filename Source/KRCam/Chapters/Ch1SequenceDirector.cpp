#include "Chapters/Ch1SequenceDirector.h"

#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dialogue/DialogueRadioSubsystem.h"
#include "Engine/World.h"
#include "RCam/RCamComponent.h"
#include "UI/RCamHUDWidget.h"
#include "Vehicle/K151Vehicle.h"

ACh1SequenceDirector::ACh1SequenceDirector()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACh1SequenceDirector::BeginPlay()
{
	Super::BeginPlay();

	if (HyunmaVehicle)
	{
		HyunmaVehicle->OnRouteCompleted.AddDynamic(this, &ACh1SequenceDirector::HandleVehicleRouteCompleted);
	}

	if (UWorld* World = GetWorld())
	{
		if (UDialogueRadioSubsystem* DialogueSys = World->GetSubsystem<UDialogueRadioSubsystem>())
		{
			DialogueSys->OnDialogueSequenceCompleted.AddDynamic(this, &ACh1SequenceDirector::HandleDialogueSequenceCompleted);
		}
	}
}

void ACh1SequenceDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HyunmaVehicle)
	{
		HyunmaVehicle->OnRouteCompleted.RemoveDynamic(this, &ACh1SequenceDirector::HandleVehicleRouteCompleted);
	}

	if (UWorld* World = GetWorld())
	{
		if (UDialogueRadioSubsystem* DialogueSys = World->GetSubsystem<UDialogueRadioSubsystem>())
		{
			DialogueSys->OnDialogueSequenceCompleted.RemoveDynamic(this, &ACh1SequenceDirector::HandleDialogueSequenceCompleted);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ACh1SequenceDirector::BeginScene1_Approach(URCamComponent* PlayerRCam, URCamHUDWidget* PlayerHUD)
{
	if (PlayerRCam)
	{
		PlayerRCam->InitializeChapterClock(1, 32, 14, 98.0f);
		PlayerRCam->SetRCamState(ERCamState::LiveConnected);
	}

	if (PlayerHUD && PlayerRCam)
	{
		PlayerHUD->BindToRCamComponent(PlayerRCam);
	}

	if (UWorld* World = GetWorld())
	{
		if (UDialogueRadioSubsystem* DialogueSys = World->GetSubsystem<UDialogueRadioSubsystem>())
		{
			if (Ch1DialogueTable)
			{
				DialogueSys->SetDialogueDataTable(Ch1DialogueTable);
			}
			if (PlayerHUD)
			{
				DialogueSys->RegisterHUDWidget(PlayerHUD);
			}
			DialogueSys->PlayDialogueSequence(FName(TEXT("Ch1_S1_01")));
		}
	}

	if (HyunmaVehicle)
	{
		if (USplineComponent* ApproachSpline = ResolveSplineFromActor(ApproachSplineActor))
		{
			HyunmaVehicle->StartDriveAlongSpline(ApproachSpline, ApproachDriveSpeed, false);
		}
	}

	SetStage(ECh1Stage::Scene1_ApproachDrive);
}

void ACh1SequenceDirector::BeginScene2_WarehouseInspection()
{
	if (CurrentStage != ECh1Stage::Scene1_ApproachDrive)
	{
		return;
	}

	SetStage(ECh1Stage::Scene2_Inspection);
	BP_OnPlayKwakApproachSequence();

	if (UWorld* World = GetWorld())
	{
		if (UDialogueRadioSubsystem* DialogueSys = World->GetSubsystem<UDialogueRadioSubsystem>())
		{
			DialogueSys->PlayDialogueSequence(FName(TEXT("Ch1_S2_01")));
		}
	}
}

void ACh1SequenceDirector::TriggerScene3_Ambush(const FVector& WindshieldImpactPoint, const FVector& WindshieldImpactNormal)
{
	if (CurrentStage == ECh1Stage::Scene3_AmbushCover || CurrentStage == ECh1Stage::Scene3_ReverseEscape)
	{
		return;
	}

	SetStage(ECh1Stage::Scene3_AmbushCover);
	BP_OnPlayAmbushAndKwakDownSequence();

	if (HyunmaVehicle)
	{
		HyunmaVehicle->ApplyWindshieldBulletImpact(WindshieldImpactPoint, WindshieldImpactNormal);
	}

	if (UWorld* World = GetWorld())
	{
		if (UDialogueRadioSubsystem* DialogueSys = World->GetSubsystem<UDialogueRadioSubsystem>())
		{
			DialogueSys->PlayDialogueSequence(FName(TEXT("Ch1_S3_01")));
		}
	}
}

void ACh1SequenceDirector::TriggerScene3_ReverseEscape()
{
	if (CurrentStage != ECh1Stage::Scene3_AmbushCover)
	{
		return;
	}

	SetStage(ECh1Stage::Scene3_ReverseEscape);

	if (HyunmaVehicle)
	{
		USplineComponent* EscapeSpline = ResolveSplineFromActor(EscapeSplineActor);
		if (!EscapeSpline)
		{
			EscapeSpline = ResolveSplineFromActor(ApproachSplineActor);
		}

		if (EscapeSpline)
		{
			HyunmaVehicle->StartDriveAlongSpline(EscapeSpline, ReverseEscapeSpeed, true);
		}
	}
}

void ACh1SequenceDirector::SetStage(ECh1Stage NewStage)
{
	if (CurrentStage == NewStage)
	{
		return;
	}

	CurrentStage = NewStage;
	OnStageChanged.Broadcast(CurrentStage);
}

USplineComponent* ACh1SequenceDirector::ResolveSplineFromActor(AActor* SplineOwner) const
{
	return SplineOwner ? SplineOwner->FindComponentByClass<USplineComponent>() : nullptr;
}

void ACh1SequenceDirector::HandleVehicleRouteCompleted(bool bWasReverseEscape)
{
	if (bWasReverseEscape && CurrentStage == ECh1Stage::Scene3_ReverseEscape)
	{
		SetStage(ECh1Stage::Completed);
		BP_OnChapter1Completed();
	}
}

void ACh1SequenceDirector::HandleDialogueSequenceCompleted(FName LastRowName)
{
	// "아, 소댐! 거기 정면에 서 있지 말고—" 직후 기본 방탄유리 위치로 매복 자동 발동
	if (LastRowName == FName(TEXT("Ch1_S2_04")) && CurrentStage == ECh1Stage::Scene2_Inspection)
	{
		const FVector FallbackHitLocation = HyunmaVehicle && HyunmaVehicle->WindshieldMesh
			? HyunmaVehicle->WindshieldMesh->GetComponentLocation()
			: GetActorLocation();
		const FVector FallbackNormal = HyunmaVehicle ? HyunmaVehicle->GetActorForwardVector() : FVector::ForwardVector;

		TriggerScene3_Ambush(FallbackHitLocation, FallbackNormal);
	}
}
