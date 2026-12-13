# UV 손바닥 및 핵심 연출 검증 — 2026-11-17

## 반영 사항
- NRInvestigation.cpp: 202호 벽의 세 줄 표식을 기존 T_ClueHandprint 손바닥으로 교체. 표시 면 65×24cm → 26×34cm. 위치와 방향은 유지.
- 금속 조각은 11×2.5cm 유지. 손바닥 일부만 UVScale=(0.42,0.07), UVOffset=(0.28,0.67)로 보여 전체 손을 납작하게 늘리지 않음.
- 신규 M_UVHandResidue_v2: 기존 손바닥 텍스처 알파를 사용하는 masked/unlit 재질. tools/import_uv_hand_material.py로 생성.
- 일반광, 소등, UV 잔량 0, 벽에 가린 경우 비노출. 조준·거리 조건을 만족하고 UV가 켜졌을 때만 표시.
- day1.json/voices.json: 세 줄을 해설하던 오래된 기록 문구를 조사 위치 기록으로 변경. 신규 더빙 없음.
- NRScore.cpp: 기존 기어다니기 연출 유지. 깜빡임 조명은 원래 강도의 55%/0%에서 100%/12%로 조정해 자세가 보이도록 개선. 같은 밤 반복·사라짐 조건 유지.
- NRGame.cpp/NRScore.cpp: UV 비교 및 crawl preview 촬영용 입력 고정·종료 시점 조정. 일반 플레이 전용 분기는 변경하지 않음.

## 실제 검증
- Editor 빌드, 재질 저장, Windows 패키징 성공.
- 패키지 NRInvestigationTest 24개, NRScoreTest 26개 PASS, failures=0.
- 동일 위치 일반광/UV/소등/잔량 0/재충전 영상 및 로그 확인.
- 기존 기어다니기 애니메이션의 등장·이동·사라짐 촬영 확인. 신규 3D 생성 없음.
- 전체 게임/모든 엔딩 QA 완료를 의미하지 않음.

## 영상 출처와 편집
- 30초, 1920×1080, 30fps.
- 전화·수칙·문 앞 대화: 사용자가 제공한 20261116-1558-39.3446731.mp4.
- UV·기어다니기·추격: 이번 수정 Windows 패키지에서 새로 촬영.
- 기어다니기는 관찰을 돕기 위해 일부 확대. 프로젝트 효과음과 원본 대화 음성을 편집본에 믹싱. 게임 사운드 자체를 새로 적용한 것은 아님.
- 추격 뒤 처형 장면 전에 종료. PPT 파일은 이번 작업에서 수정하지 않음.
- Git 커밋/푸시 없음.

## 실행 파일
Builds/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe

## 결과물
C:/Users/dbdls/Downloads/야간수칙_UV손바닥_핵심연출_20261117

검증 로그/원본 캡처:
C:/Users/dbdls/.codex/visualizations/2026/09/10/01a08d97-b5aa-7ae2-958d-414040f9355c/uv-hand-crawl-20261117
