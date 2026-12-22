# Peel Brew 인수인계

2026-12-22, 0.1.1 기준입니다. 작업 폴더는 `K:\Peel-Brew-3DS`이고, 원격은 `ievy3/Peel-Brew`의 `main`입니다.
**push와 릴리스는 사용자의 승인을 받은 뒤에만 합니다.** Peel 3DS의 소스, 브랜치, 빌드 결과물은 읽기만 합니다.

## 구조

| 위치 | 하는 일 |
|---|---|
| `src/main.cpp` | 시작과 종료, 화면·입력 연결, 시험용 명령(`PEEL_BREW_CTL`), 끝날 때 Peel 열기 |
| `src/ui/app.*` | 화면과 동작 전부. `canvas.*`는 그리기, `strings.*`는 네 언어의 문구 |
| `src/database/` | `catalog.json` 읽기 |
| `src/storage/` | SD카드 찾기, 파일 목록, 설치 기록(`.peel-brew.json`), 삭제 |
| `src/download/`, `src/network/` | 받기, 검증, 저장 / HTTPS |
| `third_party/banana/` | BananaLinux의 MIT 코드(화면, 글자, 입력). 고치지 않음 |
| `database/source/` | 업스트림 원본(`universal-db.json`)과 우리 기록(`games/*.json`) |
| `database/compatibility/` | 기기 시험 결과 |
| `database/online/v1/` | 설치된 앱이 읽는 공개 목록. `pbdb.py build` 뒤 `pbdb.py publish`로만 바꾸며, main에 올리는 순간 모든 사용자에게 적용됨 |
| `database/generated/` | 스크립트가 만드는 앱용 데이터. 손으로 고치지 않음 |
| `scripts/`, `tests/`, `packaging/` | 빌드, 시험, 메뉴 타일 |
| `build/` | 임시 파일. git에 넣지 않음 |

지시서의 `src/input`은 없습니다. 입력은 `third_party/banana`가 맡고 우리 코드는 `main.cpp`에서 연결만 합니다.

## 빌드

Windows에서는 WSL Ubuntu 24.04의 root로 실행합니다. 필요한 것은 `g++`, `g++-aarch64-linux-gnu`와 arm64용 FreeType, libpng, libdrm, libcurl 헤더입니다.

```
bash scripts/build.sh device
bash tests/run.sh
bash scripts/build.sh host && bash scripts/render.sh build/render
python3 scripts/package.py /root/build/peel-brew/device/peel-brew
```

결과는 `release/`의 ZIP과 `SHA256SUMS`입니다. 같은 소스로 두 번 묶으면 같은 파일이 나옵니다.

## 게임 데이터 관리

`python scripts/pbdb.py all`이 받기, 라이선스, 주소, 체크섬, 호환성, 이미지, 빌드를 차례로 실행합니다. 하나씩도 됩니다.
Windows에서는 먼저 `PYTHONUTF8=1`을 설정하세요.

저장소에 쓸 수 있는 그림이 없는 게임은 `database/source/images`의 우리 그림을 씁니다. `<id>-icon.png`와 `<id>-art.png`는 `python assets/make_store_art.py <id>`가 그리고,
`<id>-play.png`는 기기에서 찍은 400×510 화면의 위 30줄(FPS 표시)을 잘라낸 것입니다. 원작의 로고와 캐릭터는 그리지 않습니다.
README의 큰 그림은 `docs/images/peel-brew.svg`를 브라우저로 1024×1024 PNG로 뽑은 것입니다. 앱 아이콘과는 별개입니다. 앱 아이콘은 사용자 승인 없이 바꾸지 않습니다.
2026-12-22에 사용자 승인으로 이름을 Peel Brew 3DS에서 Peel Brew로 바꾸고, 아이콘과 큰 그림의 리본에서 "3DS"를 지웠습니다.

새 게임을 넣는 순서:
1. `database/source/games/<id>.json`을 씁니다. 라이선스는 업스트림 표시를 믿지 말고 저장소에서 직접 읽습니다.
2. `pbdb.py licenses --pin <id>`, `checksums --pin <id>`, `images --pin <id>`로 검토한 버전을 고정합니다.
3. `pbdb.py build --include-untested`와 `package.py --test-build`로 시험판을 만들어 기기에서 받고 플레이합니다.
4. `database/compatibility/<id>.json`에 결과를 적습니다. **제목 화면까지만 봤다면 "플레이 가능"으로 적지 않습니다.**
5. `pbdb.py build`는 시험했고 실행되는 게임만 넣습니다. 새 버전이 나오면 체크섬이 달라지므로 다시 시험해야 합니다.

