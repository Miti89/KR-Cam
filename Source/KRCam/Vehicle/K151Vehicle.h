#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "K151Vehicle.generated.h"

class USplineComponent;
class UStaticMeshComponent;
class USceneComponent;
class UMaterialInterface;
class UDecalComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnK151WindshieldCracked, int32, TotalCrackCount, FVector, WorldHitLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnK151ArmorRicochet, FVector, WorldHitLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnK151RouteCompleted, bool, bWasReverseEscape);

/**
 * 대한민국 육군 소형전술차량 '현마(K151)' — Ch.1 출동 및 후진 이탈용 레일(Spline) 기반 전술 차량.
 * 플레이어가 직접 운전하지 않고 최민수 일병이 운전하므로 물리 버그 없이 시네마틱 주행,
 * 방탄유리 거미줄 균열 데칼, 방탄 차체 도탄음, 서스펜션 진동을 안정적으로 제어합니다.
 */
UCLASS(Blueprintable)
class KRCAM_API AK151Vehicle : public AActor
{
	GENERATED_BODY()

public:
	AK151Vehicle();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** 지정된 Spline 경로를 따라 주행을 시작합니다. (bInReverse=true 시 Ch.1 후진 이탈 모드) */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Vehicle")
	void StartDriveAlongSpline(USplineComponent* TargetSpline, float SpeedCmPerSec = 900.0f, bool bInReverse = false);

	/** 차량을 부드럽게 정지시킵니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Vehicle")
	void StopVehicle();

	/** 방탄유리에 탄환이 명중했을 때 거미줄 균열 데칼을 스폰하고 대사 트리거 이벤트를 발행합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Vehicle|Combat")
	void ApplyWindshieldBulletImpact(const FVector& WorldHitLocation, const FVector& WorldHitNormal);

	/** 방탄 차체에 탄환이 튕겼을 때 도탄 이벤트를 발행합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Vehicle|Combat")
	void ApplyArmorRicochet(const FVector& WorldHitLocation);

	/** 시동 상태 제어 (Ch.1: "시동 절대 끄지 마라!") */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Vehicle")
	void SetEngineRunning(bool bNewEngineRunning);

	UFUNCTION(BlueprintPure, Category = "KRCam|Vehicle")
	bool IsDriving() const { return bIsDriving; }

	UFUNCTION(BlueprintPure, Category = "KRCam|Vehicle")
	bool IsEngineRunning() const { return bEngineRunning; }

	UFUNCTION(BlueprintPure, Category = "KRCam|Vehicle")
	int32 GetWindshieldCrackCount() const { return WindshieldCrackCount; }

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KRCam|Vehicle|Components")
	TObjectPtr<USceneComponent> VehicleRoot;

	/** 서스펜션 진동이 적용되는 차체 피벗 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KRCam|Vehicle|Components")
	TObjectPtr<USceneComponent> ChassisSuspensionPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KRCam|Vehicle|Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** 방탄유리 분리 메쉬 (피격 판정 및 데칼 부착 대상) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KRCam|Vehicle|Components")
	TObjectPtr<UStaticMeshComponent> WindshieldMesh;

	/** 조수석 뒤/후석 김선재 탑승 카메라 앵커 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "KRCam|Vehicle|Components")
	TObjectPtr<USceneComponent> PlayerSeatAnchor;

	/** 거미줄 방탄유리 균열 데칼 머티리얼 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Effects")
	TObjectPtr<UMaterialInterface> WindshieldCrackDecalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Effects")
	FVector CrackDecalSize = FVector(12.0f, 24.0f, 24.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Audio")
	TObjectPtr<USoundBase> GlassImpactSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Audio")
	TObjectPtr<USoundBase> ArmorRicochetSound;

	/** 주행 시 노면/자갈밭 서스펜션 흔들림 강도 (도/cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Motion")
	float SuspensionBounceAmplitude = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Motion")
	float SuspensionRollAmplitude = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Motion")
	float SuspensionFrequency = 9.0f;

	/** 가속/감속 보간 속도 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Vehicle|Motion")
	float AccelerationRate = 450.0f;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Vehicle|Events")
	FOnK151WindshieldCracked OnWindshieldCracked;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Vehicle|Events")
	FOnK151ArmorRicochet OnArmorRicochet;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Vehicle|Events")
	FOnK151RouteCompleted OnRouteCompleted;

private:
	UPROPERTY()
	TObjectPtr<USplineComponent> ActiveSpline;

	bool bIsDriving = false;
	bool bReverseMode = false;
	bool bEngineRunning = true;

	float TargetSpeedCmPerSec = 0.0f;
	float CurrentSpeedCmPerSec = 0.0f;
	float CurrentSplineDistance = 0.0f;
	float SuspensionTimeAccumulator = 0.0f;
	int32 WindshieldCrackCount = 0;

	void UpdateSplineMovement(float DeltaTime);
	void UpdateSuspensionShake(float DeltaTime);
};
