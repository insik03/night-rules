# 바닥 재질 런타임 적용 · 2026-12-09

기준: floor-material-review-v3의 시안. 시안 이미지를 텍스처로 투영한 것이 아니라 기존 CC0 나뭇결과 월드 좌표 기반 재질로 구현했다.
기존 시안 JSON의 concept_only_not_applied는 시안 제작 당시의 상태이며 현재 적용 상태는 이 폴더 verification.json과 게임 캡처를 따른다.

- 도구: tools/import_floor_finishes.py, tools/verify_floor_finishes.ps1.
- 런타임: NRArchitecture.cpp의 MainFloor 판별. 1·2층 Aged, 3층 Clean, 각 층 메인/동쪽 끝 슬래브.
- UE 재질: /Game/PrototypeAssets/FloorFinishes/M_NR_PVC_Aged_20261209, M_NR_PVC_Clean_20261209.
- 기존 Poly Haven oak_veneer_01_diff_1k 재사용. CC0 근거: Art/ThirdParty/PolyHaven/manifest.json.
- 새 AI 이미지·3D 생성이나 크레딧 지출 없음. 새 PNG 캡처는 실제 Windows 게임 출력.
- 현재 스크립트는 이미 반입된 재질을 보존한다. 향후 재질 수정은 새 버전명으로 작성해 기존 그래프를 파괴하지 않는다.
- 바닥 형상/문/충돌 및 조명 설정은 변경하지 않았다.

재현: Unreal Python으로 importer 실행 → Windows 패키징 → tools/verify_floor_finishes.ps1 -Test → tools/verify_floor_finishes.ps1.
