#pragma once

#include "CoreMinimal.h"
#include "GenericTeamAgentInterface.h"
#include "KRCamTeamTypes.generated.h"

/**
 * 제74보병사단 진영(Faction) 정의.
 * Ch.4 3번 부두 물류창고의 삼파전(주인공 분대 vs 사단 기동타격대 vs 정찰총국 암살조)을 지원합니다.
 */
UENUM(BlueprintType)
enum class EKRCamTeam : uint8
{
	Neutral         = 0 UMETA(DisplayName = "중립 / 민간인"),
	PlayerSquad     = 1 UMETA(DisplayName = "기동 1소대 (김선재/이도현/최민수)"),
	NorthAssassin   = 2 UMETA(DisplayName = "북한 정찰총국 암살조"),
	Div74StrikeTeam = 3 UMETA(DisplayName = "제74사단 기동타격대")
};

struct KRCAM_API FKRCamTeamAttitude
{
	/**
	 * 진영 간 피아 식별 판정.
	 * @param bCoverUpOrderActive true(Ch.2 후반~Ch.5)일 때 사단 기동타격대는 주인공 분대를 적대(Hostile)로 간주합니다.
	 */
	static ETeamAttitude::Type GetAttitude(FGenericTeamId TeamA, FGenericTeamId TeamB, bool bCoverUpOrderActive = false)
	{
		const EKRCamTeam A = static_cast<EKRCamTeam>(TeamA.GetId());
		const EKRCamTeam B = static_cast<EKRCamTeam>(TeamB.GetId());

		if (A == B)
		{
			return ETeamAttitude::Friendly;
		}

		if (A == EKRCamTeam::Neutral || B == EKRCamTeam::Neutral)
		{
			return ETeamAttitude::Neutral;
		}

		// 정찰총국 암살조는 모든 군 병력(주인공 분대, 사단 타격대)과 적대
		if (A == EKRCamTeam::NorthAssassin || B == EKRCamTeam::NorthAssassin)
		{
			return ETeamAttitude::Hostile;
		}

		// 주인공 분대 <-> 사단 기동타격대: 은폐 명령 발동 전엔 우호, 발동 후(Ch.4 삼파전)엔 적대
		if ((A == EKRCamTeam::PlayerSquad && B == EKRCamTeam::Div74StrikeTeam) ||
			(A == EKRCamTeam::Div74StrikeTeam && B == EKRCamTeam::PlayerSquad))
		{
			return bCoverUpOrderActive ? ETeamAttitude::Hostile : ETeamAttitude::Friendly;
		}

		return ETeamAttitude::Neutral;
	}
};
