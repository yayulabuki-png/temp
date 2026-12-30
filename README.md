# Cliff Drive

Windows 10/11용 오리지널 레이싱 게임입니다.

1987년 *Test Drive*의 분위기를 참고하여 새로 만든 **완전히 독창적인** 작품이며, 원작과는 무관합니다.

## 빌드 (GitHub Actions / 로컬)

### GitHub Actions (Hosted Runner)
- `windows-latest` 러너에서 자동 빌드됩니다.
- Actions 탭에서 워크플로를 실행하거나, push 시 자동 실행됩니다.
- 빌드 결과물(`CliffDrive.exe`)은 Artifacts에서 다운로드할 수 있습니다.

### 로컬 (Windows)
1. `CliffDrive` 폴더의 `build.bat`을 더블클릭합니다.
2. Windows 기본 .NET Framework 컴파일러(`csc.exe`)로 빌드됩니다.
3. `CliffDrive.exe`가 생성됩니다.

> Visual Studio나 추가 SDK 설치가 필요 없습니다.

## 조작법

| 키 | 동작 |
|------|------|
| ↑ / W | 가속 |
| ↓ / S | 브레이크 |
| ← → / A D | 핸들 |
| A / Z | 변속 (수동 모드) |
| H | 경적 |
| V | 시점 전환 (운전석 ↔ 외부) |
| 마우스 드래그 | 외부 시점 회전 |
| Esc | 메뉴 |
| - / + | 효과음 크기 조절 |

## 목표

8km 앞 주유소까지 도달하세요.  
왼쪽은 암벽, 오른쪽은 절벽입니다.

## 라이선스 / 고지

이 프로젝트는 오리지널 작품입니다.  
1987년 Accolade의 *Test Drive*와는 무관하며, 해당 게임의 자산·코드를 사용하지 않습니다.
