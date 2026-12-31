# 금고 하나로 이해하는 Unreal RPC와 Replication

## 먼저 구분할 두 가지 질문

플레이어 A와 B가 같은 금고를 보고 있다. A가 F를 누르면 **A에게만 루팅 창이 열리고, B도 금고가 사용 중이라는 사실을 알아야 한다.** 이 두 요구를 서로 다른 기능으로 처리한다.

| 질문 | 프로젝트에서 쓰는 기능 | Unity 개발자에게 익숙한 표현 |
|---|---|---|
| A가 지금 금고를 열어도 될까? | 서버 RPC로 요청하고 승인되면 A에게 클라이언트 RPC 전송 | 특정 상대에게 보내는 요청과 응답 |
| 금고가 현재 사용 중인가? | 서버가 금고의 `bInUse` 값을 복제 | NetworkVariable과 비슷한 상태 동기화 |
| 내 화면의 가방을 다시 그려야 할까? | `OnChangeItem.Broadcast()` | 같은 프로세스 안에서 호출하는 C# 이벤트 |

**싱글플레이에서 먼저 읽는 법**  
Standalone에서는 같은 프로세스의 플레이어 컨트롤러가 요청을 보내는 역할과 승인하는 역할을 함께 맡는다. 아래 그림에서 A와 서버 사이의 화살표를 같은 프로그램 안의 함수 호출로 읽으면 된다. 창이 열리는 것만으로 네트워크 전송이나 두 클라이언트 간 동기화까지 검증되지는 않는다.

## 1. F를 누르면 누가 무엇을 실행하는가

```mermaid
sequenceDiagram
    participant A as 플레이어 A
    participant S as 서버의 A 컨트롤러
    participant C as 서버의 금고
    participant B as 플레이어 B
    A->>S: ServerRequestLoot(금고)
    S->>S: Pawn, 거리, 방향, 시야, 현재 대상 확인
    S->>C: TryStartLooting(A)
    alt 비어 있고 접근 가능
        C->>C: CurrentLooter = A, bInUse = true
        S->>S: 세션 GUID 발급, 검사 타이머 시작
        par 승인받은 플레이어의 화면
            S->>A: ClientOpenLoot(금고, 세션 GUID)
            A->>A: WBP_InteractInventory 열기
        and 금고를 복제받는 클라이언트의 상태
            C-->>A: bInUse = true
            C-->>B: bInUse = true
        end
    else 다른 플레이어가 먼저 사용 중
        S->>S: 요청 처리 종료
    end
```

1. [InteractionComponent.cpp](../../Source/Soullike/Private/InteractionComponent.cpp)의 `TryInteract()`가 현재 상호작용 대상을 선택한다. 금고의 `Interact_Implementation()`은 플레이어 컨트롤러의 `RequestLoot()`을 호출한다.
2. [SoullikePlayerController.cpp](../../Source/Soullike/Private/SoullikePlayerController.cpp)의 `RequestLoot()`은 로컬 상태를 확인하고 서버에 요청한다. 원격 클라이언트에서 반환값이 true여도 아직 승인 전일 수 있다.
3. 서버가 자신의 월드에서 상호작용 대상을 다시 계산한다. [LootContainerActor.cpp](../../Source/Soullike/Private/LootContainerActor.cpp)의 `TryStartLooting()`은 사용 가능 여부를 다시 확인한 뒤 사용자를 기록한다. 동시에 두 요청이 도착해도 먼저 성공한 요청이 사용 상태를 바꾼다.
4. 승인받은 컨트롤러의 `ClientOpenLoot_Implementation()`이 대상과 세션을 저장한다. [UIManagerComponent.cpp](../../Source/Soullike/Private/UIManagerComponent.cpp)의 `OpenInteractInventory()`는 승인된 대상인지 확인하고 팝업을 연다. [InteractInventoryWidget.cpp](../../Source/Soullike/Private/InteractInventoryWidget.cpp)가 플레이어와 금고의 인벤토리를 각각 그리드에 연결한다.

현재 거부 전용 RPC나 안내 문구는 없다. 거부되면 창이 열리지 않는다. 승인 RPC와 금고의 복제 값은 서로 다른 Actor를 통해 전달되므로 어느 쪽이 먼저 보일지 가정하지 않는다.

## 2. RPC 선언을 읽는 법

[SoullikePlayerController.h](../../Source/Soullike/Public/SoullikePlayerController.h)에서 `UFUNCTION(Server, Reliable)`을 찾는다. 호출하는 쪽에서는 `ServerRequestLoot(Target)`을 쓰고 실제 수신 처리는 CPP의 `ServerRequestLoot_Implementation`에 작성한다. 직접 `_Implementation`을 호출하면 UE의 RPC 전달 경로를 건너뛴다.

| 함수 | 호출 → 실행 | 전달하는 내용 |
|---|---|---|
| `ServerRequestLoot` | 소유 클라이언트 → 서버 | 열고 싶은 금고의 Actor 참조 |
| `ClientOpenLoot` | 서버 → 소유 클라이언트 | 승인된 금고와 세션 GUID |
| `ServerEndLoot` | 소유 클라이언트 → 서버 | 닫으려는 세션 GUID |
| `ClientCloseLoot` | 서버 → 소유 클라이언트 | 서버가 종료한 세션 GUID |

