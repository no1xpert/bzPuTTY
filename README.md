# bzPuTTY

**한국어** · [English](README.en.md)

> 제품명은 **bzPuTTY**, 실행 파일·경로·명령어는 소문자 `bzputty`입니다.

GTK3 + X11(`GtkSocket` / `GtkPlug`) 기반 멀티탭 **PuTTY** 및 내장 **PSCP** 파일 전송 GUI 프런트엔드입니다.

## 주요 기능

- **멀티탭 터미널**: `ssh`, `telnet`, `serial` 접속, 환경별 탭 색상 구분 (`dev`, `staging`, `prod`, `default`)
- **내장 PSCP 전송 탭**: 프로토콜에서 `pscp` 선택 시 즉시 전송 탭 열림. 업로드/다운로드, `Host / Target`·`User(-l)`·`Port(-P)` 분리 입력(`user@host` 자동 분리), Auto/SFTP/SCP, `.ppk` 키, `-r`/`-p`/`-C`/`-batch`, 대화형 비밀번호·호스트키 응답 바
- **세션 뷰 오버레이 (`F9`)**: 좌측 플로팅 세션 목록, 검색·북마크 관리, `Esc` 닫기
- **설정 메뉴**: 툴바의 `설정 ▾`에 `경로 설정`(putty/pscp 위치)과 `PuTTY 설정`(세션 추가·수정)을 묶음
- **도움말 (`F1` 또는 `?` 버튼)**: F9 세션 목록과 같은 방식의 오버레이로 사용법과 전체 단축키 표시, `Esc` 닫기
- **운영 편의**: `Broadcast`(연결된 탭 일괄 전송, `xdotool` 필요), `한` / `EN` 실시간 언어 전환
- **시작 안내**: 열린 탭이 없을 때 사용법·단축키 표시
- **탭 관리**: 탭마다 번호(1, 2, …) 표시, 현재 탭만 강조색. 최대 30개까지 열 수 있고(`BZPUTTY_MAX_TABS`로 1~99 조정) 많을 때는 `Alt+숫자` / `Ctrl+Shift+G`로 이동
- **메뉴바 숨김**: `Ctrl+Shift+H`으로 상단 메뉴바를 접고 탭 줄만 남겨 터미널 영역을 넓힘. 숨긴 상태에서 `Ctrl+Shift+T`를 누르면 주소 입력줄이 임시로 나타나고 접속하거나 `Esc`를 누르면 다시 숨겨짐. 열린 탭이 없으면 항상 표시
- **터미널 크기 표시**: 하단 `cols×rows | W×H` 배지, 종료 탭 상태 표시(`[종료]` / `[Closed]`)

## 단축키

터미널(PuTTY)에 포커스가 있어도 동작하며, 한글 입력 상태에서도 사용할 수 있습니다.

| 키 | 동작 |
| :--- | :--- |
| `F9` | 세션 목록 열기/닫기 |
| `F1` | 도움말 열기/닫기 |
| `Ctrl+Shift+T` | 주소 입력창으로 이동 |
| `Ctrl+Shift+W` | 현재 탭 닫기 |
| `Ctrl+Shift+D` | 현재 탭 복제 |
| `Ctrl+Shift+R` | 재접속 (터미널 탭) |
| `Ctrl+Shift+P` | 현재 세션으로 전송 탭 열기 |
| `Ctrl+Shift+B` | Broadcast 바 켜기/끄기 |
| `Ctrl+PgUp` / `Ctrl+PgDn` | 이전 / 다음 탭 |
| `Alt+1` … `Alt+9`, `Alt+0` | 1~9번, 10번 탭으로 이동 |
| `Ctrl+Shift+G` | 탭 찾기: 번호(예: `15`) 또는 이름 일부 입력 후 Enter (11번 이후 탭 이동에 사용) |
| `Ctrl+Shift+H` | 메뉴바(주소 입력·버튼 줄) 숨기기/보이기 |

## 보안 관련 동작

- 호스트·장치명이 `-`로 시작하거나 공백/제어문자를 포함하면 접속·전송을 거부합니다(옵션 주입 방지).
- PSCP 추가 옵션의 `-pw`는 차단합니다(프로세스 목록 노출). 비밀번호는 전송 중 하단 응답 바, 또는 `.ppk` 키/에이전트를 사용하세요.
- 설정(`~/.config/bzputty/`)은 `0600` 권한으로 저장됩니다. 비밀번호는 저장하지 않습니다.
- Broadcast 대상에 `prod` 탭이 있으면 전송 전 확인 창이 표시됩니다.

## 요구 사항

- Linux X11 데스크톱 (`GtkSocket`/`GtkPlug`는 X11 백엔드 전용. Wayland 에서는 XWayland 필요)
- `gcc`, `make`, `pkg-config`, `patch`, `cmake`, GTK3 개발 헤더 (`libgtk-3-dev` / `gtk3-devel`)
- `putty-0.85` 공식 소스 (`putty-0.85.tar.gz`)
- (선택) `xdotool` — Broadcast 기능용

