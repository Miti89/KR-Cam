#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ch1SequenceDirector.generated.h"

class AK151Vehicle;
class USplineComponent;
class UDataTable;
class URCamComponent;
class URCamHUDWidget;

UENUM(BlueprintType)
enum class ECh1Stage : uint8
{
	NotStarted            UMETA(DisplayName = "미시작"),
	Scene1_ApproachDrive  UMETA(DisplayName = "Scene 1: 현마 야간 출동"),
	Scene2_Inspection     UMETA(DisplayName = "Scene 2: 해안가 창고 수색"),
	Scene3_AmbushCover    UMETA(DisplayName = "Scene 3: 매복 피격 & 엄폐"),
	Scene3_ReverseEscape  UMETA(DisplayName = "Scene 3: 현마 후진 이탈"),
	Completed             UMETA(DisplayName = "Ch.1 완료")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCh1StageChanged, ECh1Stage, NewStage);

/**
 * Chapter 1 [01:30] 〈오인 신고〉 Scene 1~3 전체 진행을 총괄하는 레벨 디렉터 액터.
 * AK151Vehicle, UDialogueRadioSubsystem, URCamComponent 및 Level Sequencer 이벤트를 하나로 묶습니다.
 */
UCLASS(Blueprintable)
class KRCAM_API ACh1SequenceDirector : public AActor
{
	GENERATED_BODY()

public:
	ACh1SequenceDirector();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Scene 1 시작: R-CAM 초기화(01:32:14, BAT 98%), 현마 진입 주행 및 차내 대화 재생 */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Ch1")
	void BeginScene1_Approach(URCamComponent* PlayerRCam, URCamHUDWidget* PlayerHUD);

	/** Scene 2 시작: 웅덩이 방탄헬멧 발견 트리거에서 호출 */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Ch1")
	void BeginScene2_WarehouseInspection();

	/** Scene 3 매복 발동: 곽 소위 피격 연출 + 방탄유리 균열 + 최민수/상황실 무전 재생 */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Ch1")
	void TriggerScene3_Ambush(const FVector& WindshieldImpactPoint, const FVector& WindshieldImpactNormal);

	/** Scene 3 탈출 시작: 플레이어 현마 탑승 후 후진 이탈 실행 */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Ch1")
	void TriggerScene3_ReverseEscape();

	UFUNCTION(BlueprintPure, Category = "KRCam|Ch1")
	ECh1Stage GetCurrentStage() const { return CurrentStage; }

protected:
	/** 레벨 블루프린트/시퀀서에서 곽 소위 창고 접근 애니메이션을 재생하는 훅 */
	UFUNCTION(BlueprintImplementableEvent, Category = "KRCam|Ch1|Hooks")
	void BP_OnPlayKwakApproachSequence();

	/** 소음기 2발 발사 + 곽 소위 쓰러짐 시퀀서 + 암살조 AI 활성화 훅 */
	UFUNCTION(BlueprintImplementableEvent, Category = "KRCam|Ch1|Hooks")
	void BP_OnPlayAmbushAndKwakDownSequence();

	/** Ch.1 후진 이탈 완료 시 페이드 아웃 / Ch.2 전환 훅 */
	UFUNCTION(BlueprintImplementableEvent, Category = "KRCam|Ch1|Hooks")
	void BP_OnChapter1Completed();

public:
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "KRCam|Ch1|Refs")
	TObjectPtr<AK151Vehicle> HyunmaVehicle;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "KRCam|Ch1|Refs")
	TObjectPtr<AActor> ApproachSplineActor;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "KRCam|Ch1|Refs")
	TObjectPtr<AActor> EscapeSplineActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Ch1|Data")
	TObjectPtr<UDataTable> Ch1DialogueTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Ch1|Tuning")
	float ApproachDriveSpeed = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Ch1|Tuning")
	float ReverseEscapeSpeed = 1100.0f;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Ch1|Events")
	FOnCh1StageChanged OnStageChanged;

private:
	UPROPERTY(VisibleAnywhere, Category = "KRCam|Ch1")
	ECh1Stage CurrentStage = ECh1Stage::NotStarted;

	void SetStage(ECh1Stage NewStage);
	USplineComponent* ResolveSplineFromActor(AActor* SplineOwner) const;

	UFUNCTION()
	void HandleVehicleRouteCompleted(bool bWasReverseEscape);

	UFUNCTION()
	void HandleDialogueSequenceCompleted(FName LastRowName);
};
