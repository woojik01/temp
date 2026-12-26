# C++ Procedural Character Model

업로드한 정면·측면·후면 참고 이미지의 특징을 바탕으로 만든 C++17 절차적 3D 캐릭터 모델입니다. 외부 라이브러리 없이 메시 생성, 재질, OBJ/MTL·GLB 내보내기, Z-buffer 소프트웨어 렌더링, PNG 저장까지 포함합니다.

## 모델 특징

- 애니메이션풍 얼굴과 파란 눈, 갈색 앞머리·옆머리·뒤머리 및 옆묶음 번
- 흰 셔츠, 칼라, 단추, 걷어 올린 소매
- 개별 면으로 구성된 진한 남색 주름 스커트
- 팔·다리, 흰 양말, 검은 로퍼
- 정면, 측면, 후면, 3/4 뷰 프리뷰

참고 이미지를 그대로 복제한 스컬ప్ట가 아니라, 코드로 조절할 수 있는 스타일화된 저폴리곤 근사 모델입니다.

## 빌드 및 실행

```bash
make
make test
make run
```

또는 출력 디렉터리와 이미지 크기를 지정할 수 있습니다.

```bash
./build/character_model output 640 800
```

실행 결과:

- `output/character.obj`: 3D 메시
- `output/character.mtl`: OBJ 재질 정의
- `output/character.glb`: 재질이 포함된 GLB 2.0 바이너리
- `output/preview.png`: 3/4 뷰
- `output/front.png`: 정면
- `output/side.png`: 측면
- `output/back.png`: 후면

`assets/character.glb`는 바로 내려받아 쓸 수 있도록 미리 생성한 GLB 파일입니다. OBJ/MTL과 GLB는 Blender, Three.js 등 해당 형식을 지원하는 3D 도구에서 불러올 수 있습니다. `src/mesh.cpp`의 `buildCharacter()`에서 비율, 색상, 머리 모양과 의상 형태를 수정할 수 있습니다.

## 요구사항

- C++17 컴파일러
- Make

OpenGL, GLFW, DirectX 또는 기타 외부 패키지가 필요하지 않습니다.
