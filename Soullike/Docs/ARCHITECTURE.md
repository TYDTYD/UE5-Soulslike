# 프로젝트 아키텍처

> 장기간 유지되는 설계 정보의 요약. 구현 세부사항을 복사하지 않고 실제 코드와 일치하도록 유지한다. 미정인 항목은 임의로 확정하지 않는다.

## 1. 프로젝트 개요
- 프로젝트명: [직접 작성]
- 장르 / 핵심 기능: 포스트 아포칼립스 / 인벤토리, PVP, 저장 및 불러오기 기능, 전투 시스템, 좀비 AI 알고리즘, 다중 접속자 서버 시스템 구축
- 엔진 버전: 5.8.4
- 대상 플랫폼: PC
- 싱글플레이 / 멀티플레이: 멀티 플레이
- 기술적 목표: TCP, UDP 통신 기반 멀티 플레이를 목표로 한다. 여러 게임 시스템을 구현하며 부딪힌 기술적 문제점을 정리하고, 어떻게 극복했는지 트러블 슈팅한 경험을 쌓는다.
단계적으로 구현다
1. 싱글 플레이 기반으로 구현
2. 저장 및 불러오기 기능 구현
3. 10명 미만 멀티 플레이 기반으로 구현
4. 50명 이상 접속 가능한 멀티 플레이 기반으로 구현

## 2. 시스템 간 관계와 데이터 흐름
- C++ 팝업 구조: UPopupWidgetBase는 공통 열기·닫기 및 포커스를 담당한다. UInventoryWidget은 플레이어 그리드, UInteractInventoryWidget은 플레이어와 대상 그리드를 관리한다. 두 화면의 PlayerGrid와 루팅 화면의 TargetGrid는 WBP_InventoryGrid를 사용한다. 내부 BagGrid의 8열 6행 중 플레이어는 4행만 표시한다.
- 인벤토리 배치: UInventoryComponent가 InventorySize와 회전을 반영한 GridSize를 기준으로 점유 영역을 검사한다. TryAddItem과 TryMoveItem은 CanPlaceItem을 공유하며 실제 변경 시 OnChangeItem을 알린다.
- 시스템 간 통신 방식: [직접 작성]
- 인벤토리 UI 갱신 방식: UInventoryGridWidget이 패널별로 InventoryComponent의 OnChangeItem을 구독하고 GridPosition에 따라 캐시한 슬롯을 갱신한다. 팝업을 닫으면 구독을 해제한다.
- 초기화 / 해제 흐름: [직접 작성]

## 3. 기술 정책
- C++ / Blueprint 경계: [직접 작성]
- 저장 / 로드: 서버의 응답을 통해 저장한다(멀티 플레이 기준)
- 네트워크 권한 / 복제: 서버 

## 4. 빌드 및 실행 환경
- 프로젝트 파일 : "C:\UE5-Soulslike\Soullike\Soullike.uproject"
- 빌드 / 테스트 방법: [직접 작성]
