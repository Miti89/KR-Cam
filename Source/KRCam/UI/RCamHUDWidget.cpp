#include "UI/RCamHUDWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

void URCamHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ClearSubtitle();
}

void URCamHUDWidget::NativeDestruct()
{
	if (URCamComponent* RCam = BoundRCam.Get())
	{
		RCam->OnRCamStateChanged.RemoveDynamic(this, &URCamHUDWidget::HandleRCamStateChanged);
		RCam->OnRCamBatteryDepleted.RemoveDynamic(this, &URCamHUDWidget::HandleRCamBatteryDepleted);
	}

	Super::NativeDestruct();
}

void URCamHUDWidget::BindToRCamComponent(URCamComponent* InRCamComponent)
{
	if (URCamComponent* Previous = BoundRCam.Get())
	{
		Previous->OnRCamStateChanged.RemoveDynamic(this, &URCamHUDWidget::HandleRCamStateChanged);
		Previous->OnRCamBatteryDepleted.RemoveDynamic(this, &URCamHUDWidget::HandleRCamBatteryDepleted);
	}

	BoundRCam = InRCamComponent;

	if (URCamComponent* RCam = BoundRCam.Get())
	{
		RCam->OnRCamStateChanged.AddDynamic(this, &URCamHUDWidget::HandleRCamStateChanged);
		RCam->OnRCamBatteryDepleted.AddDynamic(this, &URCamHUDWidget::HandleRCamBatteryDepleted);

		RefreshHeaderText();
		RefreshStateColors(RCam->GetCurrentState());
		BP_OnRCamStateVisualUpdated(RCam->GetCurrentState());
	}
}

void URCamHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	URCamComponent* RCam = BoundRCam.Get();
	if (!RCam)
	{
		return;
	}

	RefreshHeaderText();

	if (Image_RecDot)
	{
		const ERCamState State = RCam->GetCurrentState();
		if (State == ERCamState::Off || State == ERCamState::SignalJammed)
		{
			Image_RecDot->SetVisibility(ESlateVisibility::Hidden);
		}
		else
		{
			BlinkTimer += InDeltaTime;
			if (BlinkTimer >= RecDotBlinkInterval)
			{
				BlinkTimer = 0.0f;
				bRecDotVisible = !bRecDotVisible;
				Image_RecDot->SetVisibility(bRecDotVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
			}
		}
	}
}

void URCamHUDWidget::ShowSubtitle(const FText& SpeakerDisplayName, const FText& SubtitleText, bool bIsRadioChannel)
{
	if (!Text_Subtitle)
	{
		return;
	}

	const FString Formatted = bIsRadioChannel
		? FString::Printf(TEXT("[%s (무전)] %s"), *SpeakerDisplayName.ToString(), *SubtitleText.ToString())
		: FString::Printf(TEXT("%s: %s"), *SpeakerDisplayName.ToString(), *SubtitleText.ToString());

	Text_Subtitle->SetText(FText::FromString(Formatted));
	Text_Subtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URCamHUDWidget::ClearSubtitle()
{
	if (Text_Subtitle)
	{
		Text_Subtitle->SetText(FText::GetEmpty());
		Text_Subtitle->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URCamHUDWidget::HandleRCamStateChanged(ERCamState OldState, ERCamState NewState)
{
	RefreshHeaderText();
	RefreshStateColors(NewState);
	BP_OnRCamStateVisualUpdated(NewState);
}

void URCamHUDWidget::HandleRCamBatteryDepleted()
{
	ClearSubtitle();
	BP_OnRCamPowerOffBlackout();
}

void URCamHUDWidget::RefreshHeaderText()
{
	if (Text_HeaderBar && BoundRCam.IsValid())
	{
		Text_HeaderBar->SetText(FText::FromString(BoundRCam->GetFormattedHUDString()));
	}
}

void URCamHUDWidget::RefreshStateColors(ERCamState State)
{
	if (Text_HeaderBar)
	{
		const FLinearColor HeaderColor = (State == ERCamState::LowBattery || State == ERCamState::SignalJammed)
			? LowBatteryColor
			: NormalTextColor;
		Text_HeaderBar->SetColorAndOpacity(FSlateColor(HeaderColor));
	}

	if (Image_RecDot)
	{
		const FLinearColor DotColor = (State == ERCamState::LiveConnected) ? LiveDotColor : LocalRecDotColor;
		Image_RecDot->SetColorAndOpacity(DotColor);
	}
}
