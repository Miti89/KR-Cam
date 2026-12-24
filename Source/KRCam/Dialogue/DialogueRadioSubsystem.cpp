#include "Dialogue/DialogueRadioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UI/RCamHUDWidget.h"

void UDialogueRadioSubsystem::Deinitialize()
{
	StopDialogue();
	Super::Deinitialize();
}

void UDialogueRadioSubsystem::SetDialogueDataTable(UDataTable* InDataTable)
{
	ActiveDataTable = InDataTable;
}

void UDialogueRadioSubsystem::RegisterHUDWidget(URCamHUDWidget* InHUDWidget)
{
	BoundHUDWidget = InHUDWidget;
}

void UDialogueRadioSubsystem::SetRadioPttSounds(USoundBase* InStartPttSound, USoundBase* InEndPttSound)
{
	RadioStartPttSound = InStartPttSound;
	RadioEndPttSound = InEndPttSound;
}

bool UDialogueRadioSubsystem::PlayDialogueSequence(FName StartRowName)
{
	if (!ActiveDataTable || StartRowName.IsNone())
	{
		return false;
	}

	const FKRCamDialogueRow* Row = ActiveDataTable->FindRow<FKRCamDialogueRow>(StartRowName, TEXT("PlayDialogueSequence"));
	if (!Row)
	{
		return false;
	}

	StopDialogue();
	bIsPlaying = true;
	PlayRowInternal(StartRowName);
	return true;
}

void UDialogueRadioSubsystem::StopDialogue()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LineFinishTimerHandle);
		World->GetTimerManager().ClearTimer(NextLineDelayTimerHandle);
	}

	if (ActiveVoiceAudioComponent)
	{
		ActiveVoiceAudioComponent->Stop();
		ActiveVoiceAudioComponent = nullptr;
	}

	if (URCamHUDWidget* HUD = BoundHUDWidget.Get())
	{
		HUD->ClearSubtitle();
	}

	bIsPlaying = false;
	CurrentRowName = NAME_None;
}

FText UDialogueRadioSubsystem::GetSpeakerDisplayName(EDialogueSpeaker Speaker)
{
	switch (Speaker)
	{
	case EDialogueSpeaker::KimSeonJae:
		return FText::FromString(TEXT("김선재 보급관"));
	case EDialogueSpeaker::KwakMinSeong:
		return FText::FromString(TEXT("곽민성 소대장"));
	case EDialogueSpeaker::LeeDoHyun:
		return FText::FromString(TEXT("이도현 병장"));
	case EDialogueSpeaker::ChoiMinSu:
		return FText::FromString(TEXT("최민수 일병"));
	case EDialogueSpeaker::CommandCenter:
		return FText::FromString(TEXT("지휘통제실"));
	case EDialogueSpeaker::OlderBrother:
		return FText::FromString(TEXT("친형 (육군본부)"));
	case EDialogueSpeaker::Defector:
		return FText::FromString(TEXT("망명자"));
	case EDialogueSpeaker::UnknownOfficer:
	default:
		return FText::FromString(TEXT("낯선 상급자"));
	}
}

void UDialogueRadioSubsystem::PlayRowInternal(FName RowName)
{
	UWorld* World = GetWorld();
	if (!World || !ActiveDataTable)
	{
		StopDialogue();
		return;
	}

	const FKRCamDialogueRow* Row = ActiveDataTable->FindRow<FKRCamDialogueRow>(RowName, TEXT("PlayRowInternal"));
	if (!Row)
	{
		const FName LastRow = CurrentRowName;
		StopDialogue();
		OnDialogueSequenceCompleted.Broadcast(LastRow);
		return;
	}

	CurrentRowName = RowName;
	CurrentRowCopy = *Row;

	const bool bIsRadio = (CurrentRowCopy.Channel == EDialogueChannel::Radio);
	if (bIsRadio && RadioStartPttSound)
	{
		UGameplayStatics::PlaySound2D(World, RadioStartPttSound);
	}

	if (URCamHUDWidget* HUD = BoundHUDWidget.Get())
	{
		HUD->ShowSubtitle(GetSpeakerDisplayName(CurrentRowCopy.Speaker), CurrentRowCopy.SubtitleText, bIsRadio);
	}

	OnDialogueLineStarted.Broadcast(CurrentRowName, CurrentRowCopy);

	float LineDuration = EstimateFallbackDuration(CurrentRowCopy.SubtitleText);
	if (!CurrentRowCopy.VoiceClip.IsNull())
	{
		if (USoundBase* LoadedClip = CurrentRowCopy.VoiceClip.LoadSynchronous())
		{
			ActiveVoiceAudioComponent = UGameplayStatics::SpawnSound2D(World, LoadedClip);
			const float ClipDuration = LoadedClip->GetDuration();
			if (ClipDuration > 0.05f && ClipDuration < INDEFINITELY_LOOPING_DURATION)
			{
				LineDuration = ClipDuration;
			}
		}
	}

	World->GetTimerManager().SetTimer(
		LineFinishTimerHandle,
		this,
		&UDialogueRadioSubsystem::HandleCurrentLineFinished,
		LineDuration,
		false
	);
}

void UDialogueRadioSubsystem::HandleCurrentLineFinished()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		StopDialogue();
		return;
	}

	if (CurrentRowCopy.Channel == EDialogueChannel::Radio && RadioEndPttSound)
	{
		UGameplayStatics::PlaySound2D(World, RadioEndPttSound);
	}

	ActiveVoiceAudioComponent = nullptr;

	if (CurrentRowCopy.NextRowName.IsNone())
	{
		const FName LastRow = CurrentRowName;
		StopDialogue();
		OnDialogueSequenceCompleted.Broadcast(LastRow);
		return;
	}

	if (URCamHUDWidget* HUD = BoundHUDWidget.Get())
	{
		HUD->ClearSubtitle();
	}

	if (CurrentRowCopy.PostDelaySeconds > KINDA_SMALL_NUMBER)
	{
		World->GetTimerManager().SetTimer(
			NextLineDelayTimerHandle,
			this,
			&UDialogueRadioSubsystem::AdvanceToNextLine,
			CurrentRowCopy.PostDelaySeconds,
			false
		);
	}
	else
	{
		AdvanceToNextLine();
	}
}

void UDialogueRadioSubsystem::AdvanceToNextLine()
{
	if (!bIsPlaying)
	{
		return;
	}

	PlayRowInternal(CurrentRowCopy.NextRowName);
}

float UDialogueRadioSubsystem::EstimateFallbackDuration(const FText& SubtitleText) const
{
	const int32 CharCount = SubtitleText.ToString().Len();
	const float Estimated = static_cast<float>(CharCount) / FMath::Max(FallbackCharsPerSecond, 1.0f);
	return FMath::Max(MinFallbackLineDuration, Estimated);
}
