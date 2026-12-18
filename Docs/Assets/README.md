# 빼비우스 · 곰과 사자, 무기고와 경기장

## UE 5.9 동물 에셋

![회색곰과 수사자 보행 포즈를 Blender에서 렌더한 이미지](Beasts.png)

[언리얼 에셋 20개](../../Content/BBAEBIUS/Beasts) · [적용 방법](../../Assets/Beasts/UE59.md) · [Blender 및 FBX](../../Assets/Beasts) · [출처·동작 설정](../../Assets/Beasts/SOURCE.md) · [임포트 검사 기록](../../Assets/Beasts/BeastsImport.json) · [SHA-256](SHA256SUMS)

회색곰과 수사자 각각에 스켈레탈 메시, 스켈레톤, 기본 물리 에셋, 재질, 텍스처 3종, 대기·보행·앞발 공격 동작이 있습니다. 동물 AI와 출현 이벤트, 타격 판정은 게임 담당자가 연결해야 합니다. 이 브랜치는 공통 코드나 맵을 변경하지 않습니다.

### 통합 담당자가 동물만 가져오는 방법

Git LFS를 설치하고 별도 작업 폴더에서 진행합니다. 워크트리의 기존 변경을 덮어쓰지 않도록 같은 이름의 폴더가 있는지 먼저 확인합니다.

~~~sh
git fetch origin refs/heads/handoff/arena-01-assets:refs/remotes/origin/handoff/arena-01-assets
git lfs fetch --include="Content/BBAEBIUS/Beasts/**" origin origin/handoff/arena-01-assets
git restore --source=origin/handoff/arena-01-assets --worktree -- Content/BBAEBIUS/Beasts
git lfs checkout "Content/BBAEBIUS/Beasts/**"
~~~

UE 5.9에서 두 종을 임포트하고 동작 6종, 뼈대 축, 머리 위치, 재질 연결을 검사했습니다. 사자 초기 바인드 포즈 경고는 임포터가 자동 보정했습니다. 실제 경기장 플레이 검증은 남아 있습니다. 원본 편집 시에는 Git LFS로 Assets/Beasts 폴더까지 받으세요.

## 갑옷과 경기장 교체 후보

[온라인 3D 뷰어용 HTML](Armory.html)을 내려받아 브라우저로 열거나 아래 원본 링크를 이용하세요. 모델은 아래 제작자가 배포합니다. 이 목록에는 실제 교체 에셋 파일이 포함되지 않습니다.

| 후보 | 제작자 | 삼각형 | 적용 검토 |
|---|---|---:|---|
| [검투사 투구](https://sketchfab.com/3d-models/gladiator-helmet-6e5ede2ebea147bd82ffeafaf96cf6a2) | Sylvain Delandre | 11,674 | 결투 상대에게 먼저 씌워 보면 좋습니다. 고개를 숙이고 방패를 들 때 눈가와 챙이 겹치는지 확인합니다. 주인공은 바가지 머리와 얼굴이 잘 보이는 쪽을 권합니다. |
| [장교 흉갑](https://sketchfab.com/3d-models/roman-officer-body-armour-f643a3129a9f4b15b9e5abe220020af7) | Andy Woodhead | 37,151 | 마지막 상대나 의장병에게 어울립니다. 가슴과 어깨를 분리하고 몸을 비틀었을 때 옆구리가 드러나는지 살펴봅니다. 제작자 설명에 있는 장식 원작자 표기도 확인하세요. |
| [스쿠툼](https://sketchfab.com/3d-models/roman-scutum-shield-67237030da164b5aa5d47da5aabe3704) | Stachwel | 1,546 | 기존 원형 방패의 지름은 약 70cm입니다. 사각 대형 방패를 쓸 경우 시야와 팔의 위치, 하단 방어 범위를 함께 조정해야 합니다. 중장비 상대 한 명에게 먼저 시험할 만합니다. |
| [글라디우스](https://sketchfab.com/3d-models/gladius-5e5b82ccfb3040448f0817b63da20acf) | luacha2000 | 1,136 | 2K 재질을 쓴 가벼운 단검 후보입니다. 손잡이를 오른손에 맞춘 뒤 찌르기의 실제 끝과 피해 판정 거리를 비교합니다. |
| [글라디우스 대안](https://sketchfab.com/3d-models/roman-gladius-eefb7cad11ac4a988ca855cb34caafd2) | Yanez Designs | 8,052 | 앞의 단검과 손잡이, 폼멜, 칼날을 비교하세요. 근접 장면에서도 차이가 작으면 더 가벼운 단검을 고르는 편이 좋습니다. |
| [청동 화로](https://sketchfab.com/3d-models/ancient-roman-bronze-brazier-fa194c993d99411d8b211b0df5a4bf8c) | ARTcheo3D | 4,760 | 서문에 들어서자마자 양옆에서 보이는 소품입니다. 사자 발 모양의 받침과 청동 그릇이 특징입니다. 불꽃과 조명은 기존 것을 유지하고 받침만 교체해 볼 수 있습니다. |
| [검투사 전신](https://sketchfab.com/3d-models/gladiator-rigged-for-ue45-6d87963667a344e2859c96081d570254) | Andy Woodhead | 116,768 | UE4·5용으로 리깅된 고밀도 모델입니다. 가까운 상대 한 명의 후보로 두고 기존 몸동작, 장비 분리, 피격 표현이 유지되는지 확인합니다. 관중 대량 배치에는 권하지 않습니다. |

표의 모델은 확인 당시 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.ko)이었습니다. 도입 시 원본 페이지에서 재확인하고 저자, 출처, 라이선스, 수정 내역과 추가 기여자를 기록합니다.

- [Medieval Blocks 02](https://polyhaven.com/a/medieval_blocks_02)와 [Sand 01](https://polyhaven.com/a/sand_01) · [Poly Haven CC0](https://polyhaven.com/license). 서문의 사암 벽과 다져진 모래에 적합합니다. 동적 발자국과 겹치지 않게 모래는 가장자리부터 비교합니다.
- [Gladiator Arena Roman Environment Kit](https://www.fab.com/listings/7b061b35-a22c-464f-8529-10457a6dee9b) · 깃발과 기둥, 문과 불꽃 후보입니다. 도입 전 가격, 라이선스와 엔진 호환성을 확인합니다.
- 유튜브 참고 자료 · [콜로세움의 검투사 전시](https://www.youtube.com/watch?v=Oo7ES2XU4Og) · [UE5 경기장 시연](https://www.youtube.com/watch?v=z77kZYa1xBA)
