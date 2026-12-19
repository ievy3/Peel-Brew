# Peel Brew 3DS 설치 및 사용 설명서

[English](manual.md) · **한국어** · [简体中文](manual.zh-CN.md)

개발판 0.1.0-dev 기준입니다. RG DS Plus와 RG DS의 BananaOS에서 쓰는 홈브류 스토어 앱입니다.
ZIP은 [릴리스 페이지](https://github.com/ievy3/Peel-Brew-3DS/releases/tag/v0.1.0-dev)에서 받습니다.

## 설치

### SD카드로 설치
1. 기기를 끄고 SD카드 1을 PC에 연결합니다.
2. `Peel-Brew-3DS-v0.1.0-dev-BananaOS-aarch64.zip`을 카드 데이터 영역의 맨 위 폴더(`roms` 폴더가 있는 곳)에 풉니다.
3. 카드를 넣고 켜면 Peel 3DS 옆에 **Peel Brew 3DS**가 나타납니다.

### SSH로 설치
BananaOS 설정에서 SSH를 켠 뒤, PC에서 실행합니다. 주소는 기기에 표시된 것으로 바꾸세요.

```
ssh root@기기주소 "cat > /data/pb.zip && cd /data && python3 -m zipfile -e pb.zip . && rm pb.zip && sync" < Peel-Brew-3DS-v0.1.0-dev-BananaOS-aarch64.zip
```

메뉴에 바로 보이지 않으면 메뉴를 새로 고치거나 다시 켜세요.

### 제거
`store/apps/peelbrew` 폴더, `store/tiles/Peel Brew 3DS.sh`, `store/tiles/media/box`와 `label`의 `Peel Brew 3DS.png`,
설정 폴더 `peel-brew`를 지웁니다. 받은 게임은 `roms/3ds/Homebrew`에 그대로 남습니다.

## 조작

| 버튼 | 동작 |
|---|---|
| 방향키, 왼쪽 스틱 | 이동. 좌우는 한 페이지씩 |
| A | 선택, 다운로드 |
| B | 뒤로, 취소. 둘러보기 첫 화면에서는 종료 |
| X | 검색 |
| Y | 정렬과 분류 |
| L / R | 탭 이동 |
| START | 메뉴 |
| 터치 | 첫 터치로 고르고 한 번 더 누르면 실행. 끌면 스크롤 |

## 게임 받기
1. **둘러보기**에서 게임을 고르면 위 화면에 설명, 버전, 크기, 라이선스, Peel 3DS 호환성이 나옵니다.
2. A를 누릅니다. 카드가 두 장이면 저장할 카드를 고릅니다. 설정에서 기본 카드를 정해 둘 수 있습니다.
3. 받은 파일이 검토한 파일과 같은지 확인한 뒤에만 `roms/3ds/Homebrew`에 저장합니다.
4. **Peel 3DS를 열면** 라이브러리에 게임이 나타납니다. BananaOS 메뉴에는 나오지 않습니다.

다운로드는 B로 언제든 취소할 수 있고, 받다 만 파일은 지워집니다. 게임이 자동으로 실행되지는 않습니다.

## 이식판

이식판 탭에는 다른 기기의 상용 게임을 3DS용으로 옮긴 프로그램이 있습니다. 대부분 **원본 게임 파일이 있어야** 실행됩니다.

1. 받기를 누르면 필요한 게임, 파일, 넣을 위치가 나옵니다. 다운로드를 고르면 프로그램만 받습니다.
2. 직접 가지고 있는 원본 게임의 파일을 SD카드 1의 `peel/save/Azahar/sdmc` 아래에 넣으세요. 폴더가 없으면 만드세요.
   프로그램을 SD카드 2에 받았어도 원본 파일은 SD카드 1에 넣습니다.
3. 안내를 다시 보려면 받은 이식판을 골라 "필요한 원본 파일"을 여세요.

원본 파일이 없으면 안내 문구가 나오는 이식판도 있고, 검은 화면만 나오는 이식판도 있습니다. `메뉴 + START`로 Peel 3DS 목록에 돌아올 수 있습니다.

일부 게임은 `3ds/dspfirm.cdc` 파일이 없으면 실행되지 않거나 소리가 나지 않습니다. 이런 게임을 받으면 앱이 SD카드 1의 `peel/save/Azahar/sdmc/3ds`에 **빈 파일**을 하나 만듭니다. 이미 파일이 있으면 건드리지 않습니다. 게임을 지워도 이 파일은 남습니다.

스토어는 원본 게임 파일을 제공하거나 찾아 주지 않습니다. Bugdom과 Cro-Mag Rally는 허가를 받아 전체가 공개된 게임이라 그대로 받으면 됩니다.

## 밝은 테마
설정의 **테마**에서 "어둡게"와 "밝게" 중에 고릅니다. 바로 바뀌고, 앱을 다시 켜도 그대로입니다.

## 게임 그림
게임 저장소에 쓸 수 있는 그림이 없으면 직접 만든 것을 씁니다. 실행해 본 게임은 실제 화면을 찍었고, 원본 파일이 없어 실행하지 못한 이식판은 새로 그렸습니다.
그린 그림에는 `PEEL BREW ART, NOT A SCREENSHOT`이라고 적혀 있습니다.

## 호환성 표시

| 표시 | 뜻 |
|---|---|
| 🟢 플레이 가능 | 기기에서 직접 플레이해 확인했습니다 |
| 🟡 일부 문제 | 플레이는 되지만 문제가 있습니다. 내용은 게임 설명 아래에 있습니다 |
| 🔴 실행 불가 | 실행되지 않거나 플레이할 수 없습니다 |
| ⚪ 미확인 | 아직 시험하지 않았습니다 |

## 보관함
- **설치됨**: 이 앱으로 받은 게임입니다. 지울 수 있고, Peel 3DS의 세이브는 그대로 둡니다.
- **내 파일**: 직접 넣은 파일입니다. 앱이 바꾸거나 지우지 않습니다.
- **변경됨**: 받은 뒤에 내용이 바뀐 파일입니다. 안전을 위해 지우지 않습니다.

## 문제가 생기면
- **보안 연결 실패**: 시계가 틀리면 생깁니다. Wi-Fi에 연결한 뒤 시간이 맞춰질 때까지 잠시 기다리세요.
- **SD카드 2가 보이지 않음**: 카드에 `roms` 폴더가 있어야 합니다.
- 실행 기록은 `/data/peel-brew/app.log`에 남습니다.

---
Data from Universal-DB by Universal-Team.
Compatibility information and additional metadata are maintained by the Peel Brew 3DS project.
Peel Brew 3DS is an independent project and is not affiliated with Universal-Team.
