// SPDX-License-Identifier: MIT
#include "strings.h"
#include "../version.h"

namespace words {
const Text
    discover{{"Discover", "둘러보기", "发现", "探索"}},
    library{{"Library", "보관함", "库", "收藏庫"}},
    settings{{"Settings", "설정", "设置", "設定"}},
    search{{"Search games", "게임 검색", "搜索游戏", "搜尋遊戲"}},
    all{{"All", "전체", "全部", "全部"}},
    noResults{{"No games found", "찾는 게임이 없습니다", "没有找到游戏", "找不到遊戲"}},
    noResultsHint{{"Change the search or the category.", "검색어나 분류를 바꿔 보세요.", "请更改搜索内容或分类。", "請更改搜尋內容或分類。"}},
    emptyLibrary{{"No homebrew yet", "아직 홈브류가 없습니다", "还没有自制游戏", "還沒有自製遊戲"}},
    emptyLibraryHint{{"Games you download appear here.", "다운로드한 게임이 여기에 표시됩니다.", "下载的游戏会显示在这里。", "下載的遊戲會顯示在這裡。"}},
    back{{"Back", "뒤로", "返回", "返回"}},
    exit{{"Exit", "종료", "退出", "結束"}},
    select{{"Select", "선택", "选择", "選擇"}},
    filter{{"Filter", "정렬", "筛选", "篩選"}},
    close{{"Close", "닫기", "关闭", "關閉"}},
    cancel{{"Cancel", "취소", "取消", "取消"}},
    retry{{"Try again", "다시 시도", "重试", "重試"}},
    get{{"Get", "받기", "获取", "取得"}},
    installed{{"Installed", "설치됨", "已安装", "已安裝"}},
    update{{"Update", "업데이트", "可更新", "可更新"}},
    changed{{"Modified", "변경됨", "已修改", "已修改"}},
    yours{{"Your file", "내 파일", "自有文件", "自有檔案"}},
    download{{"Download", "다운로드", "下载", "下載"}},
    remove{{"Delete", "삭제", "删除", "刪除"}},
    confirmRemove{{"Delete this game?", "이 게임을 삭제할까요?", "要删除这个游戏吗？", "要刪除這個遊戲嗎？"}},
    removeNote{{"Only the game file is deleted. Save data in Peel 3DS is kept.", "게임 파일만 삭제합니다. Peel 3DS의 세이브는 그대로 둡니다.",
        "仅删除游戏文件，Peel 3DS 中的存档会保留。", "僅刪除遊戲檔案，Peel 3DS 中的存檔會保留。"}},
    removed{{"Deleted", "삭제했습니다", "已删除", "已刪除"}},
    removeFailed{{"Could not delete the file. Check the SD card.", "파일을 삭제하지 못했습니다. SD카드를 확인하세요.", "无法删除文件，请检查 SD 卡。", "無法刪除檔案，請檢查 SD 卡。"}},
    removeRefused{{"This file is not the one the store installed, so it was left alone.", "스토어가 설치한 파일과 달라서 그대로 두었습니다.",
        "此文件与商店安装的不同，因此未作改动。", "此檔案與商店安裝的不同，因此未作變更。"}},
    openPeel{{"Open Peel 3DS", "Peel 3DS 열기", "打开 Peel 3DS", "開啟 Peel 3DS"}},
    openPeelNote{{"Closes this app", "이 앱은 종료됩니다", "将关闭本应用", "將關閉本應用程式"}},
    chooseCard{{"Download to", "다운로드 위치", "下载到", "下載到"}},
    cardFull{{"Not enough space", "공간 부족", "空间不足", "空間不足"}},
    noCard{{"No SD card found", "SD카드를 찾을 수 없습니다", "未找到 SD 卡", "找不到 SD 卡"}},
    noCardHint{{"Insert a card with a roms folder and try again.", "roms 폴더가 있는 카드를 넣고 다시 시도하세요.", "请插入含有 roms 文件夹的卡后重试。", "請插入含有 roms 資料夾的卡後重試。"}},
    card{{"SD card", "SD카드", "SD 卡", "SD 卡"}},
    free{{"free", "남음", "可用", "可用"}},
    of{{"of", "/", "/", "/"}},
    downloading{{"Downloading", "다운로드 중", "正在下载", "正在下載"}},
    verifying{{"Checking the file", "파일 확인 중", "正在校验文件", "正在驗證檔案"}},
    attempt{{"Connection lost, trying again", "연결이 끊겨 다시 시도 중", "连接中断，正在重试", "連線中斷，正在重試"}},
    done{{"Ready to play", "설치 완료", "安装完成", "安裝完成"}},
    doneHint{{"Open Peel 3DS to find it in the library.", "Peel 3DS를 열면 라이브러리에 나타납니다.", "打开 Peel 3DS 即可在游戏库中找到。", "開啟 Peel 3DS 即可在遊戲庫中找到。"}},
    failed{{"Download failed", "다운로드 실패", "下载失败", "下載失敗"}},
    version{{"Version", "버전", "版本", "版本"}},
    developer{{"Developer", "개발자", "开发者", "開發者"}},
    released{{"Released", "출시일", "发布日期", "發布日期"}},
    size{{"Size", "크기", "大小", "大小"}},
    license{{"License", "라이선스", "许可证", "授權條款"}},
    players{{"Players", "인원", "人数", "人數"}},
    controls{{"Controls", "조작", "操作", "操作"}},
    compat{{"In Peel 3DS", "Peel 3DS 호환성", "Peel 3DS 兼容性", "Peel 3DS 相容性"}},
    tested{{"Tested on", "시험 환경", "测试环境", "測試環境"}},
    notTested{{"Not tested yet", "아직 시험하지 않음", "尚未测试", "尚未測試"}},
    knownIssues{{"Known issues", "알려진 문제", "已知问题", "已知問題"}},
    category{{"Category", "분류", "分类", "分類"}},
    theme{{"Theme", "테마", "主题", "主題"}},
    dark{{"Dark", "어둡게", "深色", "深色"}},
    light{{"Light", "밝게", "浅色", "淺色"}},
    sort{{"Sort by", "정렬", "排序", "排序"}},
    byName{{"Name", "이름순", "名称", "名稱"}},
    byDate{{"Newest first", "최신순", "最新优先", "最新優先"}},
    language{{"Language", "언어", "语言", "語言"}},
    system{{"Same as BananaOS", "BananaOS 설정 따르기", "跟随 BananaOS", "跟隨 BananaOS"}},
    defaultCard{{"Download to", "기본 다운로드 위치", "默认下载位置", "預設下載位置"}},
    ask{{"Ask every time", "매번 묻기", "每次询问", "每次詢問"}},
    imageCache{{"Image cache limit", "이미지 캐시 한도", "图片缓存上限", "圖片快取上限"}},
    clearCache{{"Clear image cache", "이미지 캐시 비우기", "清除图片缓存", "清除圖片快取"}},
    cleared{{"Cleared", "비웠습니다", "已清除", "已清除"}},
    database{{"Game database", "게임 데이터베이스", "游戏数据库", "遊戲資料庫"}},
    games{{"Games found", "찾은 게임", "找到的游戏", "找到的遊戲"}},
    find{{"Search", "검색", "搜索", "搜尋"}},
    app{{"App version", "앱 버전", "应用版本", "應用程式版本"}},
    credits{{"Licenses and credits", "라이선스와 출처", "许可与致谢", "授權與致謝"}},
    storage{{"Storage", "저장 공간", "存储空间", "儲存空間"}},
    notInserted{{"Not available", "사용할 수 없음", "不可用", "無法使用"}},
    sourcePage{{"Project page", "프로젝트 페이지", "项目页面", "專案頁面"}},
    menu{{"Menu", "메뉴", "菜单", "選單"}},
    erase{{"Erase", "지우기", "删除", "刪除"}},
    space{{"Space", "띄어쓰기", "空格", "空格"}},
    show{{"Show", "보기", "显示", "顯示"}},
    type{{"Type", "입력", "输入", "輸入"}},
    offline{{"Offline", "오프라인", "离线", "離線"}},
    yoursNote{{"You added this file yourself. The store never changes or deletes it.", "직접 넣은 파일입니다. 스토어는 이 파일을 바꾸거나 지우지 않습니다.",
        "这是您自己添加的文件，商店不会更改或删除它。", "這是您自己加入的檔案，商店不會變更或刪除它。"}},
    changedNote{{"This file was changed after the store installed it, so the store leaves it alone.", "설치한 뒤에 내용이 바뀐 파일이라 스토어가 건드리지 않습니다.",
        "此文件在安装后被修改过，因此商店不会改动它。", "此檔案在安裝後被修改過，因此商店不會變更它。"}},
    unlistedNote{{"Installed by the store. This game is no longer in its list.", "스토어로 설치한 파일입니다. 지금은 스토어 목록에 없는 게임입니다.",
        "由商店安装。此游戏已不在商店列表中。", "由商店安裝。此遊戲已不在商店清單中。"}},
    updateNote{{"A newer reviewed version is available.", "검토를 마친 새 버전이 있습니다.", "有已审核的新版本可用。", "有已審核的新版本可用。"}},
    file{{"File", "파일", "文件", "檔案"}},
    ports{{"Ports", "이식판", "移植版", "移植版"}},
    needOriginal{{"Original game required", "원본 게임 필요", "需要原版游戏", "需要原版遊戲"}},
    needNote{{"This download is only the program. It does not run without files from your own copy of the game. The store does not provide them.",
        "이 파일은 실행 프로그램뿐입니다. 직접 가지고 있는 원본 게임의 파일이 없으면 실행되지 않으며, 스토어는 원본 파일을 제공하지 않습니다.",
        "此下载仅为程序本身。没有您自有正版游戏中的文件就无法运行，商店不提供这些文件。", "此下載僅為程式本身。沒有您自有正版遊戲中的檔案就無法執行，商店不提供這些檔案。"}},
    needFiles{{"Files", "필요한 파일", "所需文件", "所需檔案"}},
    needFolder{{"Folder", "넣을 위치", "放置位置", "放置位置"}},
    needShow{{"Required files", "필요한 원본 파일", "所需原版文件", "所需原版檔案"}},
    needThen{{"Add the original files before you play.", "플레이하기 전에 원본 파일을 넣으세요.", "游玩前请先放入原版文件。", "遊玩前請先放入原版檔案。"}},
    saveFailed{{"The setting could not be saved.", "설정을 저장하지 못했습니다.", "无法保存设置。", "無法儲存設定。"}},
    catalogBroken{{"The game database is damaged. Reinstall Peel Brew 3DS.", "게임 데이터베이스가 손상되었습니다. Peel Brew 3DS를 다시 설치하세요.",
        "游戏数据库已损坏，请重新安装 Peel Brew 3DS。", "遊戲資料庫已損壞，請重新安裝 Peel Brew 3DS。"}},
    homebrewNote{{"Games appear in Peel 3DS, not in the BananaOS menu.", "게임은 BananaOS 메뉴가 아니라 Peel 3DS에 나타납니다.",
        "游戏会出现在 Peel 3DS 中，而不是 BananaOS 菜单。", "遊戲會出現在 Peel 3DS 中，而不是 BananaOS 選單。"}},
    checkNow{{"Check now", "지금 확인", "立即检查", "立即檢查"}},
    checkOnOpen{{"Check when the store opens", "스토어를 열 때 확인", "打开商店时检查", "開啟商店時檢查"}},
    checking{{"Checking...", "확인 중...", "正在检查...", "正在檢查..."}},
    listNote{{"New games and new versions come with the list. It is read from the project page on GitHub.",
        "새 게임과 새 버전은 목록과 함께 추가됩니다. 목록은 GitHub의 프로젝트 페이지에서 받습니다.",
        "新游戏和新版本会随列表一起更新。列表来自 GitHub 上的项目页面。", "新遊戲和新版本會隨清單一起更新。清單來自 GitHub 上的專案頁面。"}},
    listCurrent{{"The game list is up to date.", "최신 게임 목록입니다.", "游戏列表已是最新。", "遊戲清單已是最新。"}},
    listUpdated{{"The game list was updated.", "게임 목록을 업데이트했습니다.", "游戏列表已更新。", "遊戲清單已更新。"}},
    listFailed{{"The game list could not be checked.", "게임 목록을 확인하지 못했습니다.", "无法检查游戏列表。", "無法檢查遊戲清單。"}},
    listFailedNote{{"The list you have keeps working. Check Wi-Fi or try again later.", "지금 있는 목록은 그대로 쓸 수 있습니다. Wi-Fi를 확인하거나 나중에 다시 시도하세요.",
        "现有列表仍可正常使用。请检查 Wi-Fi 或稍后重试。", "現有清單仍可正常使用。請檢查 Wi-Fi 或稍後重試。"}},
    newApp{{"New store version", "스토어 새 버전", "商店新版本", "商店新版本"}},
    newAppNote{{"Download the new ZIP on a PC or phone and install it like the first time:", "PC나 휴대폰에서 새 ZIP을 받아 처음 설치할 때처럼 설치하세요.",
        "请在电脑或手机上下载新的 ZIP，并按首次安装的方式安装：", "請在電腦或手機上下載新的 ZIP，並依首次安裝的方式安裝："}};

const Text grade[4] = {
    {{"Playable", "플레이 가능", "可游玩", "可遊玩"}},
    {{"Partial", "일부 문제", "部分可用", "部分可用"}},
    {{"Broken", "실행 불가", "无法运行", "無法執行"}},
    {{"Untested", "미확인", "未测试", "未測試"}}};

const char* const categoryIds[CATEGORIES] = {"arcade", "board", "card", "idle", "platformer", "puzzle", "shooter", "strategy", "adventure", "racing", "rpg"};
const Text category_[CATEGORIES] = {
    {{"Arcade", "아케이드", "街机", "街機"}}, {{"Board", "보드게임", "棋盘", "棋盤"}}, {{"Card", "카드게임", "纸牌", "紙牌"}},
    {{"Idle", "방치형", "放置", "放置"}}, {{"Platformer", "플랫폼", "平台跳跃", "平台跳躍"}}, {{"Puzzle", "퍼즐", "益智", "益智"}},
    {{"Shooter", "슈팅", "射击", "射擊"}}, {{"Strategy", "전략", "策略", "策略"}},
    {{"Adventure", "어드벤처", "冒险", "冒險"}}, {{"Racing", "레이싱", "竞速", "競速"}}, {{"RPG", "RPG", "角色扮演", "角色扮演"}}};
}

