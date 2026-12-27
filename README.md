<p align="center">
  <img src="Assets/UI/T_74Div_Insignia.png" alt="제74보병사단 정식 부대 마크" width="140" />
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="Assets/UI/T_74Div_Insignia_Subdued.png" alt="제74보병사단 야전 위장 부대 마크" width="140" />
</p>

# KR-Cam — 제74보병사단: 피의 평화 (가제)

대한민국 육군 가상 향토사단 **제74보병사단 직할 기동대대 1중대 1소대**를 배경으로 한 한국형 극사실주의 바디캠(Bodycam) 싱글 플레이 택티컬 FPS 프로젝트입니다.

## 프로젝트 개요
- **엔진**: Unreal Engine 5.4+ (Lumen / Nanite / Enhanced Input / MetaSounds)
- **장르**: 1인칭 바디캠 택티컬 FPS (싱글 플레이)
- **개발 규모**: 1인 인디 개발 (+ AI 보이스·에셋 파이프라인)
- **1차 마일스톤**: **Chapter 1 [01:30] 〈오인 신고〉** Vertical Slice (약 8~12분 데모)
- **최종 목표**: 새벽 `01:30 ~ 04:30` 실시간 흐름 기반 5개 챕터 (총 3~4시간)

## 저장소 구조
```text
KR-Cam/
├── KRCam.uproject                    # UE5.4 프로젝트 파일 (EnhancedInput, Metasound 활성화)
├── Config/
│   ├── DefaultEngine.ini             # Lumen, Virtual Shadow Maps, TSR, DX12 SM6 설정
│   └── DefaultGame.ini               # 프로젝트 메타데이터
├── Assets/UI/
│   ├── T_74Div_Insignia.png          # 제74보병사단 정식 컬러 부대 마크 (1024px RGBA)
│   └── T_74Div_Insignia_Subdued.png  # 전투복 벨크로용 야전 위장 마크 (1024px RGBA)
├── prototype/
│   └── index.html                    # 브라우저에서 바로 실행 가능한 Ch.1 WebGL 바디캠 프로토타입
├── docs/
│   ├── PLAN.md              # 12주 Ch.1 Vertical Slice 및 5챕터 확장 로드맵
│   ├── GDD_74DIV.md         # 세계관, 등장인물, 호칭 규칙, 5챕터 시나리오 & Ch.1 대본
│   ├── ASSET_CHECKLIST.md   # Fab 템플릿, 무기, SFX, AI 파이프라인 체크리스트
│   ├── RCAM_VISUAL_SPEC.md  # M_PP_RCam 포스트 프로세스, UMG HUD, 멀미 완화 규격
│   └── CH1_LEVEL_DESIGN.md  # Ch.1 해안 방파제·어촌 창고 평면도 및 시퀀스 트리거 가이드
├── Data/
│   └── DT_Dialogue_Ch1.csv  # Ch.1 Scene 1~3 대본 (UE5 DataTable 임포트용)
├── Source/
│   ├── KRCam.Target.cs      # UE5 Game 빌드 타겟
│   ├── KRCamEditor.Target.cs# UE5 Editor 빌드 타겟
│   └── KRCam/               # UE5 C++ 코어 모듈
│       ├── KRCam.Build.cs   # 모듈 의존성 (UMG, AIModule, EnhancedInput 등)
│       ├── KRCam.h / .cpp   # 모듈 진입점 및 LogKRCam 카테고리
│       ├── RCam/            # R-CAM 헬멧캠 상태 머신·배터리·HUD 데이터
│       ├── UI/              # WBP_RCamHUD용 UMG 위젯 C++ 베이스
│       ├── Vehicle/         # 현마(K151) Spline 주행·방탄유리 균열 데칼 액터
│       ├── Dialogue/        # 대사·무전 DataTable 구조체 및 자동 체이닝 WorldSubsystem
│       ├── Chapters/        # Ch.1 Scene 1~3 진행 오케스트레이터(ACh1SequenceDirector)
│       └── Team/            # 진영(Faction) 및 Ch.4 삼파전 대비 Team ID 정의
├── .gitignore               # UE5 전용 무시 규칙
└── .gitattributes           # UE5 바이너리 에셋 Git LFS 규칙
```

## 시작하기 (로컬 PC / UE5)
1. Git LFS를 설치한 뒤 저장소를 클론합니다.
   ```bash
   git lfs install
   git clone https://github.com/Miti89/KR-Cam.git
   ```
2. `KRCam.uproject`를 우클릭해 **Generate Visual Studio project files**를 실행한 뒤, 더블 클릭하여 Unreal Engine 5.4+ 에디터에서 엽니다 (빌드 팝업 시 **Yes** 선택).
3. 상세 개발 순서와 마일스톤은 [`docs/PLAN.md`](docs/PLAN.md)를 참고하세요.
