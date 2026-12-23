<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: 모든 게임 기록을 하나의 프로필에. 탈옥하거나 CFW를 설치한 PS5, PS3, Switch 콘솔부터 PlayStation, Steam, Xbox, Nintendo 공식 계정까지" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <a href="README.de.md" lang="de">Deutsch</a> ·
  <a href="README.it.md" lang="it">Italiano</a> ·
  <a href="README.nl.md" lang="nl">Nederlands</a> ·
  <a href="README.pt.md" lang="pt">Português (Portugal)</a> ·
  <b>한국어</b> ·
  <a href="README.zh-Hant.md" lang="zh-Hant">繁體中文</a> ·
  <a href="README.zh-Hans.md" lang="zh-Hans">简体中文</a> ·
  <a href="README.fi.md" lang="fi">Suomi</a> ·
  <a href="README.sv.md" lang="sv">Svenska</a> ·
  <a href="README.da.md" lang="da">Dansk</a> ·
  <a href="README.nb.md" lang="nb">Norsk</a> ·
  <a href="README.pl.md" lang="pl">Polski</a> ·
  <a href="README.pt-BR.md" lang="pt-BR">Português (Brasil)</a> ·
  <a href="README.tr.md" lang="tr">Türkçe</a> ·
  <a href="README.cs.md" lang="cs">Čeština</a> ·
  <a href="README.hu.md" lang="hu">Magyar</a> ·
  <a href="README.el.md" lang="el">Ελληνικά</a> ·
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="최신 릴리스" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="HEN 또는 CFW를 쓰는 PS3" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT 라이선스" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