const Text& failureText(Failure f) {
    static const Text
        none{{"", "", "", ""}},
        offline{{"No internet connection. Check Wi-Fi and try again.", "인터넷에 연결할 수 없습니다. Wi-Fi를 확인하고 다시 시도하세요.", "无法连接网络，请检查 Wi-Fi 后重试。", "無法連線至網路，請檢查 Wi-Fi 後重試。"}},
        timeout{{"The server is not responding. Try again later.", "서버가 응답하지 않습니다. 잠시 뒤 다시 시도하세요.", "服务器没有响应，请稍后重试。", "伺服器沒有回應，請稍後重試。"}},
        certificate{{"The connection could not be verified. Check the device's date and time.", "안전한 연결인지 확인하지 못했습니다. 기기의 날짜와 시간을 확인하세요.",
            "无法验证连接的安全性，请检查设备的日期和时间。", "無法驗證連線的安全性，請檢查裝置的日期與時間。"}},
        server{{"The file is not available at the developer's page right now.", "지금은 개발자 배포처에서 파일을 받을 수 없습니다.", "目前无法从开发者页面获取该文件。", "目前無法從開發者頁面取得該檔案。"}},
        address{{"The download led to an address that is not approved, so it was stopped.", "승인되지 않은 주소로 연결되어 다운로드를 중단했습니다.", "下载被引导至未经批准的地址，已停止。", "下載被導向未經核准的位址，已停止。"}},
        space{{"There is not enough space on the SD card.", "SD카드 공간이 부족합니다.", "SD 卡空间不足。", "SD 卡空間不足。"}},
        gone{{"The SD card was removed.", "SD카드가 분리되었습니다.", "SD 卡已被移除。", "SD 卡已被移除。"}},
        write{{"The SD card could not be written. Check the card.", "SD카드에 저장하지 못했습니다. 카드를 확인하세요.", "无法写入 SD 卡，请检查存储卡。", "無法寫入 SD 卡，請檢查記憶卡。"}},
        taken{{"Another file already has this name. It was not changed.", "같은 이름의 다른 파일이 이미 있습니다. 그 파일은 그대로 두었습니다.", "已存在同名的其他文件，未作改动。", "已存在同名的其他檔案，未作變更。"}},
        damaged{{"The file is not the one we reviewed, so it was discarded.", "검토한 파일과 달라서 저장하지 않았습니다.", "该文件与已审核的文件不符，已丢弃。", "該檔案與已審核的檔案不符，已捨棄。"}};
    switch (f) {
    case Failure::Offline: return offline;
    case Failure::Timeout: return timeout;
    case Failure::Certificate: return certificate;
    case Failure::Server: return server;
    case Failure::Address: return address;
    case Failure::Space: return space;
    case Failure::CardGone: return gone;
    case Failure::CardWrite: return write;
    case Failure::NameTaken: return taken;
    case Failure::Damaged: return damaged;
    case Failure::None: case Failure::Cancelled: break;
    }
    return none;
}

const Text& categoryText(const std::string& id) {
    for (int i = 0; i < words::CATEGORIES; ++i) if (id == words::categoryIds[i]) return words::category_[i];
    return words::category;
}

const char* const CREDITS[] = {
    "Peel Brew 3DS " PEEL_BREW_VERSION " by NP.",
    "Data from Universal-DB by Universal-Team.",
    "Compatibility information and additional metadata are maintained by the Peel Brew 3DS project.",
    "Peel Brew 3DS is an independent project and is not affiliated with Universal-Team.",
    "Not affiliated with Nintendo. No commercial games are offered. Ports are only programs: the original game files must come from your own copy.",
    "Every game belongs to its developer and is downloaded from the developer's own release page. Its license is shown with the game.",
    "Peel Brew 3DS is free software under the MIT License. The game list is under the GNU GPL, version 3 or later.",
    "Display, input and text drawing: BananaLinux by JorreFog and the Banana contributors, MIT License.",
    "Noto Sans KR: The Noto Project Authors, SIL Open Font License 1.1.",
    "libcurl, OpenSSL, FreeType, libpng and libdrm are provided by BananaOS.",
    "Full license texts are in the licenses folder of the app.",
    nullptr};
