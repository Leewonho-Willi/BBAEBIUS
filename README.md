# BBAEBIUS | 배민우의 콜로세움

**모래가 날리는 원형 경기장에서 검투사 배민우로 살아남는 3인칭 1대1 액션 게임.** Unreal Engine 5.6으로 만드는 5인 팀 프로젝트다.

상대가 방패를 높이 들면 다리를 노린다. 방패를 든 팔을 잃으면 더는 막을 수 없다. 가슴을 깊게 찔렸다면 숨이 다하기 전에 승부를 끝내야 한다. 마지막 일격에 모래가 튀고 관중이 일어선다. 다음 문이 열리기 전, 민우는 더 강한 장비 하나를 고른다.

**한 판의 흐름**　입장 → NPC 한 명과 결투 → 상대 사망 → 장비 3개 중 1개 선택 → 더 강한 상대와 결투. 민우가 쓰러지면 첫 경기부터 다시 시작한다.

[사실적 그래픽과 부상별 물리·동작 기준](Docs/REALISM.md) · [코딩 에이전트 공통 지침](AGENTS.md) · [main 커밋 목록](https://github.com/SKYRPG8957/BBAEBIUS/commits/main/)

## 먼저 한 판 해 보기

**[PC 브라우저용 시제품 다운로드](https://github.com/SKYRPG8957/BBAEBIUS/raw/refs/heads/main/Play/BBAEBIUS.html)** · 파일을 저장한 뒤 Chrome 또는 Edge에서 열고 Enter를 누른다. WebGL 2가 필요하다. 별도의 서버나 온라인 로그인은 필요 없다. GitHub 코드 화면에서 열었다면 Download raw file을 사용한다.

| 조작 | 행동 |
| --- | --- |
| W A S D | 자동으로 상대를 바라보며 앞뒤와 옆으로 이동 |
| 좌클릭 또는 J / 우클릭 또는 K | 베기 / 찌르기. 누르는 시간에 따라 힘이 증가하며 최대 충전 시 자동 공격 |
| Q | 가슴 → 방패 팔 → 다리 → 머리 순서로 목표 변경 |
| Space / Shift / E | 방어 / 방향 회피 / 방패로 밀기 |
| 1 / 2 / 3 | 승리 후 검 강화 / 흉갑 강화 / 체력 장비 선택 |
| R / P | 패배 후 재시작 / 브라우저에서 일시 정지 |

붉은색은 HP, 금색은 가드, 하늘색은 호흡이다. 가까이 붙어 Q로 팔을 고른 뒤 강한 베기를 반복하거나 가슴에 모은 찌르기를 시도해 본다. 방어와 회피로 빈틈을 만든다.

## 팀원이 처음 들어왔을 때

1. [게임 기획서](GAME_DESIGN.md)로 전투 규칙과 우리가 목표로 하는 화면을 확인한다.
2. 각자 GitHub 초대를 수락하고 ChatGPT에서 GitHub를 연결한다. Codex Cloud에서 이 저장소의 최신 main을 선택해 새 작업을 연다. 기존 채팅이나 다른 사람의 미커밋 파일은 자동 공유되지 않는다.
3. 아래 문장에서 대괄호 안만 바꿔 맡길 작업을 설명한다. [AGENTS.md](AGENTS.md)는 저장소를 읽는 코딩 에이전트의 공통 지침이다.

> README.md, GAME_DESIGN.md, AGENTS.md와 현재 코드를 먼저 확인해. 이번 작업은 [예시: 방패가 깨질 때 금속음과 짧은 반동 추가]야. 겹치는 파일과 검증 방법을 확인하고, 한 가지 기능만 구현해서 테스트한 뒤 변경점과 미검증 사항을 PR에 적어 줘.

## 역할을 나눌 때

| 분야 | 예시 작업 |
| --- | --- |
| 전투 | 공격 판정, 가드, 회피, 적 AI |
| 부상 | 상처 누적, 호흡, 출혈, 자세와 행동 제한 |
| 캐릭터 | 배민우와 상대의 모델, 장비, 모션 |
| 경기장 | 석조 아치, 관중, 모래, 조명과 음향 |
| 진행과 UI | 장비 보상, 스테이지 난이도, HUD와 테스트 |

한 명씩 고정할 필요는 없다. 같은 파일을 편집하기 전 이슈나 팀 채팅에서 담당자를 정한다. [Git과 에셋 관리](Docs/GIT.md) 참고.

## 현재 구현과 한계

- UE 5.6 C++ 프로젝트와 브라우저용 WebAssembly가 [전투 코드](Source/BBAEBIUS/Duel.h)와 [3D 모델·동작](Source/BBAEBIUS/Scene.h)을 공유한다. 브라우저판은 WebGL 2 렌더러로 실행되며 UE 패키지와 구분된다.
- NPC와의 결투, 목표 부위·강도·장비에 따른 상처 누적, 방패 팔 절단과 출혈·체온 저하, 호흡 고갈, 한 발로 버티다 넘어지는 상태, 머리 절단 후 무릎 꺾임, 장비 선택과 난이도 상승을 구현했다. 체온은 0~100 게임 게이지다.
- 현재는 절차적 메시와 단순화된 모션, 입자, 합성 소리를 쓴다. 절단 부위는 사라지는 방식이다. 분리 파츠의 독립 물리, 양쪽 팔다리 각각의 판정, 실제 무기 스윕, 실사 모델과 고급 PBR, 모션 캡처, Niagara, 녹음된 관중 음성은 후속 작업이다. UE 빌드·플레이는 아직 검증되지 않았다.

## Unreal Editor에서 실행

1. Windows에 Git LFS를 포함한 최신 Git, Epic Games Launcher의 **Unreal Engine 5.6**, Visual Studio 2022의 **C++를 사용한 게임 개발** 워크로드, MSVC v143과 Windows SDK를 준비한다.
2. [Git 초기 설정](Docs/GIT.md)을 마치고 BBAEBIUS.uproject를 우클릭해 Visual Studio 프로젝트 파일을 생성한다. 솔루션에서 Development Editor / Win64로 BBAEBIUS를 빌드한다.
3. BBAEBIUS.uproject를 열고 셰이더 컴파일을 기다린다. PythonScriptPlugin이 첫 실행 때 Content/Python/init_unreal.py로 정점 색상 재질을 생성한다. 생성되지 않으면 에디터의 Python 스크립트 실행 메뉴에서 해당 파일을 실행한다.
4. 빈 Entry 맵에서 **Play**를 누른다. ArenaMode가 경기장과 HUD를 런타임에 생성한다. 에디터 뷰포트에 초점을 주고 조작한다.

## Codex Cloud에서 검증

- 최초 한 번 저장소 루트에서 `bash Scripts/cloud.sh`로 Git LFS와 테스트, Zig 설치를 진행한다. 이후 `bash Scripts/test.sh`로 검사한다. Git LFS와 C++17 컴파일러가 필요하다. 부상 규칙 21행, 30·60·120fps 시뮬레이션, 재도전, AI, 메시 유효성을 검사한다.
- 브라우저판의 원본은 Preview와 공통 C++ 코드다. Zig 0.13.0과 Python 3이 있는 환경에서 `bash Scripts/web.sh`로 HTML을 재생성한다. 이미 받은 HTML은 설치 없이 실행할 수 있다.
- 제공된 injuries.zip에서 창작 수치만 Balance.inl로 변환했다. 원본을 가진 팀원은 `python3 Scripts/injuries.py /경로/injuries.zip`으로 다시 생성할 수 있다. 일반 빌드에는 ZIP이 필요 없다.
