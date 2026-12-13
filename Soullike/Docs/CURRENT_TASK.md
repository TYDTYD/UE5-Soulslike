# 현재 개발 상태

- 최종 갱신: 2026-12-13
- 작업 브랜치: C:\UE5-Soulslike
- 상태: 7번 동일 인벤토리 이동 사용자 정상 동작 확인. 8번 드래그 취소 및 예외 처리 구현 후 사용자 빌드 대기. 이번 변경은 PIE 미검증.
- 동일 인벤토리에서 범위 안의 후보는 CanPlaceItem 결과에 따라 초록색 또는 빨간색으로 표시한다. 범위 이탈, 종료, 취소, 연결 변경 시 숨긴다.
- 드래그 중 ESC는 Slate 기본 처리를 사용한다. 원본 아이템 제거·수량·위치·크기·회전 변경, 팝업 닫기, 원본 그리드 연결 변경 시 해당 드래그를 취소한다. 다른 아이템 제거 시 InstanceId를 기준으로 원본 위젯을 유지한다. 인벤토리 간 이동은 미구현이다.
- UInventoryGridWidget은 연결된 InventoryComponent.InventorySize로 배경과 아이템 표시 범위를 결정한다. 연결 해제 시 배경을 비우고 같은 크기에서 아이템만 변경되면 배경을 재사용한다.
- WBP_InteractInventory는 UInteractInventoryWidget을 상속한다. InventoryScale을 루트로 유지하고 닫기 처리는 C++에 맡긴다.
- WBP_InventoryGrid에서 고정 배경 48개를 제거했다. SlotLayer와 ItemLayer는 디자이너에서 비어 있으며 런타임에 채워진다. 세 그리드의 SlotBrush와 ItemWidgetClass 일치를 확인했다.
- GridRows와 고정 Columns 제거. CellSize/CellGap은 일반 가방 94/8, 루팅 화면 74/4. 부모 패널 크기는 고정이다.
- BP_PlayerController의 UIManagerComponent.PopupClasses에 InteractInventory → WBP_InteractInventory를 추가하고 기존 Inventory 매핑을 유지했다.
- /Game/Inventory/BP_LootContainer는 ALootContainerActor를 상속하고 WBP_LootPrompt(F 열기)를 사용한다. 기본 메시와 충돌은 100cm 정육면체이며 InventorySize 기본값은 8×4이다. 금고와 냉장고는 자식 BP에서 설정한다.
- 기존 InteractionComponent가 대상을 선택한다. 루팅 팝업은 열기 전에 대상 인벤토리를 받고 대상 EndPlay 시 닫힌다. 로컬 UI 단계이며 아이템 이전은 미구현이다.
- 위치는 아이템이 차지하는 좌상단 칸의 0 기반 (열, 행)이며 (-1, -1)은 미배치다.
- BeginPlay에서 컴포넌트 내 누락·중복 InstanceId를 재발급한다. 유효한 지정 위치를 먼저 예약하고 나머지는 행 순서로 자동 배치한다. UI는 저장된 위치만 표시한다.
- TryAddItem은 유효한 지정 위치를 우선하고 그 외에는 행 순서로 첫 공간을 찾는다. TryMoveItem은 요청한 위치만 검사한다.
- 잘못된 초기 항목이나 공간 부족 항목은 런타임 UnplacedInitialItems에 보관하고 경고한다. 자동 재시도는 없다.
- 우클릭은 OnSlotSelected를 유지한다. 좌클릭 후 드래그 감지 시 원본을 반투명하게 만들고 별도 아이템 위젯을 표시한다. 종료나 위젯 재사용 시 원본 표시를 복구한다.
