# MVP Scope

## Product promise

본 없는 휴머노이드 A-pose 모델과 UE Manny/Quinn 레퍼런스 Skeletal Mesh를 UE5에서 선택하면, 대상 메시를 레퍼런스 `USkeleton`에 바인딩한 Skeletal Mesh를 생성한다.

## Non-goals for v0.1

- 모든 캐릭터에 완벽한 deformation 보장
- 자체 Manny-lite 본 생성
- MetaHuman/Control Rig/facial rig 자동 생성
- cloth, hair, skirt, cape physics 자동 처리
- DCC 없이 UE 내부만으로 skinning 계산

## Architecture

```text
UE5 Editor Plugin
  - User selects Static Mesh and reference Manny/Quinn Skeletal Mesh
  - Export selected mesh and reference Skeletal Mesh to FBX
  - Launch Blender in background
  - Import rigged FBX as Skeletal Mesh against the reference USkeleton

Blender Backend
  - Import FBX mesh
  - Import reference Manny/Quinn FBX
  - Keep reference armature hierarchy and bone names
  - Fit reference armature to target bounds
  - Run automatic weights
  - Fallback to nearest-bone weights
  - Export skeletal FBX
  - Write report JSON
```

## Validation checklist

- The plugin appears under `Tools > Auto Manny Rig`.
- Static Mesh and reference Skeletal Mesh selection are detected.
- `Analyze` shows bounds and warnings.
- Blender path is found or can be entered manually.
- `Generate Rigged Mesh` writes a session folder under `Intermediate/AutoMannyRig`.
- The output FBX is imported into `/Game/AutoMannyRig`.
- The imported Skeletal Mesh opens in Persona and uses the reference Skeleton.
- Basic retarget/animation tests can be run manually.
