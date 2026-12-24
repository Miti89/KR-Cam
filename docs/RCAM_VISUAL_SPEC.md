# R-CAM 비주얼 & 포스트 프로세스 설계서 (`M_PP_RCam` + `WBP_RCamHUD`)

헬멧 측면 마운트 바디캠(R-CAM v1.2)의 극사실적 영상미와 플레이어 멀미 방지 옵션을 동시에 만족시키기 위한 UE5 렌더링/UI 구현 규격입니다.

---

## 1. 카메라 마운트 & 광학 설정 (`AKRCamCharacter`)
* **소켓 위치**: 캐릭터 스켈레탈 메쉬의 `head` 본 기준 우측 측면 오프셋 (`X: +8cm, Y: +11cm, Z: +4cm`), 미세 하향 피치(`-2°`).
* **FOV (시야각)**: 기본 `98° ~ 105°` (멀미 완화 설정 시 `85°`까지 조절 가능).
* **노출(Auto Exposure — PostProcessVolume)**:
  * Metering Mode: `Auto Exposure Histogram`
  * Speed Up: `4.0` (전술 라이트 점등/가로등 직시 시 빠른 과노출 후 적응)
  * Speed Down: `1.5` (어두운 창고 진입 시 서서히 암순응)
  * Min/Max EV100: `-2.0 ~ +5.0`

---

## 2. 포스트 프로세스 머티리얼 (`M_PP_RCam`)
* **Material Domain**: `Post Process`
* **Blendable Location**: `After Tonemapping` (어안 왜곡과 압축 노이즈가 최종 영상에 적용되도록 설정)

### 2.1 머티리얼 파라미터 컬렉션 (`MPC_RCamVisual`)
블루프린트/설정 메뉴 및 `URCamComponent::OnRCamStateChanged`에서 실시간 제어합니다.

| 파라미터 이름 | 타입 | 기본값 | 용도 |
| :--- | :--- | :---: | :--- |
| `FisheyeStrength` | Scalar | `0.18` | 어안 렌즈 배럴 왜곡 강도 (`0.0` = 멀미 완화 Off) |
| `ChromaticAberration` | Scalar | `0.004` | 렌즈 외곽 RGB 색수차 |
| `NightISONoise` | Scalar | `0.06` | 저조도 영역(Luminance 낮을수록 증가) 디지털 ISO 노이즈 |
| `VignetteIntensity` | Scalar | `0.35` | 헬멧 측면 하우징 및 광각 렌즈 비네팅 |
| `JammingGlitch` | Scalar | `0.0` | Ch.2 재밍 / 피격 시 수평 스캔라인 찢어짐 & 블록 노이즈 (`0.0 ~ 1.0`) |
| `BlackoutAlpha` | Scalar | `0.0` | Ch.5 배터리 `01% -> 00%` 암전 연출 (`0.0 -> 1.0` 즉시 전환) |

### 2.2 노드 구현 흐름
1. **Barrel Distortion (어안 왜곡)**:
   * `ScreenPosition (UV)`를 중앙 기준 `(-0.5, -0.5)`로 이동 → 반지름 제곱 `r² = dot(centered, centered)` 계산
   * `DistortedUV = centered * (1.0 + FisheyeStrength * r²) + 0.5`
   * `0~1` 범위 밖은 검정 마스킹 처리(실제 광각 렌즈 베젤 느낌).
2. **외곽 색수차 (Chromatic Aberration)**:
   * `DistortedUV`에서 R 채널은 `+ChromaticAberration * r²`, B 채널은 `-ChromaticAberration * r²` 오프셋으로 `SceneTexture:PostProcessInput0` 샘플링.
3. **저조도 ISO 노이즈**:
   * `Luminance`가 낮은 어두운 픽셀에만 시간(`Time`) 기반 고속 그레인 노이즈를 가중 적용 (`lerp(NightISONoise, 0.01, saturate(Luma * 3.0))`).
4. **R-CAM 재밍 글리치 (`JammingGlitch > 0`)**:
   * 수평 띠(`frac(UV.y * 18.0 + Time * 7.0)`) 단위 UV 수평 시프트 + 채도 저하.

---

## 3. UMG HUD 레이아웃 (`WBP_RCamHUD` ← `URCamHUDWidget`)

```text
+-------------------------------------------------------------------------+
|  [●] 74DIV-MOB-1PLT // R-CAM v1.2 | 01:32:14 | ● LIVE (지휘통제실 연결됨) | BAT 98%  |
|                                                                         |
|                                                                         |
|                      (크로스헤어 없음 / 순수 바디캠 화면)                      |
|                                                                         |
|                                                                         |
|            김선재 보급관: 방탄이니까 안 뚫려! 도현아, 실탄 끼워!                 |
+-------------------------------------------------------------------------+
```

* **폰트**: 가독성 높은 한글 지원 고정폭(Monospace) 폰트 (`D2Coding` 또는 `JetBrains Mono` + `Noto Sans KR`) + 얇은 외곽선(`Outline Size 1`, 반투명 검정 배경 바 `Opacity 0.35`).
* **바인딩 위젯 이름**:
  * `Text_HeaderBar` (`UTextBlock`) — `URCamComponent::GetFormattedHUDString()` 자동 반영
  * `Image_RecDot` (`UImage`) — `0.8초` 간격 점멸 (`LIVE`: 적색, `LOCAL REC`: 황색)
  * `Text_Subtitle` (`UTextBlock`) — 하단 중앙 배치, 무전 대사는 `[지휘통제실 (무전)]` 접두사 자동 표시

---

## 4. 멀미 완화 접근성 옵션 (설정 메뉴 연동)
1. **바디캠 흔들림 강도**: `0% ~ 100%` (기본 `75%`) — 이동/호흡 카메라 롤·피치 배율
2. **어안 렌즈 왜곡**: `켜기 (기본 0.18)` / `약하게 (0.08)` / `끄기 (0.0)`
3. **고정 중앙 점(Center Dot)**: 기본 `끄기` (멀미 심한 유저용 미세 중앙 도트 옵션)
