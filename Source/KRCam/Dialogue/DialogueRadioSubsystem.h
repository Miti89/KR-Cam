#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Dialogue/DialogueTypes.h"
#include "DialogueRadioSubsystem.generated.h"

class UAudioComponent;
class UDataTable;
class USoundBase;
class URCamHUDWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDialogueLineStarted, FName, RowName, const FKRCamDialogueRow&, RowData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueSequenceCompleted, FName, LastRowName);

/**
 * 현장 육성·군 무전·개인폰 통화를 DataTable(DT_Dialogue_Ch1 등) 기반으로
 * 순차 자동 재생(NextRowName 체이닝)하는 WorldSubsystem.
 */
UCLASS()
class KRCAM_API UDialogueRadioSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** 활성 대화 DataTable을 설정합니다. (예: DT_Dialogue_Ch1) */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Dialogue")
	void SetDialogueDataTable(UDataTable* InDataTable);

	/** 자막 출력을 연동할 R-CAM HUD 위젯을 등록합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Dialogue")
	void RegisterHUDWidget(URCamHUDWidget* InHUDWidget);

	/** 무전(Radio) 채널 시작/종료 시 재생할 PTT 치직 노이즈 사운드를 설정합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Dialogue")
	void SetRadioPttSounds(USoundBase* InStartPttSound, USoundBase* InEndPttSound);

	/** 지정한 RowName부터 대사 시퀀스 재생을 시작합니다. (기존 재생 중인 대사는 중단) */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Dialogue")
	bool PlayDialogueSequence(FName StartRowName);

	/** 현재 재생 중인 대사 및 체이닝 타이머를 즉시 중단합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|Dialogue")
	void StopDialogue();

	UFUNCTION(BlueprintPure, Category = "KRCam|Dialogue")
	bool IsPlayingDialogue() const { return bIsPlaying; }

	UFUNCTION(BlueprintPure, Category = "KRCam|Dialogue")
	FName GetCurrentRowName() const { return CurrentRowName; }

	/** 화자 Enum을 한국군 고증 표시명으로 변환합니다. */
	UFUNCTION(BlueprintPure, Category = "KRCam|Dialogue")
	static FText GetSpeakerDisplayName(EDialogueSpeaker Speaker);

public:
	/** 음성 클립이 아직 연결되지 않은 프로토타입 단계에서 자막 길이에 비례해 유지할 초당 글자 수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Dialogue", meta = (ClampMin = "1.0"))
	float FallbackCharsPerSecond = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|Dialogue", meta = (ClampMin = "0.5"))
	float MinFallbackLineDuration = 1.8f;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Dialogue|Events")
	FOnDialogueLineStarted OnDialogueLineStarted;

	UPROPERTY(BlueprintAssignable, Category = "KRCam|Dialogue|Events")
	FOnDialogueSequenceCompleted OnDialogueSequenceCompleted;

private:
	UPROPERTY()
	TObjectPtr<UDataTable> ActiveDataTable;

	UPROPERTY()
	TWeakObjectPtr<URCamHUDWidget> BoundHUDWidget;

	UPROPERTY()
	TObjectPtr<UAudioComponent> ActiveVoiceAudioComponent;

	UPROPERTY()
	TObjectPtr<USoundBase> RadioStartPttSound;

	UPROPERTY()
	TObjectPtr<USoundBase> RadioEndPttSound;

	FTimerHandle LineFinishTimerHandle;
	FTimerHandle NextLineDelayTimerHandle;

	bool bIsPlaying = false;
	FName CurrentRowName = NAME_None;
	FKRCamDialogueRow CurrentRowCopy;

	void PlayRowInternal(FName RowName);
	void HandleCurrentLineFinished();
	void AdvanceToNextLine();
	float EstimateFallbackDuration(const FText& SubtitleText) const;
};