PS3HEN 또는 커스텀 펌웨어(CFW)를 쓰는 PS3용 오픈 소스 홈브류 플레이 시간 트래커입니다. 플레이 시간, 플레이 기록, 누적 플레이 시간, 트로피를 기록해 [gowithme.club](https://gowithme.club) 프로필에 동기화합니다. PSN 계정은 필요 없습니다. 설치 패키지 하나로 설치하고 QR 코드로 콘솔을 연결합니다.

**필요 사항:** CFW, 또는 HFW와 PS3HEN을 쓰고 webMAN이 설치된 PS3, 무료 gowithme.club 계정.<br>
**테스트 환경:** PS3HEN 3.0.3–3.6.0을 적용한 4.86–4.93 HFW, Cobra 8.2–8.5를 적용한 CFW.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="PS3 게임이 표시된 gowithme.club 프로필: 총 플레이 시간 128시간과 게임별 플레이 시간" width="100%">
</p>

## 기능

- 디스크, HDD, PSN 게임을 플레이할 때마다 시작 시각, 종료 시각, 플레이 시간을 기록합니다.
- 트로피를 PSN 없이 콘솔의 사용자 프로필에서 읽어 옵니다.
- 프로필에 실시간으로 “플레이 중” 상태가 표시되고, XMB에는 플레이한 시간이 표시됩니다.
- 보낼 기록은 HDD에 보관되므로 오프라인이 되거나 전원이 꺼져도 사라지지 않습니다. 게임 도중 콘솔 전원을 꺼서 끊긴 플레이도 기록됩니다.
- 콘솔과 함께 시작되어 백그라운드에서 실행됩니다.
- 알림과 설치 프로그램은 콘솔 언어에 맞춰 19개 언어로 표시됩니다.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="같은 프로필의 PS3 통계: 플레이 시간, 게임 수, 트로피와 플래티넘 트로피, 활동 캘린더, 최고 기록, 월별 플레이 시간" width="100%">
</p>

## 설치

1. [최신 릴리스](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)에서 `gowithme.club_v<version>.pkg`를 다운로드하고, USB 메모리의 루트나 `/dev_hdd0/packages`에서 게임 카테고리의 **Package Manager**로 설치하세요.
2. 네트워크 카테고리에서 **gowithme.club**을 열고 **이 PS3 연결하기**를 선택하세요. 설치 프로그램이 플러그인을 설치하고 6자리 코드와 QR 코드를 보여 줍니다.
3. 스마트폰으로 QR 코드를 스캔하거나 [gowithme.club/ps3](https://gowithme.club/ps3)에서 코드를 입력하세요. Google, Telegram, Discord 중 하나로 로그인하면 됩니다. 처음 로그인하면 새 계정이 만들어집니다. 플러그인은 재부팅 없이 바로 실행됩니다.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="콘솔의 설치 프로그램: “Link this console”, 6자리 코드, QR 코드" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="연결 후의 설치 프로그램: “Console linked”와 프로필 QR 코드" width="49%">
</p>

FTP도, 직접 작성할 설정 파일도 필요 없습니다. 업데이트하려면 **gowithme.club**을 열고 새 버전이 있다고 표시되면 **업데이트**를 선택하세요. 재부팅할 필요는 없습니다. 1.3.0 이전 버전은 수동으로 업데이트해야 합니다. 새 `gowithme.club_v<version>.pkg`를 기존 버전 위에 설치하고 여세요. 설정과 아직 보내지 않은 플레이 기록은 그대로 유지됩니다. 더 많은 도움말: [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)(영어).

## 자주 묻는 질문

**HEN이나 CFW를 쓰는 PS3에서 플레이 시간을 기록하려면 어떻게 하나요?**
`gowithme.club_v<version>.pkg`를 설치해 열고, 화면에 표시된 코드로 콘솔을 연결하세요. 그러면 플레이 기록, 플레이 시간, 트로피가 프로필에 표시됩니다.

**PSN 계정이 필요한가요?**
아니요. 트로피는 콘솔의 사용자 프로필에서 읽어 옵니다.

**트로피가 PSN에 동기화되나요?**
아니요. 콘솔의 사용자 프로필에서 트로피를 읽어 PSN이 아닌 gowithme.club으로 보냅니다.

**PS3HEN에서도 작동하나요?**
네. 4.86–4.93 HFW와 PS3HEN 3.0.3–3.6.0에서 테스트했습니다. CFW에서도 똑같이 작동합니다.

**자동으로 실행되나요?**
네. 콘솔을 연결하면 webMAN이 부팅할 때 실행하는 `/dev_hdd0/autoexec.bat`에 플러그인이 추가됩니다. 이 파일의 다른 줄은 그대로 남습니다. HEN에서는 HEN을 활성화하면 플러그인이 실행됩니다.

**제대로 설치됐나요? 실행 중인가요?**
네트워크 카테고리에서 **gowithme.club**을 다시 열어 보세요. 플러그인이 실행 중인지, 콘솔이 연결됐는지 알려 줍니다.

**PS3 한 대를 여러 명이 씁니다. 문제가 되나요?**
아니요. 콘솔 사용자마다 따로 연결되고 각자의 통계가 쌓입니다. 해당 사용자로 **gowithme.club**을 열고 [gowithme.club/ps3](https://gowithme.club/ps3)에서 그 코드를 입력하세요.

**오프라인에서도 작동하나요?**
네. 기록은 HDD에 보관되었다가 콘솔이 온라인이 되면 전송됩니다.

**설치하기 전의 플레이 시간도 집계되나요?**
아니요. PS3는 플레이 시간 기록을 남기지 않으므로, 플러그인이 실행 중일 때 플레이한 게임만 집계됩니다.

**무엇을 전송하나요?**
게임의 타이틀 ID와 이름, 각 플레이의 시작·종료 시각과 플레이 시간, 획득한 트로피와 획득 시각, 콘솔 사용자 이름, 펌웨어·HEN·Cobra 버전, 플러그인 버전, 콘솔 이름, 그리고 PSID의 해시인 익명 콘솔 식별자입니다. PSID 자체는 전송하지 않으며, IDPS는 읽지 않습니다. 콘솔을 연결하기 전에는 코드 요청 외에 아무것도 전송하지 않습니다.

**어떻게 삭제하나요?**
**gowithme.club**을 열고 R1을 눌러 ‘설정’으로 이동한 다음, **트래커 삭제**를 선택하세요. `autoexec.bat`에서 플러그인 줄만 지워지고 나머지는 그대로 남습니다. 콘솔 연결은 gowithme.club 설정에서 해제할 수 있습니다. 재부팅 후 XMB가 시작되지 않으면 [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)(영어)를 참고하세요.

## 소스에서 빌드

플러그인과 설치 프로그램 모두 Sony의 Cell SDK 4.75로 빌드합니다. 오픈 소스 툴체인인 PSL1GHT로는 PRX를 빌드할 수 없기 때문입니다. SDK는 독점 소프트웨어이므로 포함되어 있지 않습니다.

```bash
make test-host       # 호스트 테스트, 콘솔 불필요
make vm              # sdk/cell의 Cell SDK가 들어간 x86_64 VM
make signing-tools   # 소스에서 빌드한 scetool
make sprx            # 플러그인
make pkg             # 플러그인이 포함된 설치 프로그램
```

## 다른 플랫폼

- **탈옥·CFW 콘솔:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **공식 계정:** PlayStation · Steam · Xbox · Nintendo · Discord ([gowithme.club](https://gowithme.club)에서 연결)

## 지원

[Telegram 지원](https://t.me/gowithme_club_support) · [GitHub 이슈](https://github.com/gowithme-club/ps3-playtime-tracker/issues) · 풀 리퀘스트도 환영합니다.

## 라이선스

[MIT](../../LICENSE).

비공식 홈브류이며 Sony Interactive Entertainment와 제휴하거나 그 승인을 받지 않았습니다. PlayStation 및 PS3는 각 소유자의 상표입니다.
