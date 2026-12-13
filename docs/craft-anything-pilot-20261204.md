# Craft Anything 시험 적용 — 2026-12-04

## 설치와 연결
- 공식 Windows x64 portable v0.6.1 설치. 배포 SHA256SUMS와 압축 파일 SHA256 일치.
- SHA256: `bd370fbaa2b44dbc13581db5ffd2bf66924ed40e433c7902212aa17ca781de54`
- Codex MCP 등록 완료. 기존 config.toml은 도구가 백업했다. 새 도구 목록을 읽으려면 Codex 재시작이 필요하다.
- doctor: healthy=true, Codex registration=ok, MCP 자체 검사=ok(30 tools).
- 별도 AI backend는 등록하지 않았다. 현재 Codex가 CLI 도구를 사용해 근거를 읽고 기록하는 방식이다. 재귀적으로 다른 AI에 전체 게임 재작성을 맡기지 않았다.

## 첫 대상: CCTV
Craft Anything의 core-text-read로 NRCCTV.cpp, NRGame.h, 실제 검사 로그를 읽어 근거로 저장했다. core-finding-record와 report로 보고서를 만들었다. 다른 게임의 코드나 에셋은 사용하지 않았다.

| 모니터 | 카메라 | 전환 범위 |
|---|---|---|
| 1 | CAM 01 | 관리실 고정 |
| 2 | CAM 02 / 03 | 1층 복도 / 주방 |
| 3 | CAM 04 / 05 | 2층 복도 / 주방 |
| 4 | CAM 06 / 07 | 3층 복도 / 주방 |
| 5 | CAM 08 | 옥상계단 고정 |

이 분리는 현재 소스에 이미 구현돼 있다. 게임 기능을 새로 고쳤다는 의미가 아니다.

## 실행 확인
- 기존 Windows 패키지(파일 수정일 2026-11-17)를 `-NRCCTVStackTest`로 실행.
- 프로세스 exit=0, PASS 로그 131개, `NR_CCTV_STACK_COMPLETE failures=0`.
- 모니터별 채널 범위, 화면 전환, 재생/실시간 복원, 모니터 받침, 상층 계단 이동에 대한 기존 자동 검사다.
- 엔진 재빌드, Mac 실행, 공포감/전체 스토리 QA는 이번에 하지 않았다. 현재 소스와 패키지의 전체 동일성을 증명하는 검사가 아니다.
- 결과: `docs/craft-cctv-report-20261204.md`, `docs/evidence/cctv-stack-20261204.log`.

## 프로젝트에서 사용할 범위
1. 화면·소스·로그의 근거 수집과 수정 전후 기록.
2. 기존 도면과 런타임이 다르면 차이를 보고. 승인 없이 공간을 재설계하지 않음.
3. cm 치수, 문·서랍 분리, UV에서만 보이는 손자국 등 AGENTS.md의 작업 기준 유지.
4. 에셋 생성은 이미지 검토 후 Tripo Studio 우선. 현재 이미지 검토판에서는 3D 주문 0건, 크레딧 0 사용.

## 원본
- https://github.com/storytold/craft-anything
- https://github.com/storytold/craft-anything/releases/tag/v0.6.1
- 초기 알파 도구이며 자체 검사 성공이 모든 Unreal 작업 지원을 뜻하지 않는다.