## 기기 설치 경로

| 경로 | 내용 |
|---|---|
| `/data/store/apps/peelbrew/` | 앱 |
| `/data/store/tiles/Peel Brew.sh`, `media/box`, `media/label` | 메뉴 타일과 아이콘. 0.1.1-dev까지의 `Peel Brew 3DS` 파일은 새 타일이 있으면 앱이 지웁니다(내용이 그대로일 때만) |
| `/data/peel-brew/` | 설정과 마지막 실행 기록 |
| `/data/roms/3ds/Homebrew/`, `/run/sd2/roms/3ds/Homebrew/` | 받은 게임(SD1, SD2) |

시스템 파일은 건드리지 않습니다. 새 타일은 메뉴에서 "Apps"를 나갔다 들어오면 보입니다.

## 기기 시험 도구

`tests/device/dev.sh`를 씁니다. 다른 세션과 기기를 함께 쓰므로 먼저 비어 있는지 확인하고(`scripts/device-free.sh`) 자리를 잡은 뒤(`claim`) 끝나면 돌려줍니다(`release`).
`pad`는 지금 어떤 앱이 떠 있는지 확인하고 나서만 버튼을 누릅니다. 이 확인이 없던 때 EasyPSP를 잘못 연 적이 있습니다.

- 메뉴가 열려 있을 때 A를 보내기 전에는 화면을 캡처해 선택된 앱을 확인하세요.
- 게임 안에서 START는 대개 그 홈브류의 종료입니다. Peel로 돌아가려면 F+START를 누릅니다.

## 주요 결정

- **테마 색은 두 벌**: `canvas.cpp`의 `color::theme`에 있습니다. 새 색을 넣을 때는 글자와 배경의 명암비를 4.5 이상으로 맞추세요.
- **SDL을 쓰지 않음**: BananaOS의 다른 앱과 같은 화면·입력 코드를 써서 프로그램이 약 330KB이고 50ms 안에 뜹니다.
- **목록은 앱 안에 두고 GitHub에서 새로 받음**: 앱에 든 목록으로 바로 동작하고, 열 때 `database/online/v1`의 공개 목록이 더 새로우면 받아 씁니다. 별도 서버는 없고, 그 목록의 `app` 값으로 새 스토어 버전을 알립니다.
- **정확한 해시만 설치**: 개발자가 파일을 바꿔치기하면 설치되지 않습니다.
- **UniStore 스크립트는 받지도 실행하지도 않음**
- **우리 파일만 지움**: 설치 기록과 내용이 일치하는 파일만 지웁니다. 바뀐 파일과 직접 넣은 파일은 남깁니다.
- **게임을 넣지 않는 기준**: [README.ko.md](../README.ko.md)에 있습니다. 제외한 게임의 이름과 메모는 저장소에 넣지 않습니다.
- **소리 파일**: 기록에 `"sound": true`가 있는 게임을 받으면, 없을 때만 빈 `dspfirm.cdc`를 만듭니다. `Storage::soundFile`을 보세요.
- **GitHub는 로그인 없이 조회**: 사용자의 계정으로 저장소를 대량 조회하지 않습니다.

## Peel 3DS와의 연결

Peel은 `roms/3ds/Homebrew/*.3dsx`를 스스로 찾으므로 바꿀 것이 없었습니다. 앱의 "Peel 3DS 열기"는 Peel의 메뉴 타일을 그대로 실행합니다.
**고른 게임으로 바로 들어가는 기능은 넣지 않았습니다.** Peel 타일에 게임을 지정하는 공식 방법이 없어 Peel을 고쳐야 하기 때문입니다.
필요하면 Peel 쪽에 "파일 경로를 받으면 그 게임을 여는" 인자 하나를 별도 작업으로 제안합니다.

## 남은 일

시험 결과와 확인하지 못한 항목은 [test-results.ko.md](test-results.ko.md)에 있습니다.

1. RG DS와 BananaOS 0.8.1에서 설치, 화면, 입력 확인
2. 사람이 직접 소리와 재우기/깨우기, 다운로드 중 카드 뽑기 확인
3. 승인받으면 GitHub Actions로 `pbdb.py`의 주소, 라이선스, 체크섬 확인을 정기 실행. 게임 시험은 자동화할 수 없습니다
