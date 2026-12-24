#include "Vehicle/K151Vehicle.h"

#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AK151Vehicle::AK151Vehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	VehicleRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VehicleRoot"));
	SetRootComponent(VehicleRoot);

	ChassisSuspensionPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ChassisSuspensionPivot"));
	ChassisSuspensionPivot->SetupAttachment(VehicleRoot);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(ChassisSuspensionPivot);
	BodyMesh->SetCollisionProfileName(TEXT("BlockAll"));

	WindshieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WindshieldMesh"));
	WindshieldMesh->SetupAttachment(ChassisSuspensionPivot);
	WindshieldMesh->SetCollisionProfileName(TEXT("BlockAll"));

	PlayerSeatAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("PlayerSeatAnchor"));
	PlayerSeatAnchor->SetupAttachment(ChassisSuspensionPivot);
}

void AK151Vehicle::BeginPlay()
{
	Super::BeginPlay();
}

void AK151Vehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDriving && ActiveSpline)
	{
		UpdateSplineMovement(DeltaTime);
	}
	else if (CurrentSpeedCmPerSec > KINDA_SMALL_NUMBER)
	{
		CurrentSpeedCmPerSec = FMath::FInterpConstantTo(CurrentSpeedCmPerSec, 0.0f, DeltaTime, AccelerationRate * 1.5f);
		if (ActiveSpline)
		{
			UpdateSplineMovement(DeltaTime);
		}
	}

	UpdateSuspensionShake(DeltaTime);
}

void AK151Vehicle::StartDriveAlongSpline(USplineComponent* TargetSpline, float SpeedCmPerSec, bool bInReverse)
{
	if (!TargetSpline)
	{
		return;
	}

	ActiveSpline = TargetSpline;
	TargetSpeedCmPerSec = FMath::Max(0.0f, SpeedCmPerSec);
	bReverseMode = bInReverse;
	bEngineRunning = true;
	bIsDriving = true;

	const float SplineLength = ActiveSpline->GetSplineLength();
	CurrentSplineDistance = bReverseMode ? SplineLength : 0.0f;
}

void AK151Vehicle::StopVehicle()
{
	bIsDriving = false;
	TargetSpeedCmPerSec = 0.0f;
}

void AK151Vehicle::SetEngineRunning(bool bNewEngineRunning)
{
	bEngineRunning = bNewEngineRunning;
	if (!bEngineRunning)
	{
		StopVehicle();
	}
}

void AK151Vehicle::ApplyWindshieldBulletImpact(const FVector& WorldHitLocation, const FVector& WorldHitNormal)
{
	++WindshieldCrackCount;

	if (WindshieldCrackDecalMaterial && WindshieldMesh)
	{
		const FRotator DecalRotation = (-WorldHitNormal).Rotation();
		UDecalComponent* CrackDecal = UGameplayStatics::SpawnDecalAttached(
			WindshieldCrackDecalMaterial,
			CrackDecalSize,
			WindshieldMesh,
			NAME_None,
			WorldHitLocation,
			DecalRotation,
			EAttachLocation::KeepWorldPosition,
			0.0f // 영구 유지 (전투 중 방탄유리 거미줄 유지)
		);

		if (CrackDecal)
		{
			CrackDecal->SetFadeScreenSize(0.0001f);
		}
	}

	if (GlassImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, GlassImpactSound, WorldHitLocation);
	}

	OnWindshieldCracked.Broadcast(WindshieldCrackCount, WorldHitLocation);
}

void AK151Vehicle::ApplyArmorRicochet(const FVector& WorldHitLocation)
{
	if (ArmorRicochetSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ArmorRicochetSound, WorldHitLocation);
	}

	OnArmorRicochet.Broadcast(WorldHitLocation);
}

void AK151Vehicle::UpdateSplineMovement(float DeltaTime)
{
	if (!ActiveSpline)
	{
		return;
	}

	CurrentSpeedCmPerSec = FMath::FInterpConstantTo(CurrentSpeedCmPerSec, TargetSpeedCmPerSec, DeltaTime, AccelerationRate);

	const float SplineLength = ActiveSpline->GetSplineLength();
	const float DirectionSign = bReverseMode ? -1.0f : 1.0f;
	CurrentSplineDistance = FMath::Clamp(CurrentSplineDistance + (CurrentSpeedCmPerSec * DeltaTime * DirectionSign), 0.0f, SplineLength);

	const FVector NewLocation = ActiveSpline->GetLocationAtDistanceAlongSpline(CurrentSplineDistance, ESplineCoordinateSpace::World);
	FRotator NewRotation = ActiveSpline->GetRotationAtDistanceAlongSpline(CurrentSplineDistance, ESplineCoordinateSpace::World);

	// 후진 이탈 시 차체 전면은 창고 방향(정방향)을 바라본 채 뒤로 이동
	if (bReverseMode)
	{
		NewRotation.Yaw += 180.0f;
	}

	SetActorLocationAndRotation(NewLocation, NewRotation);

	const bool bReachedEnd = (!bReverseMode && CurrentSplineDistance >= SplineLength - KINDA_SMALL_NUMBER)
		|| (bReverseMode && CurrentSplineDistance <= KINDA_SMALL_NUMBER);

	if (bIsDriving && bReachedEnd)
	{
		bIsDriving = false;
		TargetSpeedCmPerSec = 0.0f;
		CurrentSpeedCmPerSec = 0.0f;
		OnRouteCompleted.Broadcast(bReverseMode);
	}
}

void AK151Vehicle::UpdateSuspensionShake(float DeltaTime)
{
	if (!ChassisSuspensionPivot)
	{
		return;
	}

	if (!bEngineRunning)
	{
		ChassisSuspensionPivot->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
		return;
	}

	// 엔진 아이들링 미세 진동 + 주행 속도에 비례한 자갈밭 서스펜션 출렁임
	const float SpeedAlpha = FMath::Clamp(CurrentSpeedCmPerSec / 900.0f, 0.0f, 1.5f);
	SuspensionTimeAccumulator += DeltaTime * (2.5f + SuspensionFrequency * SpeedAlpha);

	const float IdleJitterZ = FMath::Sin(SuspensionTimeAccumulator * 3.7f) * 0.12f;
	const float DriveBounceZ = FMath::Sin(SuspensionTimeAccumulator) * SuspensionBounceAmplitude * SpeedAlpha;
	const float DriveRoll = FMath::Cos(SuspensionTimeAccumulator * 0.73f) * SuspensionRollAmplitude * SpeedAlpha;
	const float DrivePitch = FMath::Sin(SuspensionTimeAccumulator * 1.15f) * (SuspensionRollAmplitude * 0.5f) * SpeedAlpha;

	ChassisSuspensionPivot->SetRelativeLocation(FVector(0.0f, 0.0f, IdleJitterZ + DriveBounceZ));
	ChassisSuspensionPivot->SetRelativeRotation(FRotator(DrivePitch, 0.0f, DriveRoll));
}
