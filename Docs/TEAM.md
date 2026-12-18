# GPT와 함께 하는 네 명의 노트북 개발

## CP01 공동 플레이 점검

**지금 기준은 [총괄 공지 #22](https://github.com/SKYRPG8957/BBAEBIUS/issues/22)의 CP01이다.** 팀원은 같은 Windows 실행본을 플레이한다. 통합 담당자는 [중간저장본](https://github.com/SKYRPG8957/BBAEBIUS/commit/babc04997493550ace84548a1baaa529d3e317c38b9f3c125ce25816182bee96)에 각 분야 작업을 적용했다. 빌드에 사용한 게임 코드와 그 이후의 배정·문서 변경을 구분한다. CP01 게임 코드 커밋은 `b6ba518bd1ffc77e0a339656e740bdf2a97cb4b3862276a777adbed1c21e06f6`다.

### 실행하는 사람

1. [팀 릴리스 목록](https://github.com/SKYRPG8957/BBAEBIUS/releases)에서 공지와 같은 이름의 Windows ZIP을 받는다. 공지된 SHA-256과 `Get-FileHash -Algorithm SHA256 -LiteralPath .\BBAEBIUS-CP01-Win64.zip`의 결과를 비교한다.
2. 새 폴더에 ZIP 전체를 푼다. `Build.txt`에서 CP01을 확인하고 `BBAEBIUS.exe` 또는 `최고 화질.cmd`를 연다. UE 편집기는 필요 없다. 실행 파일과 데이터 폴더를 분리하지 않는다. 입력 지연이나 끊김을 보고할 때는 화질과 해상도를 함께 적는다.
3. 정상 재생·건너뛰기, 대사 중 왕의 턱과 의복, 문 통과와 결투 조작, 쓰러진 장비, 무기고의 거래와 다음 결투를 직접 본다. 화면에 나타난 문제와 기대 동작을 [한 가지씩 제보한다](https://github.com/SKYRPG8957/BBAEBIUS/issues/new?title=%5BCP01%5D%20&body=CP01%0A%0A장면%20또는%20스테이지%0A%0A조작%20순서%0A%0A실제%20증상%0A%0A기대%20동작%0A). 총괄에게 말로 전달해도 된다. 공개 이슈에 원본 자료와 개인정보를 넣지 않는다.

### 수정하는 사람

- 새 작업은 **실제 제보 한 건을 한 명이** 맡는다. 담당 이슈에 기존 제보가 있는지 확인하고 총괄 배정을 확인한다. 이전 자동 배정은 멈춘다. 기존 CP4는 원래 전용 브랜치에서 보존·제출한다. 이미 시작한 수정과 미전송 작업을 폐기하지 않는다.
- [#22](https://github.com/SKYRPG8957/BBAEBIUS/issues/22)에 게시된 정확한 커밋을 새 폴더에서 확인한다. 소스의 상위 버전이 바뀌었으면 최신 공지로 다시 확인한다.

```sh
git clone --single-branch --branch codex/arena-checkpoint-c923 https://github.com/SKYRPG8957/BBAEBIUS.git BBAEBIUS-CP01
cd BBAEBIUS-CP01
git rev-parse HEAD
git diff --exit-code b6ba518bd1ff HEAD -- Source Content Config BBAEBIUS.uproject
```

- UE 개발 환경이 있는 PC는 기준 커밋에서 `python -B Scripts/JoinArena.py --revision 공지커밋 --build --smoke --play`를 사용한다. 공지커밋을 실제 SHA 앞 12자 이상으로 바꾼다. UE 5.9와 C++ 도구, Git LFS가 필요하다. 자료 검증만 하려면 설치 후 `--verify`를 사용한다. 원본과 빌드 출력은 로컬에 둔다.
- `git switch -c codex/cp01-issue-번호`로 전용 브랜치를 만들고 이슈에 범위와 재현 절차를 기록한다. 기존 모듈과 고품질 자료를 먼저 확인한다. 담당한 코드, 회귀 테스트와 인수인계를 검토한다. 공통부가 겹치면 총괄과 분리한다. 다른 기능 브랜치를 받거나 main을 병합하지 않는다.
- 같은 장면·조작·설정에서 수정 전과 후를 대조한다. `bash Scripts/test.sh`와 관련 언리얼 검사를 실행한다. 통과·실패·실행하지 않은 항목을 나눠 적는다. 본인 브랜치만 푸시하고 커밋과 재현 결과를 이슈에 제출한다. 통합 담당자가 확인하고 다음 공통 빌드를 배포한다.
- `team/queue`와 `codex/checkpoint-queue-c923`는 기존 기록을 위한 표다. **CP01에서는 아래 예전 배정 절차를 실행하지 않는다.**

## 이전 라운드 참고 자료

아래 main 절차는 이전 예약 복구와 인계용이다. CP01에는 위의 전용 브랜치와 절차만 사용한다.

## 바로 시작하기

로컬 프로젝트에 접근하는 Codex 채팅마다 아래 지시를 한 번 보낸다. 이미 일하던 채팅은 이어서 쓴다. 새 채팅에는 각각 독립된 빈 폴더를 준다. 각 노트북에서 최대 두 채팅을 쓰면 총 여덟 곳에서 동시에 작업할 수 있다.

> https://github.com/SKYRPG8957/BBAEBIUS 최신 main의 Docs/TEAM.md를 읽고 연속 작업해. 내 진행 건만 먼저 마치고 검토 대기·완료 건은 건드리지 마. 빈 일 하나씩 예약해 구현과 테스트를 마치고 담당 세 파일만 전용 브랜치에 푸시해. 작업표 갱신과 이 전송을 허용해. 푸시 후 finish로 제출과 다음 배정을 한 번에 처리해. 구버전은 review 직후 바로 next를 실행해. 빈 일이 없거나 내가 멈추라고 할 때까지 반복해. main 병합과 비공개 자료 업로드는 금지야.

지시를 받은 채팅에서만 실행한다. 한 번에 하나씩 맡으며, 제출한 직후 같은 채팅에서 다음 일을 시작한다. 사이트를 열거나 주소를 공유한 것만으로 다른 채팅이 시작되지는 않는다. 예약된 외부 서비스나 백그라운드 실행은 필요 없다.

## 기존 폴더에서 한 번만 갱신하기

1. `git status --short --branch`, `git config --local --get arena.ticket`과 [실시간 작업표](https://github.com/SKYRPG8957/BBAEBIUS/blob/team/queue/Docs/Assignments.json)를 대조한다. 자신의 `active` 작업은 기존 브랜치에서 먼저 테스트와 제출까지 마친다. `review` 또는 `done`인 일의 구현을 반복하지 않는다. 남은 변경이나 미전송 커밋이 있으면 보존하고 확인한다.
2. 예전 스크립트에 `next`가 없거나, `Docs/Production.json`이 없는 폴더에서 빈 일이 없다고 나오거나, 작업 목록 갱신 안내가 나오면 `git fetch --no-tags origin main` 후 `git show FETCH_HEAD:Docs/TEAM.md`로 최신 안내를 읽는다. **제출한 브랜치의 HEAD가 표의 revision과 같고 작업 트리가 깨끗할 때** `git switch --no-overwrite-ignore --detach FETCH_HEAD`를 실행한다. 원래 브랜치와 설정은 유지된다. 강제 전환, 변경 폐기, 기존 브랜치에 main 병합은 하지 않는다.
3. `python Scripts/Claim.py next`를 실행한다. 최신 main 기준으로 새 브랜치를 받는다. 같은 채팅이 이미 새 작업을 받았다면 그 일을 재개한다. 연결 도구로만 작업하는 경우 아래 절차에서 자기 ID를 확인한다.
4. 예전 복제본이 없거나 Git 버전 문제로 전환하지 못하면 제출 여부를 먼저 확인한다. 남은 `active`가 없을 때만 새 전용 폴더에서 시작한다. 권한 문제가 있을 때 중복 예약하지 않는다.

## 각 노트북에서 한 번 준비할 것

- 원격 제어 창에서 연 프로그램은 원격 PC에서 실행된다. 노트북 자체를 쓰려면 원격 창을 최소화하고 **노트북에서 직접** [Windows 앱](https://learn.chatgpt.com/docs/windows/windows-app), [Git for Windows](https://git-scm.com/downloads/win), [Python](https://www.python.org/downloads/windows/) 3.11 이상을 설치한다. Git LFS 옵션도 켠다. 로그인 정보나 비밀 키는 채팅이나 저장소에 복사하지 않는다.
- 소유자가 [저장소 접근 설정](https://github.com/SKYRPG8957/BBAEBIUS/settings/access)에서 나머지 세 명의 GitHub 계정에 쓰기 권한을 부여한다. 이미 권한이 있다면 그대로 사용한다. 각자 초대를 수락하고 자기 계정으로 연결한다. ChatGPT 비즈니스 멤버십과 GitHub 쓰기 권한은 별개다.
- 두 채팅은 예를 들어 `D:\Arena\one`과 `D:\Arena\two`를 각각 로컬 프로젝트로 연다. 원격 데스크톱의 진행 중인 폴더, OneDrive 동기화 폴더, 같은 복제본의 두 창은 공유하지 않는다. 각 세션에서 `git rev-parse --show-toplevel`을 확인한다.
- C++17 테스트는 컴파일러가 필요하다. Windows는 Visual Studio의 C++ 데스크톱 개발 도구, UE 편집은 UE 5.9와 게임 개발용 C++ 구성 요소까지 설치한다. 에셋 없이도 소스와 독립 검사를 진행할 수 있다. 패키징은 자료가 준비된 PC로 모아도 된다.
- [OpenAI 계정 안내](https://help.openai.com/en/articles/10471989-openai-account-sharing-policy)에 따라 각자 자기 계정을 사용한다. 온라인 작업 번호는 기능별 이름이다. AA1 같은 두 글자 번호도 있다. 한 사람이 여러 일을 순서대로 맡을 수 있다. 유료 시트 구매를 요청하거나 계정을 공유하지 않는다.

## GPT가 하는 순서

1. 새 채팅이면 `git clone --single-branch --branch main https://github.com/SKYRPG8957/BBAEBIUS.git .`로 빈 전용 폴더에 복제한다. 이미 전용 복제본이 있으면 그 폴더를 계속 쓴다. `git status --short --branch`로 변경과 브랜치를 확인한다. 진행 중인 일을 버리지 않는다.
2. `python Scripts/Claim.py status`는 조회만 한다. 팀 배정 요청과 전송 권한이 있으면 `python Scripts/Claim.py start`를 실행한다. Windows에서 필요하면 `py -3`으로 실행한다. `start`와 `next`는 같은 규칙을 쓴다. 이미 진행 중인 자기 일이 있으면 그대로 재개하고, 없으면 최신 main에서 우선순위가 가장 높은 빈 일 하나를 예약한다.
3. 실시간 표에서 자기 ID와 브랜치를 확인하고 바로 구현한다. [전투와 연출](Jobs.json)의 jobs, backlog, [모델 제작](Workshop.json)의 workshop, [동작과 현장 제작](Production.json)의 production 순서로 배정한다. Q1부터는 공통 제작 방식과 검사 기준까지 읽고 원본 자료와 출처, 실측 치수, 부착점과 실제 삼각형 수를 설명한다. 번호는 고정 좌석이 아니다. 기능별 C++17 모듈과 독립 테스트, 연결 설명까지 출력된 세 경로가 담당 범위다. 통합 담당자가 나중에 공통 파일을 연결한다. 다른 작업이 포함된 브랜치를 새 작업의 기점으로 사용하지 않는다.
4. 독립 테스트를 직접 컴파일하고 실행한다. 예를 들어 첫 작업은 저장소 루트에서 `c++ -std=c++17 -Wall -Wextra -Werror Tests/read_opponent.cpp -o Saved/read_opponent`로 컴파일하고 실행한다. `Saved`가 없으면 먼저 만든다. MSVC 개발자 터미널에서는 `cl /std:c++17 /EHsc /utf-8 /W4 Tests\read_opponent.cpp /Fo:Saved\ /Fe:Saved\read_opponent.exe`를 쓸 수 있다. 다른 작업은 파일명을 바꾼다. UE를 실행하지 않았다면 그 점을 명시한다.
5. 인수인계에 API, 단위, 호출 순서, 기존 코드에 넣을 위치, 검증 결과와 한계를 적는다. `git add --` 뒤에 자기 세 경로만 넣고 `git diff --cached --check`와 실제 diff를 검토한다. 개인 자료와 원본 데이터가 없는지 확인한다. 기능 전송이 허용된 경우 해당 브랜치에만 커밋하고 `git push -u origin HEAD`로 전송한다. git 사용자 정보는 본인의 GitHub 비공개 이메일 설정을 따른다. 전송하지 않았다면 작업을 로컬에 보존하고 알려 준다.
6. **연속 작업이면 전송 성공 직후 `python Scripts/Claim.py finish`를 실행하고 새로 받은 일로 3번부터 반복한다.** `finish`는 원격 커밋과 담당 세 경로를 확인한 뒤 검토 요청과 다음 빈 일 예약을 차례로 처리한다. 두 요청 사이에 끊기면 같은 폴더에서 `next`로 복구한다. 제출 후 새 일을 받은 상태에서 `finish`를 다시 누르면 변경 없는 새 일은 그대로 남는다. 구버전은 `python Scripts/Claim.py review` 직후 `python Scripts/Claim.py next`로 진행한다. 한 건만 맡았으면 푸시 후 `review`만 실행한다. 이전 브랜치를 더 고치거나 검토자를 기다리지 않는다. 빈 일이 없거나 사용자가 중단하면 브랜치, 커밋, 테스트, 남은 한계를 보고한다. 권한 또는 충돌로 진행할 수 없으면 작업 상태와 원인을 명시한다. 사용자가 특정 한 건만 요청한 경우 해당 범위를 지킨다.
7. 사용하지 않은 자리를 돌려줄 때는 소유한 폴더에서 `python Scripts/Claim.py release`를 사용한다. 수정이나 커밋이 남은 작업은 반환할 수 없다. 완료된 일을 자동으로 재배정하지 않는다.

## 예약 방식과 실패 시 처리

**실시간 작업표는 [team/queue의 Assignments.json](https://github.com/SKYRPG8957/BBAEBIUS/blob/team/queue/Docs/Assignments.json) 한 곳**이다. main 파일은 초기 형식이다. 게임에 병합하지 않는다. 예약에는 공개 임의 ID, 작업 상태, 기준 커밋과 브랜치명만 저장한다. 개인 경로와 계정 토큰은 기록하지 않는다. 예약 ID는 소유권 검증용 비밀번호가 아니다. 쓰기 권한이 있는 팀원을 신뢰하는 구조다.

`Claim.py`는 읽어 온 커밋을 부모로 작업표만 새로 커밋하고 일반 fast-forward push를 시도한다. 누군가 먼저 등록하면 새 상태를 읽고 다음 빈 일을 선택한다. 확인 전에는 코드를 수정하지 않는다. 통신 오류가 나면 같은 폴더에서 다시 실행한다. 로컬 `arena.pending`을 먼저 조회하므로 이미 배정된 일을 복구할 수 있다. 배정 ID는 매 작업마다 바뀐다. 검토 대기와 완료도 예약된 상태다. 최신 목록이 모두 배정되면 다른 팀의 일을 가져오지 않는다. 새 푸시 권한이 없는 경우 공유 작업으로 등록했다고 보고하지 않는다.

### Git 자격 증명은 없고 GitHub 연결 도구가 있는 GPT

1. GitHub 도구로 저장소 쓰기 권한, 최신 main의 커밋과 `Docs/Jobs.json`, `Docs/Workshop.json`, `Docs/Production.json`, **team/queue**의 `Docs/Assignments.json`을 읽는다. 라운드가 일치하는지 확인한다. 초기 여덟 건은 `jobs`와 `claims`, 후속 24건은 `backlog`와 `backlog`, 모델 제작 16건은 `workshop`과 `workshop`, 그 다음 작업은 `production`과 `production`이 대응한다. 추가 항목은 최신 main의 JSON 데이터에서 읽는다. 표의 키와 다른 모든 행을 보존한다.
2. 현재 세션의 예약 요청이 중간에 끊겼다면 `git config --local --get arena.pending` 또는 세션에 기록한 ID부터 찾는다. `active`인 자기 일이 있으면 재개하고 `review`나 `done`만 있으면 다음 일로 넘어간다. 이전 예약 결과가 불명확한 상태에서 다른 ID를 생성하지 않는다.
3. 새 일은 `python -c "import secrets; print(secrets.token_hex(12))"`로 새 24자리 소문자 ID를 만들고 이 요청 동안 유지한다. 가능하면 로컬 `git config --local arena.pending 새ID`로 먼저 기록한다. jobs, backlog, workshop, production 순으로 첫 빈 키를 찾아 대응하는 작업표 사전에 하나만 추가한다. 해당 사전이 없으면 만든다. 예시는 `{"ticket":"24자리ID","state":"active","branch":"work/e1/arena-01-ID앞10자리","base":"최신 main의 전체 커밋 SHA"}`다. e1 대신 배정된 번호를 소문자로 쓴다.
4. GitHub 파일 갱신 도구에서 `team/queue`와 읽어 온 **파일 SHA**를 명시한다. 충돌하면 재조회하고 내 ID가 있는지 먼저 확인한다. 다른 요청이 선점했을 때만 빈 작업을 다시 고른다. 재조회한 내 ID, 상태, 브랜치가 맞을 때만 편집한다.
5. 복제본이 있으면 `python Scripts/Claim.py bind --ticket 24자리ID`로 연결한다. GitHub 도구만 있으면 기준 커밋에서 확인된 브랜치를 만들고 담당 파일만 그곳에 작성한다. 커밋과 실제 반영된 세 경로를 검토하고 같은 파일 SHA 검사로 자기 행만 `review`로 바꾸며 `revision`에 반영된 커밋 전체 SHA를 기록한다. 테스트 실행 환경이 없다면 그 한계를 명시한다.
6. 연속 작업이면 방금 제출한 브랜치를 유지하고 바로 1번부터 새 일로 반복한다. 제출한 기능 브랜치의 커밋을 재사용하지 않는다. 인증 오류가 있는 Git push를 매번 반복할 필요는 없다.

## 통합과 오프라인 개발

- 통합 담당 GPT는 별도 요청을 받으면 표에서 review 상태인 브랜치를 확인한다. 실제 커밋이 revision과 같은지, 변경 경로가 세 파일인지, 시뮬레이션과 언리얼 회귀가 없는지 검증한다. 메인에 연결할 때 통합 브랜치에서 호출부를 작성한다. 별도 허가가 있어야 main으로 병합한다. 통합한 일은 표에서 done으로 남긴다.
- 오프라인이 예상되면 먼저 온라인에서 배정받고 출발한다. 같은 노트북의 경로 충돌은 `python Scripts/Team.py check D:\Arena\one D:\Arena\two`로 검사한다. 인수인계는 깨끗한 작업 폴더에서 `python Scripts/Team.py handoff D:\Transfer\job.bundle`을 실행한다. 수신자는 배정된 별도 복제본에서 `python Scripts/Team.py inspect D:\Transfer\job.bundle`로 비교한다. 자동 병합은 없다. [Git bundle 공식 문서](https://git-scm.com/docs/git-bundle)
- 완전히 오프라인에서 수동 분담으로 시작해야 할 때만 검증한 같은 버전의 팀 시작 묶음에서 `Start.cmd`를 실행한다. 서로 다른 A, B, C, D를 합의해 고른다. 수동 폴더는 온라인 작업표에 자동 등록되지 않는다. 한 라운드에서 수동과 온라인 배정을 섞지 않는다.
- 언리얼용 개발 자료를 각자 받을 권한이 있으면 팀 전용 개발 ZIP을 세션 바깥에 풀고 `python Scripts/Team.py assets D:\Kit\BBAEBIUS`를 실행한다. 각자 독립 사본과 SHA-256을 확인한다. 생성물과 원본은 공개 저장소에 넣지 않는다. 맵과 블루프린트는 [에디터의 체크아웃과 잠금](https://dev.epicgames.com/documentation/unreal-engine/using-source-control-in-the-unreal-editor?lang=en-US)을 지원하는 공급자에서 잠근다. 오프라인에서는 미리 한 사람에게 맡긴다.
