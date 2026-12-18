# 제작 스크립트

게임에 사용할 에셋은 이미 임포트되어 있습니다. 이 폴더는 원래 제작 과정과 골격·보행 설정을 보존합니다.

재현 시 이 폴더의 복사본에서 작업하세요. [출처](../SOURCE.md)의 정적 GLB 두 파일을 각각 `lion.glb`와 `grizzly-bear.glb`로 두고 Python과 NumPy로 `prepare.py`를 실행합니다. Blender 5.3의 백그라운드 모드로 `reduce.py -- Lion Bear`를 실행한 뒤 일반 Python으로 `bind.py`, Blender로 `exporter.py -- Lion Bear` 순서로 실행합니다. Blender 스크립트는 `blender -b --factory-startup --python 스크립트명 -- Lion Bear` 형식입니다. `pair.py`는 두 종의 비교 렌더를 만듭니다. 진단용 좌표 도표를 따로 생성할 때만 OpenCV가 필요합니다.

제작 스크립트는 로컬 작업을 위해 텍스처를 포함한 Blender 사본을 만듭니다. 인계용 Blender 사본은 텍스처를 FBX 폴더에서 읽습니다. 다시 만든 파일의 경로 메타데이터는 공개 전 점검하세요.
