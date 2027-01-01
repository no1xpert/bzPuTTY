# PuTTY 0.85 patch guide / PuTTY 패치 가이드

한국어 먼저, English below.

## 한국어

bzPuTTY는 PuTTY 창을 탭 안에 임베드해야 해서, 공식 `putty-0.85` 소스에 작은 패치를 적용한 `putty`가 필요합니다. 패치는 `patches/putty-0.85-bzputty.patch` 하나뿐이고, 표준 `patch` 명령으로 적용합니다.

### 무엇이 바뀌나
| 파일 | 변경 |
|---|---|
| `unix/bzputty_plug.h` | 추가: 임베드/제목 동기화/오류 보고 도우미 |
| `unix/main-gtk-application.c`, `unix/main-gtk-simple.c` | 수정: 창 생성 시 탭에 임베드(`PUTTY_PLUG_XID`) |
| `unix/window.c` | 수정: 제목 동기화(`PUTTY_EMIT_TITLE`), 연결 오류 팝업 억제(`PUTTY_NO_FATAL_POPUP`) |

이 환경변수들이 없으면 패치된 `putty`도 원본과 똑같이 동작합니다. bzPuTTY 밖에서 직접 실행하면 평소처럼 독립 창으로 뜨고 오류 팝업도 그대로 나옵니다.

### 1. 준비
빌드 도구와 GTK3 개발 헤더가 필요합니다.
```bash
# Debian / Ubuntu / Linux Mint
sudo apt install build-essential cmake pkg-config perl patch libgtk-3-dev

# Fedora
sudo dnf install gcc make cmake pkgconf perl patch gtk3-devel
```

### 2. PuTTY 0.85 소스 받기
PuTTY 공식 배포 페이지에서 `putty-0.85.tar.gz`를 받습니다(버전이 다르면 패치가 맞지 않을 수 있습니다). 공식 페이지의 서명이나 체크섬으로 받은 파일을 확인하시기를 권합니다.
```bash
tar -xzf putty-0.85.tar.gz
cd putty-0.85
```

### 3. 패치 적용
먼저 시험 실행(`--dry-run`)으로 문제가 없는지 보고, 이상이 없으면 적용합니다.
```bash
patch --dry-run -p1 < /경로/bzPuTTY/patches/putty-0.85-bzputty.patch
patch -p1 < /경로/bzPuTTY/patches/putty-0.85-bzputty.patch
```
정상이면 네 파일이 `patching file …`로 표시됩니다.

### 4. 빌드
```bash
cmake -S . -B build
cmake --build build -j"$(nproc)" --target putty pscp
```
결과는 `build/putty`, `build/pscp`입니다.

### 5. bzPuTTY에 연결
bzPuTTY 상단 **설정 ▾ → 경로 설정**에서 위 두 파일의 절대 경로를 지정합니다. 창 아래 상태 표시줄에 지정한 경로가 나옵니다. `--putty`, `--pscp` 옵션이나 `PUTTY_BIN`, `PSCP_BIN` 환경변수로 지정할 수도 있습니다.

패치가 들어갔는지 확인하려면 소스 폴더에서:
```bash
grep -c bzputty_suppress_fatal_popup unix/window.c unix/bzputty_plug.h
```
두 파일 모두 1 이상이 나오면 패치가 적용된 것입니다.

### 문제 해결
- **`The next patch would create the file unix/bzputty_plug.h, which already exists! Assume -R?`**
  이미 패치된 소스입니다. `n`을 입력하고 중단하세요(`y`를 누르면 패치가 취소됩니다). 이미 적용됐는지는 `patch -p1 --dry-run -R < …patch`가 오류 없이 끝나는지로 알 수 있습니다.
- **탭에 임베드되지 않거나 창이 따로 뜹니다.** 패치 안 된 `putty`를 쓰고 있을 가능성이 큽니다. 경로 설정과 상태 표시줄의 `putty` 경로가 방금 빌드한 `build/putty`인지 확인하세요. 시스템의 `/usr/bin/putty`나 `/usr/local/bin/putty`는 패치되지 않은 별도 파일입니다.
- **연결이 끊기면 "PuTTY Fatal Error" 팝업이 뜹니다.** 팝업 억제가 들어가기 전 버전으로 패치·빌드한 `putty`입니다. 이 patch로 소스를 새로 패치하고 다시 빌드하세요.
- **`.rej` 파일이 생기거나 `Hunk FAILED`가 나옵니다.** 소스가 0.85가 아니거나 이미 수정된 상태입니다. 원본 `putty-0.85.tar.gz`를 새 폴더에 풀어서 다시 적용하세요.
- **이전 버전의 패치나 스크립트로 수정한 소스에 다시 적용하고 싶을 때:** 가장 간단하고 확실한 방법은 소스를 새로 풀어서 위 3단계부터 다시 하는 것입니다.

