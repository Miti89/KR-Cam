#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RCam/RCamComponent.h"
#include "RCamHUDWidget.generated.h"

class UTextBlock;
class UImage;

/**
 * R-CAM 헬멧 바디캠 오버레이 UMG 위젯 베이스 클래스.
 * UMG 디자이너에서 Text_HeaderBar, Image_RecDot, Text_Subtitle을 BindWidget으로 배치합니다.
 */
UCLASS(Abstract, Blueprintable)
class KRCAM_API URCamHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 플레이어의 URCamComponent에 위젯을 바인딩합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|HUD")
	void BindToRCamComponent(URCamComponent* InRCamComponent);

	/** 현장 대사/무전 자막을 표시합니다. */
	UFUNCTION(BlueprintCallable, Category = "KRCam|HUD")
	void ShowSubtitle(const FText& SpeakerDisplayName, const FText& SubtitleText, bool bIsRadioChannel);

	UFUNCTION(BlueprintCallable, Category = "KRCam|HUD")
	void ClearSubtitle();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 상태 전환 시 글리치/암전 애니메이션을 UMG Blueprint에서 재생하기 위한 훅 */
	UFUNCTION(BlueprintImplementableEvent, Category = "KRCam|HUD")
	void BP_OnRCamStateVisualUpdated(ERCamState NewState);

	/** Ch.5 배터리 0% 도달 시 1% -> 즉시 암전 연출 훅 */
	UFUNCTION(BlueprintImplementableEvent, Category = "KRCam|HUD")
	void BP_OnRCamPowerOffBlackout();

	/** 상단 바디캠 메타데이터 텍스트: "74DIV-MOB-1PLT // R-CAM v1.2 | 01:32:14 | ..." */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_HeaderBar;

	/** 우상단/좌상단 녹화 점멸 인디케이터 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_RecDot;

	/** 하단 건조한 자막 출력용 텍스트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Subtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|HUD")
	float RecDotBlinkInterval = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|HUD")
	FLinearColor LiveDotColor = FLinearColor(0.95f, 0.12f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|HUD")
	FLinearColor LocalRecDotColor = FLinearColor(0.95f, 0.65f, 0.10f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|HUD")
	FLinearColor LowBatteryColor = FLinearColor(1.0f, 0.18f, 0.18f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KRCam|HUD")
	FLinearColor NormalTextColor = FLinearColor(0.92f, 0.94f, 0.92f, 0.90f);

private:
	UPROPERTY()
	TWeakObjectPtr<URCamComponent> BoundRCam;

	float BlinkTimer = 0.0f;
	bool bRecDotVisible = true;

	UFUNCTION()
	void HandleRCamStateChanged(ERCamState OldState, ERCamState NewState);

	UFUNCTION()
	void HandleRCamBatteryDepleted();

	void RefreshHeaderText();
	void RefreshStateColors(ERCamState State);
};
