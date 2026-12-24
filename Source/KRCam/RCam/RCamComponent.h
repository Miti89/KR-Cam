#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RCamComponent.generated.h"

UENUM(BlueprintType)
enum class ERCamState : uint8
{
	LiveConnected  UMETA(DisplayName = "LIVE (지휘통제실 연결됨)"),
	SignalJammed   UMETA(DisplayName = "SIGNAL LOST / JAMMED"),
	LocalRec       UMETA(DisplayName = "LOCAL REC"),
	LowBattery     UMETA(DisplayName = "LOW BATTERY"),
	Off            UMETA(DisplayName = "OFF")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRCamStateChanged, ERCamState, OldState, ERCamState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRCamBatteryUpdated, float, BatteryPercent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRCamBatteryDepleted);

/**
 * 제74보병사단 야전 시범사업 헬멧 측면 바디캠(R-CAM) 상태·시각·배터리 관리 컴포넌트.
 * UMG HUD 및 M_PP_RCam 포스트 프로세스 파라미터와 바인딩하여 사용합니다.
 */
UCLASS(ClassGroup=(KRCam), meta=(BlueprintSpawnableComponent))
class KRCAM_API URCamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URCamComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** R-CAM 동작 상태를 전환합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|RCam")
	void SetRCamState(ERCamState NewState);

	/** Ch.2 안테나 선 분리 이벤트: LIVE 송출을 끊고 LOCAL REC로 전환합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|RCam")
	void DisconnectAntennaToLocalRec();

	/** 챕터 시작 시각(초 단위, 예: 01:32:14 = 5534)과 배터리를 초기화합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|RCam")
	void InitializeChapterClock(int32 StartHour, int32 StartMinute, int32 StartSecond, float InitialBatteryPercent);

	/** 배터리를 직접 설정합니다 (Ch.5 14% -> 01% 연출 제어용). */
	UFUNCTION(BlueprintCallable, Category = "KRCam|RCam")
	void SetBatteryPercent(float NewBatteryPercent);

	/** 현재 R-CAM HUD 상단 문자열을 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "KRCam|RCam")
	FString GetFormattedHUDString() const;

	/** 현재 인게임 시각(HH:MM:SS)을 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "KRCam|RCam")
	FString GetFormattedMissionTime() const;

	UFUNCTION(BlueprintPure, Category = "KRCam|RCam")
	ERCamState GetCurrentState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "KRCam|RCam")
	float GetBatteryPercent() const { return BatteryPercent; }

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|RCam")
	FString UnitIdentifier = TEXT("74DIV-MOB-1PLT // R-CAM v1.2");

	/** 분당 배터리 소모량 (%) — 0이면 이벤트 스크립트로만 제어합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|RCam", meta = (ClampMin = "0.0"))
	float BatteryDrainPerMinute = 0.25f;

	/** 이 수치 이하로 내려가면 LowBattery 상태로 전환됩니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|RCam", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float LowBatteryThreshold = 15.0f;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|RCam|Events")
	FOnRCamStateChanged OnRCamStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|RCam|Events")
	FOnRCamBatteryUpdated OnRCamBatteryUpdated;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|RCam|Events")
	FOnRCamBatteryDepleted OnRCamBatteryDepleted;

private:
	UPROPERTY(VisibleAnywhere, Category = "KRCam|RCam")
	ERCamState CurrentState = ERCamState::LiveConnected;

	UPROPERTY(VisibleAnywhere, Category = "KRCam|RCam")
	float BatteryPercent = 98.0f;

	/** 00:00:00 기준 누적 초 (기본값 01:32:14) */
	double ElapsedMissionSeconds = 1 * 3600 + 32 * 60 + 14;

	bool bBatteryDepletedBroadcasted = false;

	FString GetStateDisplayLabel() const;
};
