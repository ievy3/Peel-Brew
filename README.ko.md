<div align="center">

[English](README.md) · **한국어** · [简体中文](README.zh-CN.md)

<img src="docs/images/peel-brew.png" width="260" height="260" alt="Peel Brew">

# Peel Brew

[![릴리스 v0.1.0](https://img.shields.io/badge/릴리스-v0.1.0-2ea44f)](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0) [![GitHub 다운로드](https://img.shields.io/github/downloads/ievy3/Peel-Brew/total?label=GitHub%20다운로드)](https://github.com/ievy3/Peel-Brew/releases) ![게임 43개](https://img.shields.io/badge/%EA%B2%8C%EC%9E%84-43%EA%B0%9C-f46a06) [![라이선스 GPL-3.0-or-later](https://img.shields.io/badge/%EB%9D%BC%EC%9D%B4%EC%84%A0%EC%8A%A4-GPL--3.0--or--later-1f6feb)](LICENSE)

RG DS Plus와 RG DS용 홈브류 스토어입니다. 오픈소스 닌텐도 3DS 홈브류를 찾아 받고 Peel 3DS에서 플레이합니다.
v0.1.1-dev까지는 이름이 Peel Brew 3DS였습니다.

**[v0.1.0 · 릴리스](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0)** · BananaOS 0.8.0

**[ZIP 다운로드 · AArch64 · 2.6 MiB](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip)** · [설치](#설치) · [사용 설명서](docs/manual.ko.md)

<img src="docs/screenshots/device/11-discover-ko.png" width="260" alt="게임 목록"> <img src="docs/screenshots/device/12-settings-ko.png" width="260" alt="설정">

</div>

- **43개 수록**: 홈브류 게임 20개, 이식판 23개
- 파일은 개발자의 공식 GitHub 릴리스에서 HTTPS로 받고, 기록해 둔 SHA-256과 일치해야만 설치합니다.
- 항목마다 호환성(플레이 가능, 일부 문제, 실행 불가, 미확인)과 시험한 버전, 기기, 날짜를 보여 줍니다.
- 게임 목록을 인터넷에서 새로 받아, 앱을 다시 설치하지 않아도 새 게임과 새 버전이 보입니다.
- 직접 넣은 파일은 바꾸거나 지우지 않습니다. 백그라운드에서 돌지 않고, 게임을 저절로 실행하지도 않습니다.
- 영어, 한국어, 중국어 간체와 번체를 지원합니다.

에뮬레이터와 게임은 들어 있지 않습니다. 상용 게임 파일, CIA 설치, 설치 스크립트는 지원하지 않습니다.

## 이식판

이식판은 따로 탭이 있습니다. 대부분 **직접 가지고 있는 원본 게임의 파일이 필요합니다.** 무엇이 필요한지 받기 전에 알려 주며,
그 파일을 제공하거나 받는 곳을 안내하지 않습니다. 플레이해 보지 못한 이식판은 "미확인"으로 표시합니다.

## 게임을 넣지 않는 이유

Universal-DB, 여러 위키와 공개 목록의 게임을 검토했습니다. 아래 중 하나라도 해당하면 넣지 않습니다.

| 이유 | 설명 |
|---|---|
| **라이선스가 없거나 불분명함** | 개발자가 재배포를 허락했는지 알 수 없습니다. 무료로 받을 수 있다고 해서 재배포가 허락된 것은 아닙니다. |
| **상용 게임의 데이터가 들어 있음** | 상용 게임에서 가져온 그림, 소리, 스테이지나 코드가 파일에 들어 있습니다. |
| **권리 없는 파일로 안내함** | 프로그램이나 설명이 권리자의 허락 없는 게임 파일을 받게 합니다. |
| **상용 게임을 그대로 따라 함** | 상용 게임의 이름, 캐릭터나 고유한 구성을 그대로 씁니다. 원본이 필요한 이식판은 별도 탭에서 다룹니다. |
| **그림과 소리의 출처를 알 수 없음** | 코드에 라이선스가 있어도 그림, 음악, 효과음이나 글꼴의 출처가 적혀 있지 않습니다. |
| **설치할 수 있는 공식 파일이 없음** | 개발자의 GitHub 릴리스에 `.3dsx`가 없습니다. CIA나 압축 파일만 있거나, 게시판 첨부, 파일 공유 사이트, 남이 올린 사본뿐인 경우입니다. |
| **같은 버전의 파일이 바뀜** | 개발자가 버전을 올리지 않고 파일을 바꿔 검증값을 고정할 수 없습니다. |
| **실행되지 않거나 시험이 부족함** | Peel 3DS에서 실행되지 않거나 실제 플레이를 확인하지 못했습니다. 이식판은 "미확인"으로 넣기도 합니다. |
| **완성된 게임이 아님** | 시연용, 편집기, 미완성 시험판이거나 기기에 없는 장치가 필요합니다. |

넣지 않았다고 해서 게임이 나쁘다는 뜻은 아닙니다. 개발자가 라이선스를 붙이거나, 그림과 소리의 출처를 밝히거나,
`.3dsx` 릴리스를 올리면 대부분 다시 검토할 수 있습니다. 라이선스에 대한 저희의 해석이며 법률 자문이 아닙니다.

**개발자와 권리자께:** 내용이 잘못됐거나 목록에서 빼기를 원하시면 이슈를 남겨 주세요.

## 설치

[ZIP을 받아](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip) 1번 SD카드의 맨 위 폴더에 풀면 다른 스토어 앱 옆에 "Peel Brew"가 나타납니다(v0.1.1-dev까지는 "Peel Brew 3DS"). 자세한 방법은 [설명서](docs/manual.ko.md)를 보세요.
받은 게임은 `roms/3ds/Homebrew`에 저장되고, BananaOS 메뉴가 아니라 Peel 3DS 목록에 나옵니다.

`3ds/dspfirm.cdc`가 없으면 멈추거나 소리가 나지 않는 게임이 있습니다. 이런 게임을 받을 때 파일이 없으면 Peel의 SD 폴더에 빈 파일을 만듭니다.
앱이 `roms/3ds/Homebrew`와 앱 폴더 밖에 쓰는 파일은 이것뿐입니다.

RG DS Plus, BananaOS 0.8.0, Peel 3DS 0.2.10에서 시험했습니다. RG DS와 BananaOS 0.8.1은 아직 시험하지 않았고 소리도 확인하지 못했습니다.
[시험 결과](docs/test-results.ko.md)와 [화면 자료](docs/screenshots/README.ko.md)도 있습니다. 직접 빌드하는 방법은 [영어 설명의 Build](README.md#build)를 보세요.

## 크레딧

만든 사람: **NP**. 다음 분들께 감사드립니다.

- **수록된 모든 게임과 이식판의 개발자**: 이름, 라이선스, 소스 저장소는 [THIRD_PARTY.md](THIRD_PARTY.md)에 있고, 앱에서도 개발자를 보여 줍니다.
- **[Universal-Team](https://github.com/Universal-Team/db)**: 게임 목록의 출발점인 Universal-DB
- **[BananaLinux](https://github.com/Bananalinux/BananaLinux)**: BananaOS, 그리고 이 앱이 쓰는 화면·글자·입력 코드(MIT)
- **[Azahar](https://github.com/azahar-emu/azahar)**: Peel 3DS의 바탕이 된 에뮬레이터
- **[Noto CJK](https://github.com/notofonts/noto-cjk)**: Noto Sans KR 글꼴(OFL-1.1)
- **[devkitPro](https://devkitpro.org/)와 3DS 홈브류 커뮤니티**: 이 게임들을 가능하게 한 도구

> Data from Universal-DB by Universal-Team.
> Compatibility information and additional metadata are maintained by the Peel Brew project.
> Peel Brew is an independent project and is not affiliated with Universal-Team.

기본 그림과 상태 그림, 맨 위의 그림, 저장소에 그림이 없는 게임의 아이콘과 스토어 이미지는 이 프로젝트를 위해 만들었습니다.
원작의 로고나 캐릭터 없이 새로 그렸거나 실행 중인 게임을 직접 찍은 것이고, 그린 스토어 이미지에는 게임 화면이 아니라고 적었습니다.

## 라이선스

Peel Brew의 코드와 그림은 MIT 라이선스로 배포합니다([LICENSE](LICENSE)). `database/`의 게임 목록은 Universal-DB 자료를 사용하며
GNU GPL 버전 3 이상을 따릅니다([database/LICENSE](database/LICENSE)). 게임과 각 게임 저장소의 그림, 제3자 자료는 각자의 라이선스를 따릅니다.
Nintendo, BananaOS, Azahar, 수록된 게임의 개발자와는 관계가 없습니다. 게임 이름은 각 권리자의 것입니다.
