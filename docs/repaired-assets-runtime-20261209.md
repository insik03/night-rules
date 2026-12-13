# 수정 에셋 런타임 반입 · 2026-12-09

실제 Windows 패키지에서 확인한 화면은 [검수 페이지](repaired-assets-runtime-20261209.html)에 있다.

- 원본 수정본: Art/GeneratedProps/repaired-20261209. 15종 / 21개 메시.
- Unreal: /Game/PrototypeAssets/RepairedAssets20261209.
- 런타임: NRRepairedAssets.cpp, NRRepairedAssetsData.inl. 기존 NRGame의 생성·개폐·Use 경로만 연결.
- 일반 게임 배치: 상자 2개(2·3층 창고), 대걸레·운반 상자(1층 창고), 외벽 실외기, 옥상 환기 캡, 외부 쓰레기봉투·재떨이. 7종 8인스턴스.
- 나머지 8종은 반입과 게임 검수까지 완료. 기존 배치 대안이나 주변 지형이 미정인 상태를 보존해 본 맵에 임의 배치하지 않았다.
- 8개 미정: 식기 건조대, 세제, 운동화, 계량기함, 물탱크, 이웃집, 옹벽, A04 건조대.
- 새 유료 생성/커밋/푸시 없음.

## 재현

1. Blender background로 tools/prepare_repaired_runtime.py 실행. 원본 .blend를 보존하며 부품별 FBX/텍스처/assemblies.json 생성.
2. python tools/generate_repaired_asset_data.py 로 cm 단위 C++ 명세 갱신.
3. UE Python으로 tools/import_repaired_assets_unreal.py 실행. 분리 피벗과 반입 치수 검사.
4. tools/build.ps1 -EngineRoot <UE_5.8> -Package.
5. tools/verify_repaired_runtime.ps1 -Mode tests 및 -Mode captures.

최신 실행파일: Builds/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe. 일반 플레이는 PlayDemo.cmd.
ReviewRepairedAssets.cmd는 계량기함 개방 검수 캡처를 실행하고 자동 종료한다. 첫 인수로 인덱스 0~14를 지정할 수 있다.
검수 모드의 바닥과 조명은 일반 게임에 생성하지 않는다.

## 검증 범위

- 상자 4개 덮개, 계량기함 문: 105도 개방/복원, 내부 조사선, 회전 후 표면 충돌, 플레이어 간섭 정지/재개.
- 2·3층 상자 회전 궤적과 주변 벽·가구 간섭, 창고 입구/접근 통로, 1~3층 추격 복도 캡슐 검사.
- 15종 실제 외곽 치수와 부품 개수/스케일, 기존 가구 및 건물 구조 회귀 검사.
- 추가 단서·아이템 보상 및 게임 전체 스토리 QA는 이 작업에 포함하지 않는다.

수치와 로그: Art/GeneratedProps/repaired-20261209/runtime/verification.json 및 해당 폴더의 실행 로그.
