# 빼비우스의 회색곰과 수사자

Blender 5.3에서 Bear.blend 또는 Lion.blend를 열고 재생하면 걷는 동작이 나옵니다. Action Editor에서 Idle, Walk, Attack을 골라 봅니다. 두 Blender 원본은 인접한 FBX 폴더의 텍스처를 상대 경로로 읽습니다. 두 파일과 FBX 폴더를 함께 보관하세요. FBX 폴더의 메시와 동작은 같은 종끼리 사용하세요.

|종|삼각형|본|보행 속도|공격할 때 추적할 본|접촉 후보 시점|
|---|---:|---:|---:|---|---|
|회색곰|99,998|27|108.75 cm/s|frontpaw_L|0.80초|
|수사자|92,000|33|129.17 cm/s|frontpaw_R|0.67초|

초당 30프레임이며 루트는 제자리에 고정됩니다. 대기는 4초, 앞발 공격은 곰 1.6초, 사자 1.3초입니다. 공격을 연결할 때는 앞발의 직전 위치와 현재 위치 사이를 검사하는 방식이 적합합니다. 실제 판정과 AI는 포함하지 않습니다.

## 출처와 변경

- Grab3D, [Grizzly Bear](https://grab3d.com/models/animals/grizzly-bear/)와 [Lion](https://grab3d.com/models/animals/lion/). 정적 메시와 PBR 텍스처는 각 배포 페이지가 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)으로 제공한 자료입니다. 배포처는 Meshy 기반 제작과 Blender 후처리를 명시합니다.
- 두 정적 모델의 방향과 크기를 맞추고, 메시를 경량화하고, 회색곰의 꼬리 길이를 조정했습니다. 새로 잡은 골격과 관절별 가중치에 맞춰 대기·보행·앞발 공격을 제작했습니다.
- 유튜브에서 확인한 [회색곰의 보행](https://www.youtube.com/watch?v=5LabWRzjlf4), [수사자의 걸음](https://www.youtube.com/watch?v=l_Mrsuwa7OY), [네발 동물 보행 강의](https://www.youtube.com/watch?v=OJm6AecVwZM)의 공개 설명을 참고했습니다. 동작은 수치와 키프레임으로 제작했고 영상이나 소리는 가져오지 않았습니다.
- 가져오기 참고 자료는 [FBX 애니메이션](https://www.youtube.com/watch?v=dCtcyXrzyAs)과 [스켈레톤 연결](https://www.youtube.com/watch?v=lRbEkhs5L58)입니다.
