# 현재 개발 상태

- 최종 갱신: 2026-12-13
- 작업 브랜치: 미확인 (상위 Git 경로 접근 실패)
- 상태: 인벤토리 배치 검사, 획득 시 위치 할당, 동일 인벤토리 내 이동 구현 완료. 이번 변경은 빌드 및 테스트 미실행.
- UInventoryGridWidget이 패널별 슬롯 캐시, 위치 계산, 변경 이벤트 구독을 담당한다.
- WBP_InteractInventory는 UInteractInventoryWidget을 상속한다. InventoryScale을 루트로 유지하고 닫기 처리는 C++에 맡긴다.
- WBP_InventoryGrid의 BagGrid에 48개 슬롯을 배치하고 두 화면의 PlayerGrid와 루팅 TargetGrid에 연결했다. 백업은 /Game/UI/Backups/BeforeGrid_20261213에 있다.
- GridRows/CellSize/CellGap은 일반 가방 4/94/8, 루팅 플레이어 4/74/4, 대상 6/74/4.
- 루팅 대상은 열 때마다 SetLootTargetInventory로 전달해야 한다. 대상 선택 및 루팅 팝업 열기는 미구현이다.
- 위치는 아이템이 차지하는 좌상단 칸의 0 기반 (열, 행)이며 (-1, -1)은 미배치다.
- 가방은 8열이며 유효한 좌표를 먼저 예약한다. 미배치, 중복, 범위 밖 아이템은 남는 칸에 임시 표시한다.
- TryAddItem은 유효한 지정 위치를 우선하고 그 외에는 행 순서로 첫 공간을 찾는다. TryMoveItem은 요청한 위치만 검사한다.
- 기존 Items에 미배치 또는 범위 오류가 있으면 다른 아이템의 배치가 차단된다. UI 임시 표시는 실제 위치를 수정하지 않는다.
- 다음 단계는 여러 칸에 걸친 아이템 표시와 드래그 입력 연결이다. 현재 UI는 기준 칸만 표시한다.
