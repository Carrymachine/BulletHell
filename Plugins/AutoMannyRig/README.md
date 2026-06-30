# Auto Manny Rig MVP

본 없는 A-pose 휴머노이드 `Static Mesh`를 UE5 기본 마네킹 계열 `Skeletal Mesh`의 실제 `USkeleton`에 자동 바인딩하는 MVP 플러그인입니다.

이 버전은 더 이상 임시 Manny-lite 본을 생성하지 않습니다. `SKM_Manny`, `SKM_Quinn` 같은 UE 마네킹 `Skeletal Mesh`를 레퍼런스로 export하고, Blender에서 그 armature의 **본 이름과 계층을 유지한 채** 대상 메시를 자동 웨이트로 묶은 뒤, Unreal import 단계에서 원래 레퍼런스의 `USkeleton`을 지정합니다.

## 지원 버전

- Unreal Engine 5.5
- Unreal Engine 5.6
- Unreal Engine 5.7
- Windows / Win64 Editor
- Blender 3.6 이상 권장

UE 플러그인 바이너리는 엔진 버전별로 호환성이 갈리므로, 5.5/5.6/5.7 패키지는 각각 따로 빌드하는 방식을 사용합니다. `.uplugin`에는 특정 `EngineVersion`을 고정하지 않았습니다.

## 엔진별 패키징

설치된 UE 5.5~5.7을 자동으로 찾아 각각 패키징합니다.

```powershell
D:\AutoMannyRigMVP\Build-SupportedEngines.ps1
```

현재 PC에 UE 5.5와 UE 5.7이 설치되어 있으면 다음 폴더가 생성됩니다.

```text
D:\AutoMannyRigMVP_Package_UE5.5
D:\AutoMannyRigMVP_Package_UE5.7
```

UE 5.6을 설치한 뒤 같은 스크립트를 다시 실행하면 `D:\AutoMannyRigMVP_Package_UE5.6`도 생성됩니다.

## 설치

사용 중인 UE 버전에 맞는 패키지 폴더에서 설치합니다.

```powershell
D:\AutoMannyRigMVP_Package_UE5.5\Install-ToProject.ps1 -ProjectPath "D:\BulletHell\BulletHell.uproject" -Force
```

UE 5.7 프로젝트라면:

```powershell
D:\AutoMannyRigMVP_Package_UE5.7\Install-ToProject.ps1 -ProjectPath "D:\BulletHell\BulletHell.uproject" -Force
```

그 다음 Unreal Editor를 열고 플러그인을 활성화합니다.

```text
Edit > Plugins > Animation > Auto Manny Rig MVP
```

활성화 후 에디터를 재시작하면:

```text
Tools > Auto Manny Rig
```

메뉴가 생깁니다.

## 사용법

1. Content Browser에서 본 없는 휴머노이드 `Static Mesh`를 선택합니다.
2. 같은 Content Browser 선택에 `SKM_Manny` 또는 `SKM_Quinn` 같은 레퍼런스 `Skeletal Mesh`도 함께 선택합니다.
3. `Tools > Auto Manny Rig`를 엽니다.
4. `Refresh Selection`을 누릅니다.
5. `Reference Skeletal Mesh`가 제대로 잡혔는지 확인합니다.
6. Blender 경로가 비어 있으면 직접 지정합니다.
7. `Analyze`로 대상 메시의 대략적인 비율 경고를 확인합니다.
8. `Generate Rigged Mesh`를 누릅니다.
9. 결과는 기본적으로 `/Game/AutoMannyRig`에 들어옵니다.

레퍼런스를 같이 선택하지 못했다면 `Reference Skeletal Mesh object path`에 직접 입력할 수 있습니다.

```text
/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny
```

중간 산출물은 프로젝트의 `Intermediate/AutoMannyRig` 아래에 저장됩니다.

## 현재 구현된 것

- UE5 Editor 플러그인
- Tools 메뉴와 Dockable 패널
- Content Browser에서 대상 Static Mesh 감지
- Content Browser에서 레퍼런스 Skeletal Mesh 감지
- Static Mesh bounds 분석과 간단한 경고
- 대상 Static Mesh FBX export
- 레퍼런스 Manny/Quinn Skeletal Mesh FBX export
- Blender headless 실행
- 레퍼런스 armature 유지
- 대상 메시 bounds에 맞춘 레퍼런스 armature 위치/스케일 조정
- Blender automatic weights
- automatic weights 실패 시 nearest-bone fallback weights
- Skeletal FBX export
- UE import 시 레퍼런스 `USkeleton` 지정
- JSON 리포트 생성

## 현재 제한

- 관절 위치를 메시 실루엣에서 정밀 추정하지는 않습니다. 레퍼런스 Manny/Quinn armature를 대상 bounds에 맞춰 스케일/정렬합니다.
- 체형이 Manny와 크게 다르면 어깨, 팔꿈치, 무릎 변형이 어색할 수 있습니다.
- 얼굴 리깅, 표정, 머리카락, 천/치마 물리는 제외했습니다.
- 손가락이 붙어 있거나 모델링이 뭉개진 메시에서는 손 웨이트 품질이 낮을 수 있습니다.
- Marketplace 애니메이션 호환성은 같은 `USkeleton` 지정까지 처리하지만, deformation 품질은 메시/체형/포즈에 따라 달라집니다.

## 다음 단계

- 레퍼런스 armature 관절 위치를 target mesh landmark로 재배치
- 어깨/팔꿈치/무릎/발목 correction handle UI
- 손/발/어깨 deformation validator
- 기존 Manny IK Rig / IK Retargeter 자동 연결
- Skeleton compatibility 실패 시 상세 리포트 표시
