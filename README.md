# CloudpilotEmu — Sony CLIÉ fork

Fork of [CloudpilotEmu](https://github.com/cloudpilot-emu/cloudpilot-emu), based on upstream **2.3.1**, that adds the
Sony CLIÉ PEG-TG50, PEG-NX70V and PEG-VZ90 (Palm OS 5). `master` contains all three and is what the browser version at
<https://muns5965.github.io/cloudpilot-emu/> is built from. No ROM is included in this repository.

[**Original CloudpilotEmu README**](doc/README-upstream.md) · [**Upstream repository**](https://github.com/cloudpilot-emu/cloudpilot-emu) · [**Web test runner**](tools/vz90-webtest/README.md)

[한국어](#cloudpilotemu--sony-clié-포크)

## Devices checked with 2.3.1 (2026-12-27)

Browser version, desktop Chromium driven by Playwright. **Basic apps**: Date Book, Address, To Do, Memo Pad opened, a
memo entered, still there after the session was saved and reopened. **2.3.0 session**: a session saved by the fork's
2.3.0 build opened after the update.

| Device | Boot and setup | Basic apps | 2.3.0 session |
| --- | --- | --- | --- |
| PEG-TG50 | **Works** | **Works** | **Works** |
| PEG-NX70V (adding its ROM also needs a TG50 ROM as boot ROM) | **Works** | **Works** | **Works** |
| PEG-VZ90 (Japanese ROM) | **Works** | **Works** ¹ | **Works** ¹ |
| PEG-NR70V (Palm OS 4, upstream device) | **Works** | **Works** | **Works** |

¹ Checked with a build of the same source made before the release (Emscripten 4.0.9), with the full round of
`tools/vz90-webtest/`; the published build was checked up to the end of the setup.

**Not implemented** on TG50, NX70V and VZ90: sound, Memory Stick.
**Untested** with 2.3.1: sound and Memory Stick on NR70V, speed and touch on a phone, the Android build, running the
Windows binaries.

## PEG-VZ90

> **Experimental.** The emulator takes the user's own original VZ90 ROM and rebuilds it at load time into an image for
> CloudpilotEmu's paravirtualized ("PV") machine, together with the independent DAL (device abstraction layer)
> [`pv-vz90-dal`](https://github.com/muns5965/pv-vz90-dal-public), which is built into the emulator.

### How it runs

- The original ROM (Palm OS 5.2.1, 320×480) is read, never changed, and rebuilt in memory into a PV image with the
  DAL bundle. The Sony hardware drivers in the ROM do not run; the DAL implements the Palm OS hardware interface on
  the PV machine.
- The DAL is built from the submodule `external/pv-vz90-dal` (pinned commit, GPL-3.0-or-later) by
  `tools/vz90-dal/gen.py`, which needs the Arm GNU toolchain (`arm-none-eabi-gcc`). After cloning run
  `git submodule update --init --recursive`. `VZ90_DAL=none` builds without the DAL (VZ90 ROMs then cannot be started
  without the development option below).
- Native: `cp-uarm <original VZ90 ROM>`. The DAL in use is printed with its build ID and SHA-256. A saved session
  (`save-session <file>`) is started with the session file alone; it holds the rebuilt image with its DAL, and a
  message says whether that DAL is the built-in one.
- Browser (included in the [published version](https://muns5965.github.io/cloudpilot-emu/)): **Sessions → +**, choose the
  ROM. The DAL is a separate file of the build, downloaded only when a VZ90 ROM is rebuilt and checked against the
  SHA-256 recorded at build time; a short message shows its build ID and hash. The downloaded copy is kept, so later
  VZ90 ROMs can also be added offline. Restoring a session needs no download: the session holds its DAL, and a short
  note appears if that is not the built-in one (compared with the DAL description that is part of the build).
- Development option: `--vz90-dal <bundle>` (native) or the page parameter `?vz90dal=select` (browser, then
  **Select DAL bundle**) uses another DAL bundle. A bundle given this way that cannot be used stops the start; there
  is no fallback to the built-in DAL.
- Two PV additions are enabled only for VZ90 images: a 4 KB Sony shared page at `0x3F843000` and 4 KB of RAM at
  physical address 0. Sessions saved before the address-0 RAM existed are restored by the current build; a session
  saved by the current build is not accepted by older builds.

### Status (2026-11-02)

Status: **works (where)** = implemented and tested in the environment named; **untested**; **not implemented** / known
limit.

| Item | Status | Notes |
| --- | --- | --- |
| Supported ROM images | **Works**: original Japanese ROM (`fullrom.jpJP`, MD5 `c034b590bd59547664fff254bc995840`) and the RomFlash.VZ English "mini" ROM (`fullrom.mini.enUS`, MD5 `c8ddf3aff8aba8da030af1a22c69a713`) | Other images are refused, including the RomFlash.VZ English "full" ROM (`fullrom.full.enUS`, MD5 `e148cc70a3e7c14c072aecb092766d3f`; below) |
| Boot, Welcome setup, Launcher | **Works** (native, browser) | |
| Preferences, launcher apps, Calculator, hard buttons | **Works** (browser test runner) | |
| CLIE Organizer: address book (add, edit, delete), ToDo, Memo Pad (text) | **Works** (browser test runner) | Text entry with the on-screen kana keyboard |
| Session save and restore | **Works** (native, browser) | Including sessions from builds before the address-0 RAM |
| Stability | **Works**: one-hour browser run (launcher apps opened and closed, 26 loops) | Nothing longer tested |
| English "mini" ROM: launcher apps, Calculator, hard buttons, Address (add, edit, delete), To Do, Memo Pad, Date Book, session save and restore | **Works** (browser test runner, profile `en-mini`); one-hour run (24 loops) | Text entry with the on-screen QWERTY keyboard. NetFront is left out (see below) |
| Sound | **Not implemented** | No audio output on PV |
| Memory Stick, CF, NAND slots | **Not implemented** | Slot drivers are not loaded on PV, so 辞書 (dictionary) refuses to start |
| Serial ports | **Not implemented** | CFUtility refuses to start (Serial Manager features not registered) |
| CLIE Organizer 手書きメモ (handwritten memo) | **Known defect** | Creating a new memo ends in a fatal error. The app clears each new record with a length read from the record's own uninitialised first word; same code in the Japanese and English ROMs; why a real device is not affected is not established |
| CLIE Organizer To Do: item checked while it is being edited, then the list scrolled | **Known defect** (Japanese and English "full" ROMs) | Can end in a memory error ("MemoryMgr.c, Line:3654", "Free handle"); not every time (Japanese ROM 1 of 5 runs, English "full" ROM 3 of 9). The To Do app passes a NULL field to the field functions, which then keep the app's text handle in a field-like structure near address 0; the app frees that handle and the next call uses it again. Same code in both ROMs. Whether the original hardware behaves the same is not established |
| English "full" ROM | **Not supported** | Checked less than the supported images, and the To Do memory error above was observed there first and more often |
| NetFront (English "mini" ROM) | **Known limit** | Stays on a black screen and does not return with the Home button in the tested environment |
| Power key | **Known limit** | A 68k fault, then the DAL stops |
| Landscape | **Known limit** | One intermittent fatal error in 19 runs, cause not found |

TG50 and NX70V: browser boot to the Setup screen was compared before and after the VZ90 changes, with no difference
other than animation frame and clock.

### Tests

`tools/vz90-webtest/` drives the browser build with Playwright (setup, rounds of steps T0–T9 with golden images,
soak). The ROM is given on the command line (a DAL bundle only to test another DAL); `--profile en-mini` at setup selects
the steps for the English "mini" ROM. Diagnostic builds (`-DUARM_DIAG`) print `[diag]` lines; regular
builds compile none of it.

## Notes

- ROM files and session files are never committed or published; the DAL is only built from its source.
- `master` contains the TG50, NX70V and VZ90 work. The feature branches
  ([`sony-tg50`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-tg50),
  [`sony-nx70v`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-nx70v),
  [`sony-vz90`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-vz90)) keep their own READMEs and do not
  contain 2.3.1 yet.

---

# CloudpilotEmu — Sony CLIÉ 포크

[CloudpilotEmu](https://github.com/cloudpilot-emu/cloudpilot-emu) 원본 **2.3.1**을 바탕으로 Sony CLIÉ PEG-TG50, PEG-NX70V,
PEG-VZ90(Palm OS 5)을 추가한 포크입니다. `master`에 세 기종이 모두 들어 있으며, 웹 버전
<https://muns5965.github.io/cloudpilot-emu/>도 `master`에서 빌드합니다. 이 저장소에 ROM은 들어 있지 않습니다.

## 2.3.1에서 확인한 기종 (2026-12-27)

웹 버전을 PC용 Chromium에서 Playwright로 시험했습니다. **기본 앱**: 일정·주소록·할 일·메모를 열고, 입력한 메모가 세션을
저장했다가 다시 연 뒤에도 남아 있는지 확인. **2.3.0 세션**: 이 포크의 2.3.0 빌드에서 저장한 세션을 업데이트 후 열기.

| 기종 | 부팅·초기 설정 | 기본 앱 | 2.3.0 세션 |
| --- | --- | --- | --- |
| PEG-TG50 | **동작** | **동작** | **동작** |
| PEG-NX70V (ROM을 추가할 때 부트 ROM으로 TG50 ROM도 필요) | **동작** | **동작** | **동작** |
| PEG-VZ90 (일본어 ROM) | **동작** | **동작** ¹ | **동작** ¹ |
| PEG-NR70V (Palm OS 4, 원본 지원 기종) | **동작** | **동작** | **동작** |

¹ 배포 전에 같은 소스로 만든 빌드(Emscripten 4.0.9)에서 `tools/vz90-webtest/` 전체 1회로 확인했습니다. 배포된 빌드에서는
초기 설정까지 확인했습니다.

TG50·NX70V·VZ90에서 **미구현**: 소리, Memory Stick.
2.3.1에서 **미검증**: NR70V의 소리와 Memory Stick, 휴대폰에서의 속도와 터치, Android 빌드, Windows 실행 파일의 동작.

## PEG-VZ90 (한국어)

> **실험용입니다.** 에뮬레이터는 사용자가 가진 원본 VZ90 ROM을 읽어, 에뮬레이터에 내장된 독립 DAL(장치 추상화 계층)
> [`pv-vz90-dal`](https://github.com/muns5965/pv-vz90-dal-public)과 함께 CloudpilotEmu의 PV(paravirtualized) 머신용
> 이미지로 실행 시점에 다시 구성합니다.

### 실행 방식

- 원본 ROM(Palm OS 5.2.1, 320×480)은 읽기만 하고, 메모리 안에서 DAL 번들과 함께 PV 이미지로 다시 구성합니다. ROM의
  Sony 하드웨어 드라이버는 실행되지 않고, DAL이 PV 머신에서 Palm OS 하드웨어 인터페이스를 구현합니다.
- DAL은 서브모듈 `external/pv-vz90-dal`(고정 커밋, GPL-3.0-or-later)에서 `tools/vz90-dal/gen.py`가 빌드하며, Arm
  GNU 툴체인(`arm-none-eabi-gcc`)이 필요합니다. 내려받은 뒤 `git submodule update --init --recursive`를 실행합니다.
  `VZ90_DAL=none`이면 DAL 없이 빌드합니다(이 경우 아래 개발용 옵션 없이는 VZ90 ROM을 시작할 수 없음).
- 네이티브: `cp-uarm <원본 VZ90 ROM>`. 사용한 DAL의 빌드 ID와 SHA-256을 출력합니다. 저장한 세션(`save-session
  <파일>`)은 세션 파일만으로 시작하며, 세션에는 다시 구성한 이미지와 그 DAL이 들어 있고 그 DAL이 내장 DAL과 같은지
  알려 줍니다.
- 브라우저([배포된 웹 버전](https://muns5965.github.io/cloudpilot-emu/)에 포함): **Sessions → +** 에서 ROM을 고릅니다. DAL은
  빌드에 포함된 별도 파일로, VZ90 ROM을 다시 구성할 때만 내려받아 빌드 때 기록한 SHA-256과 맞는지 확인하고 빌드 ID와
  해시를 짧게 표시합니다. 내려받은 사본을 보관하므로 이후에는 오프라인에서도 VZ90 ROM을 추가할 수 있습니다. 세션
  복원에는 내려받기가 필요 없으며(세션에 DAL이 들어 있음), 그 DAL이 내장 DAL과 다르면 짧게 알려 줍니다(빌드에 포함된
  DAL 설명과 비교).
- 개발용 옵션: `--vz90-dal <번들>`(네이티브) 또는 페이지 매개변수 `?vz90dal=select`(브라우저, **Select DAL bundle**)로
  다른 DAL 번들을 씁니다. 이렇게 지정한 번들을 쓸 수 없으면 시작을 중단하며, 내장 DAL로 대체하지 않습니다.
- VZ90 이미지에서만 켜지는 PV 추가 사항: `0x3F843000`의 4 KB Sony 공유 페이지, 물리 주소 0의 4 KB RAM. 주소 0 RAM이
  생기기 전에 저장한 세션은 현재 빌드에서 복원되며, 현재 빌드가 저장한 세션은 이전 빌드가 받아들이지 않습니다.

### 현황 (2026-11-02)

상태 표기: **동작(환경)** = 구현하고 적힌 환경에서 시험함 · **미검증** · **미구현**·알려진 제약.

| 항목 | 상태 | 비고 |
| --- | --- | --- |
| 지원 ROM 이미지 | **동작**: 일본어 순정 ROM(`fullrom.jpJP`, MD5 `c034b590bd59547664fff254bc995840`)과 RomFlash.VZ 영문 "mini" ROM(`fullrom.mini.enUS`, MD5 `c8ddf3aff8aba8da030af1a22c69a713`) | 영문 "full" ROM(`fullrom.full.enUS`, MD5 `e148cc70a3e7c14c072aecb092766d3f`, 아래)을 포함해 그 밖의 이미지는 거부 |
| 부팅, 초기 설정(Welcome), 런처 | **동작**(네이티브, 브라우저) | |
| 환경설정, 런처 앱, 계산기, 하드 버튼 | **동작**(브라우저 시험 도구) | |
| CLIE Organizer: 주소록(추가·수정·삭제), ToDo, 메모장(텍스트) | **동작**(브라우저 시험 도구) | 화면 가나 키보드로 입력 |
| 세션 저장·복원 | **동작**(네이티브, 브라우저) | 주소 0 RAM 이전 빌드의 세션 포함 |
| 안정성 | **동작**: 브라우저 1시간 실행(런처 앱 열고 닫기 26회) | 더 긴 시험은 하지 않음 |
| 영문 "mini" ROM: 런처 앱, 계산기, 하드 버튼, 주소록(추가·수정·삭제), To Do, Memo Pad, Date Book, 세션 저장·복원 | **동작**(브라우저 시험 도구, 프로필 `en-mini`), 1시간 실행(24회) | 화면 QWERTY 키보드로 입력. NetFront는 시험에서 제외(아래 참고) |
| 소리 | **미구현** | PV에 오디오 출력 없음 |
| Memory Stick·CF·NAND 슬롯 | **미구현** | PV에서 슬롯 드라이버를 올리지 않아 辞書(사전)가 실행을 거부 |
| 시리얼 포트 | **미구현** | CFUtility가 실행을 거부(Serial Manager 기능 미등록) |
| CLIE Organizer 手書きメモ(손글씨 메모) | **알려진 결함** | 새 메모를 만들면 치명적 오류. 앱이 새 레코드를 그 레코드의 초기화되지 않은 첫 워드를 길이로 삼아 지움. 일본어·영어 ROM 모두 같은 코드. 실기에서 문제가 없는 이유는 밝히지 못함 |
| CLIE Organizer To Do: 항목 편집 중 완료 체크 후 목록 스크롤 | **알려진 결함**(일본어·영문 "full" ROM) | 메모리 오류("MemoryMgr.c, Line:3654", "Free handle")가 날 수 있음. 매번 나지는 않음(일본어 ROM 5회 중 1회, 영문 "full" ROM 9회 중 3회). To Do 앱이 NULL 필드를 필드 함수에 넘기면 앱의 텍스트 핸들이 주소 0 부근의 필드 모양 구조에 남고, 앱이 그 핸들을 해제한 뒤 다음 호출이 그것을 다시 사용함. 두 ROM이 같은 코드. 실기에서도 같은지는 확인하지 못함 |
| 영문 "full" ROM | **미지원** | 지원 이미지보다 검증 범위가 좁고, 위 To Do 메모리 오류가 이 ROM에서 먼저, 더 자주 관찰됨 |
| NetFront(영문 "mini" ROM) | **알려진 제약** | 시험 환경에서 검은 화면에 머물고 홈 버튼으로 돌아오지 않음 |
| 전원 키 | **알려진 제약** | 68k 오류 후 DAL이 멈춤 |
| 가로 화면 | **알려진 제약** | 19회 중 1회 간헐적 치명적 오류, 원인 미확인 |

TG50·NX70V: VZ90 변경 전후로 브라우저에서 Setup 화면까지의 부팅을 비교했고, 애니메이션 프레임과 시계 외 차이는 없었습니다.

### 시험

`tools/vz90-webtest/`가 Playwright로 브라우저 빌드를 조작합니다(setup, 기준 이미지가 있는 T0–T9 반복, soak). ROM은
명령줄로 넘깁니다(DAL 번들은 다른 DAL을 시험할 때만). setup에서 `--profile en-mini`를 주면 영문 "mini" ROM용 단계로
시험합니다. 진단 빌드(`-DUARM_DIAG`)는 `[diag]` 줄을 출력하고, 일반 빌드에는 포함되지 않습니다.

## 참고

- ROM 파일과 세션 파일은 커밋·공개하지 않으며, DAL은 소스에서 빌드만 합니다.
- TG50·NX70V·VZ90 작업은 모두 `master`에 들어 있습니다. 기능 브랜치
  ([`sony-tg50`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-tg50),
  [`sony-nx70v`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-nx70v),
  [`sony-vz90`](https://github.com/muns5965/cloudpilot-emu/tree/feature/sony-vz90))는 README를 따로 두며, 2.3.1은 아직
  들어 있지 않습니다.
