# Investigation report

_No brief was recorded for this investigation._

## What we looked at

- NRCCTV.cpp (text)
- NRGame.h (text)
- cctv-stack-20261204.log (text)

## What we found

### 소스에서 5개 모니터를 관리실, 1층, 2층, 3층, 옥상계단으로 고정 매핑하며 중간 3개만 해당 층 복도/주방 두 채널을 전환한다.

- **Confidence:** Worked it out (derived)
- **Evidence:**
  - `ev_699113e72d64a097657080618d6081e073152dfff0828db47b175dc52e0a25c2` — NRCCTV.cpp: lines 1–140 of 224 (UTF-8). (path=C:/Users/dbdls/Projects/night-rules/NightRulesPrototype/Source/NightRulesPrototype/NRCCTV.cpp)
  - `ev_37697282dc7a20402fc66b7f50276b2b581d95cddb3cb5538cf5ff67f45733f8` — NRGame.h: lines 161–172 of 367 (UTF-8). (path=C:/Users/dbdls/Projects/night-rules/NightRulesPrototype/Source/NightRulesPrototype/NRGame.h)

### 기존 Windows 패키지의 NRCCTVStackTest 로그에서 PASS 131개와 COMPLETE failures=0을 확인했다. 이번에는 엔진 재빌드 또는 Mac 실행을 하지 않았다.

- **Confidence:** Seen it (observed)
- **Evidence:**
  - `ev_d0f916e4b6b76c090cc076c9b20f636a91bce391f835f253bf20ea71bca6cf35` — cctv-stack-20261204.log: lines 1071–1519 of 1519 (UTF-8). (path=C:/Users/dbdls/.codex/visualizations/2026/09/10/01a08d97-b5aa-7ae2-958d-414040f9355c/cctv-stack-20261204.log)

## Open questions

_None outstanding._

## How this was done

- **Mode:** Deep (the original's code and files could be read)
- **Engines:** builtin
- **Limitations:**
  - The file is read as text as it is stored: nothing is run, rendered or formatted, and text a program builds or downloads while it runs isn't here.