**왜 PlayerController에 선언했을까?** 각 플레이어의 컨트롤러에는 해당 플레이어의 네트워크 연결이 있다. 공용 금고는 특정 플레이어에게 소유권을 넘기지 않고도 여러 명의 요청을 받을 수 있다. 금고는 RPC의 인자로 전달하며 UE가 양쪽 월드에서 대응하는 Actor를 식별한다. 금고의 `CurrentLooter`를 바꿔도 Actor의 네트워크 소유권은 바뀌지 않는다.

`Reliable`은 연결이 유지되는 동안 전달 확인과 재전송을 UE에 맡긴다. 요청 성공, 즉시 처리, 접속 종료 이후의 전달을 보장하지 않는다. 이 네 함수는 루팅 시작과 종료에만 사용한다. 마우스 이동마다 호출하지 않는다.

## 3. Replication이 실제로 복사하는 값

[LootContainerActor.h](../../Source/Soullike/Public/LootContainerActor.h)와 [구현 파일](../../Source/Soullike/Private/LootContainerActor.cpp)을 아래 순서로 읽으면 된다.

| 코드 | 의미 |
|---|---|
| `bReplicates = true` | 금고 Actor의 네트워크 복제 활성화 |
| `UPROPERTY(Replicated)` | 사용 여부 변수 `bInUse`를 복제 대상으로 선언 |
| `DOREPLIFETIME(ALootContainerActor, bInUse)` | 복제할 속성을 엔진에 등록 |
| `HasAuthority()` | 사용자를 정하거나 해제할 때 금고의 권한을 가진 쪽인지 확인 |
| `ForceNetUpdate()` | 상태 변경 후 빠른 네트워크 갱신을 요청 |

B는 금고가 사용 중이라는 값을 받아 `CanInteract()`에서 대상 선택을 제외한다. 실제 사용자 `CurrentLooter`는 서버가 약한 참조로 관리한다. 복제는 현재 상태를 맞추는 기능이므로 빠르게 열고 닫으면 B가 중간의 모든 변화를 볼 필요는 없다. B의 화면에 아직 빈 금고로 보여도 최종 결정은 서버가 한다.

## 4. 닫기와 강제 종료

| 상황 | 처리 순서 |
|---|---|
| ESC 또는 닫기 버튼 | 팝업 종료 → `DisconnectGrids()` → `NotifyLootClosed()` → `ServerEndLoot()` → 세션 확인 → `ReleaseLoot()` |
| 팝업 열기 실패 | 클라이언트가 `NotifyLootClosed()`로 서버에 권한 반환 요청 |
| 거리 이탈·Pawn 변경 | 서버의 `ValidateLoot()` → `ReleaseLoot()` → `ClientCloseLoot()` → 해당 팝업 닫기 |
| 금고 파괴·Pawn 소유 해제·컨트롤러 종료 | 각 객체의 `EndPlay()` 또는 `OnUnPossess()` 경로에서 정리 |

서버는 사용 중에만 0.1초마다 소유자, 대상, Pawn, 상호작용 범위를 확인한다. 이 타이머는 서버 내부에서 실행된다. 사망 후에도 같은 Pawn을 계속 소유하는 방식이라면 사망 처리에서 서버의 `ReleaseLoot()`을 호출해야 한다.

**세션 GUID 예시**  
금고를 열 때 발급한 ID가 A이고 다음 냉장고의 ID가 B라고 하자. A의 종료 처리가 늦게 도착해도 현재 ID인 B와 다르면 무시한다. 서버의 `ServerLootId`와 클라이언트의 `ViewedLootId`가 각각 이를 확인한다. 아이템의 `InstanceId`는 개별 스택을 식별하는 별도 값이다.

## 5. 어디까지 동기화되는가

금고 접근 권한과 인벤토리 내용은 분리되어 있다. 현재 루팅 관련 복제 속성은 `bInUse`다. `Items`, 수량, 위치, 스택 변경은 네트워크로 복제되지 않는다. 초기 아이템 GUID도 각 실행 환경에서 발급한다.

Phase 3의 [InventoryComponent.cpp](../../Source/Soullike/Private/InventoryComponent.cpp)는 같은 실행 환경에서 수량과 위치를 바꾸고 로컬 이벤트를 보낸다. 플레이어와 금고 사이의 이전은 금고 사용 권한을 서버에서 확인하므로 원격 클라이언트에서 직접 실행할 수 없다. 향후 멀티플레이에서는 서버가 관리하는 아이템 ID, 이전 요청 검증, 결과 동기화가 추가로 필요하다.

현재 RPC는 UE 네트워크 기능이다. 별도 TCP/UDP 서버를 도입할 때는 이 문서의 요청·승인·종료 흐름을 참고하되 패킷 형식, 객체 ID, 송수신 처리를 별도로 구현해야 한다.

## 6. 디버거로 따라가기

1. 싱글플레이에서 `RequestLoot`, `ServerRequestLoot_Implementation`, `TryStartLooting`, `ClientOpenLoot_Implementation`에 중단점을 걸고 F를 누른다.
2. 금고에서 `bInUse`와 `CurrentLooter`를 확인하고, 컨트롤러에서 `ServerLootId`와 `ViewedLootId`를 비교한다.
3. ESC로 닫고 `ReleaseLoot`에서 사용 상태와 타이머가 정리되는지 확인한다.
4. 두 플레이어로 검증할 때는 금고의 Replicates 설정을 확인한다. 같은 금고를 동시에 요청하고, 한쪽만 열린 뒤 먼저 연 쪽이 닫으면 다른 쪽이 접근 가능한지 확인한다. 이 절차는 검증 방법이며 실행 결과는 아직 기록되지 않았다.
