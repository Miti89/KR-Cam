#include "RCam/RCamComponent.h"

URCamComponent::URCamComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URCamComponent::BeginPlay()
{
	Super::BeginPlay();
}

void URCamComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CurrentState == ERCamState::Off)
	{
		return;
	}

	ElapsedMissionSeconds += static_cast<double>(DeltaTime);

	if (BatteryDrainPerMinute > 0.0f && BatteryPercent > 0.0f)
	{
		const float DrainDelta = (BatteryDrainPerMinute / 60.0f) * DeltaTime;
		SetBatteryPercent(BatteryPercent - DrainDelta);
	}
}

void URCamComponent::SetRCamState(ERCamState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	const ERCamState OldState = CurrentState;
	CurrentState = NewState;
	OnRCamStateChanged.Broadcast(OldState, NewState);
}

void URCamComponent::DisconnectAntennaToLocalRec()
{
	if (CurrentState == ERCamState::Off)
	{
		return;
	}

	SetRCamState(ERCamState::LocalRec);
}

void URCamComponent::InitializeChapterClock(int32 StartHour, int32 StartMinute, int32 StartSecond, float InitialBatteryPercent)
{
	const int32 ClampedHour = FMath::Clamp(StartHour, 0, 23);
	const int32 ClampedMinute = FMath::Clamp(StartMinute, 0, 59);
	const int32 ClampedSecond = FMath::Clamp(StartSecond, 0, 59);

	ElapsedMissionSeconds = static_cast<double>(ClampedHour * 3600 + ClampedMinute * 60 + ClampedSecond);
	bBatteryDepletedBroadcasted = false;
	SetBatteryPercent(InitialBatteryPercent);
}

void URCamComponent::SetBatteryPercent(float NewBatteryPercent)
{
	const float Clamped = FMath::Clamp(NewBatteryPercent, 0.0f, 100.0f);
	if (FMath::IsNearlyEqual(BatteryPercent, Clamped, KINDA_SMALL_NUMBER))
	{
		return;
	}

	BatteryPercent = Clamped;
	OnRCamBatteryUpdated.Broadcast(BatteryPercent);

	if (BatteryPercent <= 0.0f)
	{
		SetRCamState(ERCamState::Off);
		if (!bBatteryDepletedBroadcasted)
		{
			bBatteryDepletedBroadcasted = true;
			OnRCamBatteryDepleted.Broadcast();
		}
	}
	else if (BatteryPercent <= LowBatteryThreshold && CurrentState != ERCamState::LowBattery)
	{
		SetRCamState(ERCamState::LowBattery);
	}
}

FString URCamComponent::GetFormattedMissionTime() const
{
	const int32 TotalSeconds = static_cast<int32>(FMath::FloorToDouble(ElapsedMissionSeconds)) % 86400;
	const int32 Hours = TotalSeconds / 3600;
	const int32 Minutes = (TotalSeconds % 3600) / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FString::Printf(TEXT("%02d:%02d:%02d"), Hours, Minutes, Seconds);
}

FString URCamComponent::GetStateDisplayLabel() const
{
	switch (CurrentState)
	{
	case ERCamState::LiveConnected:
		return TEXT("● LIVE (지휘통제실 연결됨)");
	case ERCamState::SignalJammed:
		return TEXT("▲ SIGNAL LOST");
	case ERCamState::LocalRec:
		return TEXT("● LOCAL REC");
	case ERCamState::LowBattery:
		return TEXT("● LOCAL REC [LOW BAT]");
	case ERCamState::Off:
	default:
		return TEXT("OFF");
	}
}

FString URCamComponent::GetFormattedHUDString() const
{
	const int32 DisplayBattery = FMath::Clamp(FMath::RoundToInt(BatteryPercent), 0, 100);
	return FString::Printf(
		TEXT("%s | %s | %s | BAT %02d%%"),
		*UnitIdentifier,
		*GetFormattedMissionTime(),
		*GetStateDisplayLabel(),
		DisplayBattery
	);
}
