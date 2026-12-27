# 진동 실험실

[English](../README.md) · [Português (Brasil)](README.pt-BR.md) · [Português (Portugal)](README.pt-PT.md) · [Español (España)](README.es-ES.md) · [Español (México)](README.es-MX.md) · [Français](README.fr-FR.md) · [Deutsch](README.de-DE.md) · [Italiano](README.it-IT.md) · [Polski](README.pl-PL.md) · [Русский](README.ru-RU.md) · **한국어** · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

모드의 진동 코드와 슬라이더가 있는 창으로, 패드를 손에 들고 효과를 다듬습니다. 게임은 필요 없습니다.

`tools\vibration-lab\build.bat`를 실행하세요. `build\vibration-lab\VibrationLab.exe`를 빌드해서 엽니다. `no-run`을 붙이면 빌드만 합니다. 모드와 같은 컴파일러가 필요합니다.

- Effect에서 모드의 효과 하나를 고르거나, 바꿔서 새 효과를 만듭니다.
- 스페이스 키나 패드의 X / A 버튼으로 재생합니다.
- 효과는 여러 부분의 목록입니다. 각 부분에는 좌우별 시작 세기와 끝 세기, 길이, 시작 전 대기 시간, 트레몰로가 있습니다. 왼쪽은 무거운 모터, 오른쪽은 가벼운 모터입니다.
- Gain과 Minimum은 실험실이 열려 있는 동안 한 종류의 패드(Xbox 또는 Sony)가 모든 효과를 표현하는 방식을 조절합니다. 복사되는 줄에는 포함되지 않습니다.
- 아래쪽 줄은 `src/shared/rumble.cpp`에 적는 형태의 효과입니다. 그곳에 복사하면 모드가 사용합니다.
