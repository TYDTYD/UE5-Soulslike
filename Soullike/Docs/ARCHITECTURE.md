# 프로젝트 아키텍처

> 장기간 유지되는 설계 정보의 요약. 구현 세부사항을 복사하지 않고 실제 코드와 일치하도록 유지한다. 미정인 항목은 임의로 확정하지 않는다.

## 1. 프로젝트 개요
- 프로젝트명: Soullike
- 장르 / 핵심 기능: 포스트 아포칼립스 / 인벤토리, PVP, 저장 및 불러오기 기능, 전투 시스템, 좀비 AI 알고리즘, 다중 접속자 서버 시스템 구축
- 엔진 버전: 5.8.4
- 대상 플랫폼: PC
- 싱글플레이 / 멀티플레이: 멀티 플레이
- 기술적 목표: TCP, UDP 통신 기반 멀티 플레이를 목표로 한다. 여러 게임 시스템을 구현하며 부딪힌 기술적 문제점을 정리하고, 어떻게 극복했는지 트러블 슈팅한 경험을 쌓는다.
- 목표 서버 구성(구현 계획): 인게임은 Unreal Dedicated Server, 로비와 매치메이킹은 C# ASP 서버가 담당한다. C# 로그인 서버가 Steam 로그인 API를 사용하며 별도 게임 서버와 Steam 인증을 연동한다.

단계별 목표
1. 싱글 플레이 기반으로 구현
2. 저장 및 불러오기 기능 구현
3. 10명 미만 멀티 플레이 기반으로 구현
4. 50명 이상 접속 가능한 멀티 플레이 기반으로 구현

## 2. 시스템 간 관계와 데이터 흐름
- 로컬 SoullikePlayerController가 Pawn 재시작과 팝업 상태에 따라 Enhanced Input 컨텍스트를 관리한다. 플레이어 캐릭터의 IMC_Gameplay(0, 마우스 시점 포함)와 IMC_Combat(10)은 플레이어 캐릭터 소유 중 사용한다. IMC_UI(20)는 유지하고 IMC_System(30)은 팝업 중 해제한다.
- UIManagerComponent는 첫 팝업부터 마지막 팝업 종료까지 GameAndUI에서 UI 컨텍스트만 유지하고 이후 GameOnly로 복귀한다. TogglePopup은 다른 화면으로 전환하지 않는다. Tab은 일반·루팅 인벤토리를 닫으며 드래그 중에는 무시한다. ESC는 드래그·확인창 취소용으로 유지한다. 명시적인 OpenPopup은 하위 확인창 등 스택 구성을 지원한다.

- 아이템 정의: USoullikeGameInstance.ItemDefinitions가 FItemDefinitionData 테이블을 참조한다. DefinitionId를 행 이름으로 사용해 이름, 설명, 아이콘, GridSize, bStackable, MaxStackSize를 조회한다. 행이 없으면 초기 배치와 획득을 거부한다. Blueprint 초기 아이템은 인스턴스마다 새 GUID를 받는다.
- C++ 팝업 구조: UPopupWidgetBase는 공통 열기·닫기 및 포커스를 담당한다. UInventoryWidget은 플레이어 그리드, UInteractInventoryWidget은 플레이어와 대상 그리드를 관리한다. 두 화면의 PlayerGrid와 루팅 화면의 TargetGrid는 WBP_InventoryGrid를 사용한다. 행과 열은 연결된 InventoryComponent의 InventorySize를 따른다.
- BP_FieldGameMode는 BP_PlayerController를, BP_TitleGameMode는 UIManagerComponent가 없는 BP_TitlePlayerController를 사용한다. UIManagerComponent는 레벨명을 검사하지 않는다. MainHUDClass가 지정되면 BeginPlay에서 로컬 플레이어 화면에 HUD를 ZOrder 0으로 추가한다. HUD는 입력을 받지 않으며 팝업 스택과 별도로 유지하고 EndPlay에서 제거한다. BackgroundBlurClass가 비어 있으면 팝업 블러를 생략한다.
- UIManagerComponent는 열린 팝업 중 bUseBackgroundBlur가 켜진 팝업이 있으면 WBP_BackgroundBlur 하나를 ZOrder 99에 표시한다. 팝업은 100부터 쌓인다. 배경은 입력을 받지 않으며 필요 없을 때 숨기고 EndPlay에서 제거한다. 인벤토리 두 화면은 InventoryScale 루트를 유지하고 자체 ScreenTint를 숨긴다. 타이틀의 WBP_PopupBase 기본 단색 배경은 독립적이다.
- 인벤토리 배치: UInventoryComponent가 InventorySize와 회전을 반영한 GridSize를 기준으로 점유 영역을 검사한다. TryAddItem과 TryMoveItem은 CanPlaceItem을 공유하며 실제 변경 시 OnChangeItem을 알린다.
- 드롭 판정: 원본 컴포넌트의 EvaluateDrop은 CursorCell 아래의 스택 합치기를 먼저 판정한다. 빈 칸이나 원본 위에서는 TargetPosition을 좌상단으로 삼아 전체 점유 영역을 검사한다.
- 이전과 합치기: 플레이어와 금고 간 변경은 현재 사용 권한과 거리를 다시 검사한다. TryTransferItem은 InstanceId를 유지하며 지정 위치로만 이전한다. TryMergeStack은 대상 ID를 유지하며 MaxStackSize를 넘는 수량은 원본에 남긴다. 두 배열 변경을 마친 뒤 변경된 컴포넌트마다 OnChangeItem을 한 번 보낸다.
- 드래그 좌표: UInventoryGridWidget은 SlotLayer의 화면 좌표를 로컬 좌표로 변환한다. 아이템을 잡은 칸과 포인터 아래 칸에 같은 간격 규칙을 적용하고 두 좌표의 차이로 배치 후보를 구한다. SlotLayer가 빈칸 입력을 받고 ResolveDrop이 미리보기와 드롭 시 각각 EvaluateDrop을 호출한다. PlacementPreview는 합치기 시 대상 스택의 영역을, 그 외에는 배치 후보 영역을 표시한다. NativeOnDrop은 판정에 따라 원본 컴포넌트의 TryMoveItem, TryTransferItem 또는 TryMergeStack을 호출한다.
- 루팅 상호작용: ALootContainerActor가 서버의 CurrentLooter와 복제되는 bInUse를 관리한다. ASoullikePlayerController는 서버에서 대상 선택·접근 거리를 확인하고 세션 GUID를 발급한다. 승인된 클라이언트만 UIManagerComponent를 통해 WBP_InteractInventory를 연다. 클라이언트 종료 요청은 현재 세션과 일치해야 한다. 사용 중 서버는 0.1초마다 거리와 Pawn을 확인한다. 아이템 복제 및 외부 서버 연동은 별도 작업이다.
- 시스템 간 통신 방식: [직접 작성]
- 인벤토리 UI 갱신 방식: UInventoryGridWidget이 패널별로 InventoryComponent의 OnChangeItem을 구독하고 SlotLayer에 동적으로 생성한 배경 위에 ItemLayer의 아이템 위젯을 배치한다. 아이템 하나당 위젯 하나를 사용하고 회전한 점유 크기와 칸 간격을 반영한다. 팝업을 닫으면 구독을 해제한다.
- 인벤토리 초기화: BeginPlay에서 초기 Items의 ID와 배치를 정리한다. 배치 실패 및 유효하지 않은 항목은 UnplacedInitialItems에 분리한다. 그리드는 실제 배치 좌표만 표시하고 아이템 위젯이 우클릭으로 OnSlotSelected를 전달한다.
- 드래그 데이터: UInventoryItemWidget이 좌클릭 시점의 로컬 좌표를 기록하고 드래그 감지 시 잡은 칸과 InstanceId로 작업을 초기화한다. 별도 표시 위젯을 사용하고 종료 이벤트에서 원본 투명도를 복구한다. ESC는 Slate가 처리하며 원본 변경과 그리드 해제 시 해당 위젯의 활성 작업만 취소한다. UInventoryDragDropOperation은 원본 그리드와 컴포넌트를 약하게 참조한다. TryGetSourceItem은 InstanceId로 현재 데이터를 다시 찾아 원본 연결, 정의, 수량, 위치, 크기, 회전 상태를 확인한다. 인벤토리 데이터는 변경하지 않는다.