## PuTTY 0.85 패치 및 빌드

bzPuTTY는 `PUTTY_PLUG_XID` 임베드와 `PUTTY_EMIT_TITLE` 제목 동기화를 위해 패치된 `putty`가 필요합니다. 패치된 `putty`도 `PUTTY_PLUG_XID`가 없으면 원본과 똑같이 독립 실행됩니다. (패치 없는 `putty`로는 탭 임베딩이 되지 않습니다.)

### 방법 1. 표준 patch 파일 (권장)

```bash
tar -xzf putty-0.85.tar.gz
cd putty-0.85
patch --dry-run -p1 < <bzputty-저장소경로>/patches/putty-0.85-bzputty.patch
patch -p1 < <bzputty-저장소경로>/patches/putty-0.85-bzputty.patch
cmake -S . -B build
cmake --build build -j"$(nproc)" --target putty pscp
```

패치에 포함된 변경 파일:

- `unix/bzputty_plug.h` (추가)
- `unix/main-gtk-application.c` (수정)
- `unix/main-gtk-simple.c` (수정)
- `unix/window.c` (수정: 제목 동기화 + 연결 오류 팝업 억제)

### 방법 2. 패치 스크립트 (대안)

```bash
python3 scripts/patch_putty_gtkplug.py <putty-0.85 소스 경로> --dry-run
python3 scripts/patch_putty_gtkplug.py <putty-0.85 소스 경로>
python3 scripts/patch_putty_gtkplug.py <putty-0.85 소스 경로> --revert   # 원복
```

빌드 후 bzPuTTY 상단 **설정 ▾ → 경로 설정** 창에서 `build/putty`, `build/pscp` 경로를 지정합니다.

## bzPuTTY 빌드 및 설치

```bash
make clean && make && make install
```

실행 (파일 관리자에서 더블클릭하지 말고 터미널 또는 런처에서 실행):

```bash
~/.local/bin/bzputty [--putty PATH] [--pscp PATH] [--lang ko|en] [--debug]
```

## 환경변수

| 변수 | 용도 |
| :--- | :--- |
| `PUTTY_BIN` / `PSCP_BIN` | `putty` / `pscp` 경로 (`--putty`/`--pscp` 다음, 경로 설정보다 우선) |
| `BZPUTTY_LANG` | UI 언어 (`ko` \| `en`) |
| `BZPUTTY_MAX_TABS` | 최대 탭 수 (1~99, 기본 `30`) |
| `BZPUTTY_OVERLAY_W` | 좌측 세션 오버레이 폭 (px, 기본 `277`) |
| `BZPUTTY_OVERLAY_DEBUG=1` | 오버레이 좌표/크기 디버그 로그(`stderr`) |
| `BZPUTTY_FONT` | `80×24` 초기 창 계산용 폰트 (예: `Monospace 12`) |
| `BZPUTTY_CELL_W`, `BZPUTTY_CELL_H` | 문자 셀 크기(px) 수동 보정 |

## 저장소 구조

```text
.
├── bzputty.c                       # 메인 GTK3 애플리케이션 소스
├── Makefile                        # 빌드/설치 규칙
├── patches/
│   └── putty-0.85-bzputty.patch    # PuTTY 0.85 원본 대비 표준 패치 (-p1)
├── scripts/
│   └── patch_putty_gtkplug.py      # 같은 변경을 적용하는 대안 스크립트
├── .gitignore
├── LICENSE
├── README.md                       # 한국어
└── README.en.md                    # English
```

## 참고

- 접속 실패 등 PuTTY의 치명 오류 팝업은 bzPuTTY가 띄운 터미널에서만 억제됩니다(`PUTTY_NO_FATAL_POPUP=1`). 팝업 대신 해당 탭에 `세션이 종료되었습니다: <사유>` 배너와 재접속/탭 닫기 버튼이 표시됩니다. 독립 실행한 `putty`는 원본과 동일하게 팝업을 띄웁니다.
- 이전 버전의 스크립트로 패치한 소스 트리에는 `python3 scripts/patch_putty_gtkplug.py <소스 경로>`를 다시 실행하면 팝업 억제만 추가로 적용됩니다.

## 홈페이지

[bzlab.dev](https://bzlab.dev)

## 배포 파일 무결성 확인

릴리스에는 `bzputty-<버전>.tar.gz`와 그 해시 파일 `bzputty-<버전>.tar.gz.sha256`이 함께 올라갑니다.

```bash
sha256sum -c bzputty-0.1.0.tar.gz.sha256        # 내려받은 tarball 자체 확인
tar -xzf bzputty-0.1.0.tar.gz && cd bzputty-0.1.0
sha256sum -c SHA256SUMS                          # 압축 안의 모든 소스 파일 확인
cat COMMIT                                       # 어느 커밋에서 만들었는지
```

`SHA256SUMS`는 tarball 안에 들어 있는 모든 파일의 해시이고, `COMMIT`은 기준 커밋입니다. 릴리스 파일은 `scripts/make-release.sh <버전>`으로 만듭니다.

## 라이선스

[MIT License](LICENSE)
