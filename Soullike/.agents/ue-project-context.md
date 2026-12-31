# UE Project Context

Soullike · UE 5.8.4 · EngineAssociation `5.8` · 2027-01-01

작업 규칙은 [AGENTS.md](../AGENTS.md), 현재 상태는 [CURRENT_TASK.md](../Docs/CURRENT_TASK.md), 설계와 네트워크 목표는 [ARCHITECTURE.md](../Docs/ARCHITECTURE.md)를 우선한다. 아래는 프로젝트 파일에서 확인한 구현 정보다.

## 모듈과 빌드

- [Soullike.uproject](../Soullike.uproject) 기본 게임 모듈 `Soullike` (Runtime, Default). 명시적으로 활성화한 플러그인은 `ModelingToolsEditorMode`(Editor 전용), `ModelContextProtocol`, `AllToolsets`.
- `Soullike`(Game), `SoullikeEditor`(Editor) 모두 BuildSettings V7, IncludeOrder Unreal5_8.
- [Soullike.Build.cs](../Source/Soullike/Soullike.Build.cs) 공개 의존성은 Core, CoreUObject, Engine, InputCore, EnhancedInput, UMG. 비공개는 Slate, SlateCore.
- `Source/Soullike/Public` 헤더와 `Private` 구현을 구분한다. 공개 클래스에서 `SOULLIKE_API`, UObject 멤버 참조에서 `TObjectPtr` 사용을 확인했다.

## 실행 설정과 코드 진입점

- [DefaultEngine.ini](../Config/DefaultEngine.ini) 기본 맵은 `/Game/Level/Title`, 전역 GameMode는 `/Game/GameMode/BP_FieldGameMode`, GameInstance는 `/Game/Level/BluePrint/BP_SoullikeGamemodeInstance`.
- [DefaultGame.ini](../Config/DefaultGame.ini) Asset Manager의 Map 검색 경로는 `/Game/Maps`(에디터 전용). PrimaryAssetLabel은 `/Game`, GameFeatureData는 AlwaysCook.
- [DefaultInput.ini](../Config/DefaultInput.ini) Enhanced Input 사용. `ASoullikePlayerController`가 Gameplay(0), Combat(10), UI(20), System(30)을 관리한다. 팝업 중에는 Combat과 System을 해제하며 Combat은 플레이어 Pawn이 필요하다.
- 상호작용과 인벤토리는 `UInteractionComponent`, `IInteractionTarget`, `AItemPickupActor`, `UInventoryComponent`를 참고한다. 기존 UMG 연동에는 `UUIManagerComponent`, `UPopupWidgetBase`, `UInventoryWidget`, `UInventoryItemWidget`이 있다.
- C++에 `AFieldGameMode`, `USoullikeGameInstance`가 선언되어 있다. 위 Blueprint의 부모 클래스, 목표 서버 구성의 배포 여부는 미확인이다. 인게임은 Unreal Dedicated Server, 로비·매치메이킹은 C# ASP 서버, 로그인은 C# 서버와 Steam API 연동이 목표다.