### WBP_Main 좌하단 HUD

`Vitals`가 전체 위치를 결정한다. 왼쪽 `InfectionGroup`은 원, `BiohazardMark`, 감염도 현재값과 최대값을 묶는다. 오른쪽 `VitalsRight`는 위쪽 상태 아이콘 행 `StatusRow`와 아래쪽 `HealthGroup`을 묶는다. `HealthGroup` 안에서 `HealthTrack`은 배경을 채우고 `HealthSegments`는 `HealthBar`와 `HealthValue`를 함께 배치한다.

### WBP_Main 우하단 HUD

`Loadout`은 화면 오른쪽 아래에 고정된다. 위쪽 `ActionRow`에는 `SkillGroup`(SkillSlotQ, SkillSlotE)과 `QuickSlot3`이 있다. 아래쪽 `WeaponRow`에는 `WeaponSlot1`과 `WeaponSlot2`가 있다. UIManagerComponent의 UIManagerComponent_Loadout.cpp에서 소유 Pawn 변경 시 OnChangeItem과 OnSlotSelectionChanged 구독을 교체한다. 무기 두 칸과 선택 소모품의 아이콘 또는 이름을 표시한다. 활성 무기는 강조하고 QuickCount는 선택한 스택 수량만 표시한다.

### 전용 슬롯
- InventoryComponent.Items가 원본이다. Area가 Grid이면 GridPosition, Weapon 또는 Quick이면 0 기반 SlotIndex만 사용한다. 무기 2칸과 빠른 슬롯(기본 4)은 플레이어 전용이다. 전용 슬롯은 크기와 무관하게 한 칸이고 그리드에서는 회전을 포함한 정의 크기를 적용한다.
- 일반 및 루팅 화면의 WeaponGrid0, WeaponGrid1, QuickGrid는 WBP_InventoryGrid를 재사용한다. 동일 영역 전용 슬롯끼리 교환하고 같은 종류의 중첩 가능 소모품은 병합한다. 선택은 슬롯 번호 기준이며 비면 해제한다.
- 3번 IA_ConsumableMenu는 IMC_UI에서 유지한다. 다른 팝업이 없을 때만 WBP_ConsumableMenu를 열고 키를 놓을 때 가리킨 슬롯을 선택한다. 4번 IA_UseConsumable은 IMC_Combat에서 선택 스택을 한 개 차감하고 OnQuickItemUsed를 알린다.

## 3. 기술 정책
- C++ / Blueprint 경계: [직접 작성]
- 저장 / 로드: 서버의 응답을 통해 저장한다(멀티 플레이 기준)
- 네트워크 권한 / 복제: 서버 

## 4. 빌드 및 실행 환경
- 프로젝트 파일 : "C:\UE5-Soulslike\Soullike\Soullike.uproject"
- 빌드 / 테스트 방법: 사용자가 직접 실행