### 되돌리기
같은 patch로 적용했다면 그대로 되돌릴 수 있습니다.
```bash
patch -R -p1 < /경로/bzPuTTY/patches/putty-0.85-bzputty.patch
```
원본과 완전히 같은 상태로 돌아갑니다(추가된 `bzputty_plug.h`도 삭제됩니다).

## English

bzPuTTY embeds PuTTY windows inside its tabs, so it needs a `putty` built from the official `putty-0.85` source with one small patch: `patches/putty-0.85-bzputty.patch`. It is applied with the standard `patch` command.

### What changes
| File | Change |
|---|---|
| `unix/bzputty_plug.h` | added: helpers for embedding, title sync and error reporting |
| `unix/main-gtk-application.c`, `unix/main-gtk-simple.c` | modified: embed into a tab when created (`PUTTY_PLUG_XID`) |
| `unix/window.c` | modified: title sync (`PUTTY_EMIT_TITLE`), connection-error popup suppression (`PUTTY_NO_FATAL_POPUP`) |

Without those environment variables the patched `putty` behaves exactly like the original: started on its own it opens a normal window and shows its usual error popups.

### 1. Prerequisites
```bash
# Debian / Ubuntu / Linux Mint
sudo apt install build-essential cmake pkg-config perl patch libgtk-3-dev

# Fedora
sudo dnf install gcc make cmake pkgconf perl patch gtk3-devel
```

### 2. Get the PuTTY 0.85 source
Download `putty-0.85.tar.gz` from the official PuTTY download page (the patch may not apply to other versions), and verify it with the signature or checksum published there.
```bash
tar -xzf putty-0.85.tar.gz
cd putty-0.85
```

### 3. Apply the patch
Try a dry run first, then apply.
```bash
patch --dry-run -p1 < /path/to/bzPuTTY/patches/putty-0.85-bzputty.patch
patch -p1 < /path/to/bzPuTTY/patches/putty-0.85-bzputty.patch
```
You should see `patching file …` for all four files.

### 4. Build
```bash
cmake -S . -B build
cmake --build build -j"$(nproc)" --target putty pscp
```
The results are `build/putty` and `build/pscp`.

### 5. Connect it to bzPuTTY
In bzPuTTY choose **Settings ▾ → Paths...** and enter the absolute paths of those two files; they are shown in the status bar. You can also use the `--putty` / `--pscp` options or the `PUTTY_BIN` / `PSCP_BIN` environment variables.

To check that the source is patched, from the source directory:
```bash
grep -c bzputty_suppress_fatal_popup unix/window.c unix/bzputty_plug.h
```
Both files should report 1 or more.

### Troubleshooting
- **`The next patch would create the file unix/bzputty_plug.h, which already exists! Assume -R?`**
  The source is already patched. Answer `n` and stop (`y` would undo the patch). `patch -p1 --dry-run -R < …patch` finishing without errors also tells you it is already applied.
- **The window is not embedded / opens separately.** You are probably running an unpatched `putty`. Check that the `putty` path in the Paths dialog and the status bar is the `build/putty` you just built. `/usr/bin/putty` or `/usr/local/bin/putty` are separate, unpatched files.
- **A "PuTTY Fatal Error" popup appears when the connection drops.** That `putty` was patched and built before popup suppression existed. Patch a fresh source with this patch and rebuild.
- **`.rej` files or `Hunk FAILED`.** The source is not 0.85 or was already modified. Extract the original `putty-0.85.tar.gz` into a new directory and apply again.
- **A source tree modified with an older patch or script:** the simplest and most reliable fix is to extract a fresh source and start again from step 3.

### Reverting
If you applied it with this patch, you can undo it with the same patch:
```bash
patch -R -p1 < /path/to/bzPuTTY/patches/putty-0.85-bzputty.patch
```
The tree returns exactly to the original (the added `bzputty_plug.h` is removed too).
