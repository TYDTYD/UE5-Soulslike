# Coding Convention

## Naming

- Actor: A
- UObject: U
- Struct: F
- Enum: E
- Interface: I
- Boolean: b

## Class

- 멤버 변수는 기본적으로 private으로 선언한다.
- 필요한 인터페이스만 외부에 공개한다.
- 클래스의 책임을 명확하게 정의한다.

## Function

- 함수 이름은 동작을 명확히 표현한다.
- 상태를 변경하지 않는 멤버 함수는 const를 검토한다.
- 불필요한 값 복사를 피한다.

## Include

- IWYU 원칙을 따른다.
- 가능한 경우 전방 선언을 활용한다.
- generated.h는 해당 헤더의 마지막 include로 배치한다.

## Comment

- 코드만으로 알기 어려운 의도와 제약을 기록한다.
- 자명한 동작을 반복 설명하지 않는다.