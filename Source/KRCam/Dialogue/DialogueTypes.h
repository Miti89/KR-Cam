#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Sound/SoundBase.h"
#include "DialogueTypes.generated.h"

UENUM(BlueprintType)
enum class EDialogueChannel : uint8
{
	Direct        UMETA(DisplayName = "현장 육성"),
	Radio         UMETA(DisplayName = "군 무전기 (Bandpass + Static)"),
	PersonalPhone UMETA(DisplayName = "개인 휴대폰 통화 (친형)")
};

UENUM(BlueprintType)
enum class EDialogueSpeaker : uint8
{
	KimSeonJae     UMETA(DisplayName = "김선재 보급관"),
	KwakMinSeong   UMETA(DisplayName = "곽민성 소대장"),
	LeeDoHyun      UMETA(DisplayName = "이도현 병장"),
	ChoiMinSu      UMETA(DisplayName = "최민수 일병"),
	CommandCenter  UMETA(DisplayName = "지휘통제실"),
	OlderBrother   UMETA(DisplayName = "친형 (육군본부)"),
	Defector       UMETA(DisplayName = "망명자"),
	UnknownOfficer UMETA(DisplayName = "낯선 상급자")
};

/**
 * UE5 DataTable (DT_Dialogue) 행 구조체.
 * ElevenLabs STS로 생성한 한국어 보이스 클립과 자막·무전 채널을 매핑합니다.
 */
USTRUCT(BlueprintType)
struct KRCAM_API FKRCamDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	EDialogueSpeaker Speaker = EDialogueSpeaker::KimSeonJae;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	EDialogueChannel Channel = EDialogueChannel::Direct;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (MultiLine = true))
	FText SubtitleText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TSoftObjectPtr<USoundBase> VoiceClip;

	/** 대사 종료 후 다음 대사까지 대기 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (ClampMin = "0.0"))
	float PostDelaySeconds = 0.4f;

	/** 다음 연속 대사 RowName (비어 있으면 시퀀스 종료) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NextRowName = NAME_None;
};
