# Chapter 1 [01:30] 〈오인 신고〉 — 레벨 디자인 & 시퀀스 연출 가이드

> **목표 플레이 타임**: 약 8~12분 (Vertical Slice 데모)  
> **주요 공간**: 어두운 해안 진입로 → 어촌 방파제 자갈밭 → 노후 슬레이트 어촌 창고  
> **날씨 / 라이팅**: 새벽 01:32, 가랑비 + 해무(Exponential Height Fog), 절반이 꺼진 주황색 나트륨 가로등, 현마 헤드라이트, 전술 라이트

---

## 1. 2D 평면도 (Floor Plan — Top-Down)

```text
                        [ 북쪽: 어두운 동해 / 해안 방파제 ]
 ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~
 [ 테트라포드 ]  [ 방파제 콘크리트 옹벽 ]  [ 꺼진 가로등 #3 ]
 -----------------------------------------------------------------------
                                                       +---------------+
                                                       |               |
  (고장난 가로등 #1)         [ 어구 상자 / 그물 ]       |  어촌 창고     |
       |                                               |  (암살조 2인   |
  =====+================== [ 자갈밭 / 물웅덩이 ] ======|   소음기 매복) |
  해안 진입로 (Spline_In)          (H) 구형 방탄헬멧    |  [철제 문]    |
       ^                      [현마 정차 지점]         |               |
       |                           [K151]              +---------------+
  (후진 이탈 Spline_Out)      <- 뒷바퀴 엄폐 구간 ->     (측면 녹슨 창문)
  [ 켜진 주황 가로등 #2 ]
```

* **`(H)` 웅덩이 포인트**: 창고 정문 전방 약 7m. 구형 한국군 방탄헬멧과 빗물에 번진 핏자국이 현마 헤드라이트 끝자락에 걸치도록 배치.
* **엄폐 동선**: 곽 소위 피격 직후 김선재(플레이어)와 이도현 병장은 **현마(K151) 우측 후륜·방탄 차체 뒤**로 기어가 엄폐.
* **적 매복 위치**: 어촌 창고 내부 어둠 속(문 틈새 1명 + 측면 뚫린 창문 1명) → 총구 화염이 거의 없는 소음기 사격으로 공포감 극대화.

---

## 2. Scene 1 ~ 3 타임라인 & C++ / Sequencer 연동표

```mermaid
sequenceDiagram
    participant Dir as ACh1SequenceDirector
    participant Veh as AK151Vehicle (현마)
    participant Dlg as UDialogueRadioSubsystem
    participant RCam as URCamComponent

    Note over Dir,RCam: Scene 1: 현마 출동 (01:32:14)
    Dir->>RCam: InitializeChapterClock(1, 32, 14, 98.0)
    Dir->>Veh: StartDriveAlongSpline(ApproachSpline, 750, false)
    Dir->>Dlg: PlayDialogueSequence("Ch1_S1_01")
    Veh-->>Dir: OnRouteCompleted(false) [창고 앞 정차]

    Note over Dir,RCam: Scene 2: 창고 앞 수색 & 곽 소위 전사
    Dir->>Dlg: PlayDialogueSequence("Ch1_S2_01")
    Note right of Dir: 곽 소위 Sequencer 접근 + 전술 라이트 점등
    Dlg-->>Dir: OnDialogueSequenceCompleted("Ch1_S2_04")
    Note right of Dir: 소음기 2발 피격 -> 곽 소위 쓰러짐 + 방탄유리 균열

    Note over Dir,RCam: Scene 3: 엄폐·실탄 장전·후진 이탈
    Dir->>Veh: ApplyWindshieldBulletImpact() x2
    Dir->>Dlg: PlayDialogueSequence("Ch1_S3_01")
    Note right of Dir: 플레이어 실탄 탄창 결합 + 현마 탑승 인터랙션
    Dir->>Veh: StartDriveAlongSpline(EscapeSpline, 1100, true)
    Veh-->>Dir: OnRouteCompleted(true) [Ch.1 클리어 / 구도심 대기 무전]
```

| 구간 | 트리거 조건 | 실행 동작 (`ACh1SequenceDirector`) | 연출 체크포인트 |
| :--- | :--- | :--- | :--- |
| **Scene 1 시작** | 레벨 `BeginPlay` | `BeginScene1_Approach()` 호출 | 와이퍼 리듬 + 빗소리 + 현마 내부 어두운 계기판 빛만 노출 |
| **Scene 1 → 2** | `AK151Vehicle::OnRouteCompleted` | 차량 정차 → 하차 허용 → 웅덩이 트리거 볼륨 활성화 | 헤드라이트가 창고 녹슨 철문과 웅덩이 헬멧을 비춤 |
| **Scene 2 돌입** | 플레이어가 웅덩이 4m 이내 접근 | `BeginScene2_WarehouseInspection()` 호출 (`Ch1_S2_01` ~ `04`) | 곽 소위가 FM대로 2걸음 더 앞으로 걸어가 손전등 조사 |
| **매복 피격** | `Ch1_S2_04`("거기 정면에 서 있지 말고—") 종료 즉시 | `TriggerScene3_Ambush()` 실행 | 소음기 총성 2발 → 곽 소위 무음 쓰러짐 → 현마 방탄유리 거미줄 균열 데칼 2개 스폰 |
| **실탄 장전 & 교전** | `Ch1_S3_02`("도현아, 실탄 끼워!") 재생 | 플레이어 무기 실탄 장전 활성화 + 암살조 제압 사격 시작 | 적을 완전히 섬멸하는 것이 아니라 **생존 후 차량 탑승**이 목표 |
| **후진 이탈** | `Ch1_S3_06`("타! 빨리 차 타!!") 이후 플레이어 현마 탑승 | `TriggerReverseEscape()` 호출 (`bInReverse = true`) | 방탄문 닫힘 → 자갈밭 타이어 스핀음 → 거미줄 유리를 통해 멀어지는 창고와 쓰러진 곽 소위 |

---

## 3. UE5 그레이박스(Blockout) 제작 수치 기준
* **현마(K151) 크기 기준**: 길이 `4.9m`, 폭 `2.2m`, 높이 `2.0m` (차체 하부·뒷바퀴 엄폐 시 앉은 자세 `Crouch` 눈높이 `1.05m`로 완벽 차폐).
* **어촌 창고 크기**: `14m × 8m × 4.5m` (입구 폭 `2.4m`, 녹슨 미닫이 철문이 `0.8m`가량 반쯤 열려 있음).
* **해안 진입로 길이**: 약 `180m` (시속 `25~30km/h` 기준 `Ch1_S1_01`~`09` 대사 약 40초와 정확히 맞물리는 길이).
