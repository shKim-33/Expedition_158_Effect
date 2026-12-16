# Personal C++ Header Guide

문서 작성일: 2026-06-19
주석 규칙 추가: 2026-09-11
구조 · 표현 기준 변경: 2026-12-21

이 문서는 기존 팀 코드를 일괄 변경하자는 기준이 아니다.
Codex와 내가 새 C++ 헤더를 작성하거나, 승인된 정리 작업에서 헤더 구조와 주석을 맞출 때 참고하는 개인 선호 규칙이다.

기준 예시는 `Client/Public/EffectInstancePool.h`다. 이 문서와 예시가 어긋나 보이면 예시를 먼저 따른다.

## 기본 도식

```cpp
// [1] 클래스 위: 이 클래스가 무엇을 하는지 한두 문장으로 쓴다.
class XxxEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(...)

public:
    // [2] 밖에서 쓰는 enum/struct/using은 매크로 바로 아래에 둔다.
    // 타입 위에는 언제, 무엇에 쓰는지 한 줄로 쓴다.
    struct PublicDesc
    {
        wstring name{};
        float duration{}; // 이름과 타입만으로 알 수 없는 것만 오른쪽에 쓴다

        // 여러 필드가 같은 설명을 나눠 가지면 묶음 위에 한 줄로 쓴다
        Vec3 worldPosition{};
        Quat worldRotation{};
    };

public:
    XxxEmitter(...);
    ~XxxEmitter() override;

public:
    // [3] 엔진 수명주기 override는 주석 없이 둔다.
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    HRESULT Render() override;

public:
    // [4] 이 클래스의 공개 동작. 부르는 쪽이 알아야 할 것을 선언 위에 쓴다.
    // 이름이 곧 설명인 함수에는 주석을 달지 않는다.
    HRESULT Do_Something();
    int Get_Value() const;

public: // 에디터, 디버그용
    // [5] 용도가 다른 공개 함수 묶음만 접근 지정자 옆에 짧게 표시한다.
    void Set_DebugEnabled(bool enabled);

protected:
    // [6] 파생 클래스가 쓰는 데이터와 hook. 데이터가 함수보다 먼저 온다.
    bool _ready{ false };
    void On_Something() override;

private:
    // [7] 내부 타입 → 상수 → 데이터 순서로 둔다. 타입이 상수를 쓰면 상수가 먼저 온다.
    enum class State : uint8
    {
        ...
    };

    static constexpr int kSomething{ 1 };

    int _value{};

private:
    // [8] 내부 함수. 관련된 것끼리 빈 줄로 나눈다.
    HRESULT Ready_Something();

public:
    // [9] Create / Clone / Free 같은 factory/lifecycle 꼬리 함수는 기존 관례대로 하단에 모은다.
    static Shared<XxxEmitter> Create(...);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};
```

## 구조 적용 원칙

- `//## Types::Public` 같은 구획 태그는 쓰지 않는다. 구획은 접근 지정자 블록과 빈 줄로 나눈다. 태그는 바로 아래 선언의 이름을 되풀이하는 경우가 많았고, 태그 이름을 해석하는 수고가 블록을 직접 읽는 수고보다 컸다.
- 용도가 다른 묶음만 `public: // 에디터, 디버그용`처럼 접근 지정자 옆에 짧게 표시한다.
- 접근 지정자(`public`, `protected`, `private`) 각각의 내부 기본 선언 순서는 `Types(enum/struct/using) -> Static Values/Constants -> Data/Variables -> Functions`다. 타입이 상수를 쓰면 상수가 먼저 온다.
- 전체 클래스 흐름은 `공개 타입 -> 생성자 · 수명주기 -> 공개 동작 -> 에디터 · 디버그용 -> protected -> private 타입 · 상수 · 데이터 -> private 함수 -> factory tail`을 따른다.
- 공개 enum/struct/using은 `GENERATED_*` 매크로 바로 아래에 둔다.
- 기존 헤더를 정리할 때 **데이터 멤버와 struct field의 순서는 바꾸지 않는다.** 생성자 초기화 순서, 집합 초기화, GPU 버퍼 레이아웃이 순서에 묶여 있다. 순서를 옮기는 것은 함수 선언과 타입 블록뿐이다.

## 주석 규칙

### 무엇을 남기는가

판정 기준은 "반복인가"가 아니라 **"이 파일을 처음 여는 사람이 이름과 타입만으로 복원할 수 있는가"** 다. 만든 사람 기준으로 판단하면 `*Block1` 같은 것이 반복이라는 이유로 잘려나간다.

- **남긴다**: 좌표계 해석, 패킹 규칙, 예외 조건, 정책 선택, 단위, 수명·소유권 계약, 파일 밖 불변식(HLSL `numthreads`, 직렬화 포맷), 호출 순서 제약, 부수효과
- **남긴다**: 이름이 동작을 배신하는 경우. `...SpeedScale` 인데 실제로는 더하는 값이면 반드시 적는다
- **지운다**: `Get_*` / `Ready_*` / `Bind_*` / `Is_*` 앞의 이름 반복 서술, 멤버 이름을 되풀이하는 trailing 주석
- **애매하면 남긴다.** 지운 주석은 되돌릴 원본이 없다

### 반복은 섹션 주석으로 접는다

여러 필드가 공유하는 규칙은 개별 trailing 대신 한 줄로 묶는다. 이때 **적용 대상을 이름으로 명시**한다. 빈 줄로만 경계를 잡으면 나중에 필드가 끼어들 때 조용히 틀려진다.

```cpp
// accelerationCurve* : 커브 키를 Vec4 두 개에 나눠 저장한다. 기본 필드가 키 0~3, *Block1 이 키 4~7 (최대 8키)
```

여러 줄을 접은 대가로 남기는 한 줄이므로, 이유까지 적어 친절하게 쓴다.

### 위치

| 선언 종류 | 위치 |
|---|---|
| 타입 (`enum class` / `struct` / `class`) | 선언 위 |
| 함수 | 선언 위 |
| `struct` field, enum 값 | 우측 trailing. 여러 필드를 묶는 설명은 묶음 위 |
| `class` 멤버 변수 | 선언 위 |

`class` 멤버와 함수를 위에 두는 이유는 정렬 cleanup 때 선언 주석이 같이 흔들리는 일을 줄이기 위해서다. `struct` field는 payload 값 설명이라 필드와 한 줄로 대응되는 편이 읽기 좋다.

예외: 선언이 여러 줄로 열리거나(`vector<T> keys{` 처럼) 100자를 넘으면 우측에 자리가 없으므로 위로 올린다.

### 표현

- **서술형 문장**으로 쓴다. `~한다`, `~이다`로 끝내고, 마지막 문장에는 마침표를 붙이지 않는다. 문장이 둘이면 사이에만 마침표를 둔다.

  ```cpp
  // 재생을 멈추고 대기 상태로 되돌린다. 지우지 않는다
  void Release(const EffectHandle& handle);
  ```

- **쉬운 한국어**로 쓴다. 코드에 없는 영어 조어(`payload`, `owner`, `runtime`, `lowering`, `authoring 값`)는 풀어 쓴다. 코드 식별자와 굳은 용어(`Trail`, `Ribbon`, `compute shader`, `cbuffer`, `SubUV`)는 그대로 둔다.
- 주어는 읽는 사람이다. "이 함수를 부르면 무슨 일이 생기는가", "이 값을 비워 두면 어떻게 되는가"에 답하는 문장을 쓴다. 구현 과정을 옮겨 적지 않는다.
- 길이가 문제면 어미가 아니라 **되풀이되는 맥락**을 걷어낸다. 어미를 잘라야 2~3자지만 반복되는 주어를 걷어내면 절반이 준다.
- doxygen(`///`, `@brief`, `@note`)은 쓰지 않는다. 문서 생성을 돌리지 않으므로 태그가 정보를 더하지 않는다.

### 열 정렬

- 그룹 경계는 빈 줄, 접근 지정자, 타입 선언, 중괄호 단독 줄이다.
- 그룹 안 모든 trailing 주석을 **들여쓰기와 무관하게** 한 열에 맞춘다. 정렬 열은 그룹 내 최장 코드 + 1이다.
- 상한은 **140칸**이다. 에디터 래핑 설정과 같은 값이다.
- 140칸을 넘으면 길이가 비슷한 하위 묶음으로 나눈다. 단 파일 순서상 줄이 엇갈려 지그재그가 되면 나누지 않고 한 열을 유지하고, 넘치는 줄은 예외로 둔다.
- 한 줄로 충분한 선언을 열 맞추려고 쪼개지 않는다. 선언이 원래 여러 줄이어야 하는 경우에만 `};` 에 주석을 단다.

> ReSharper 의 주석 정렬은 *같은 들여쓰기로 연속된 줄* 만 한 묶음으로 본다. 선언이 여러 줄로 걸치고 주석이 `};` continuation 에 붙는 형태에서 묶음이 갈라져 한 struct 안에 열이 여러 종류로 남는다. 이 저장소에는 그런 형태가 많아 ReSharper 정렬에 의존하지 않는다.

### 구획

- 필드 **6개 이상** 묶음은 `#pragma region <이름>` / `#pragma endregion` 으로 감싼다. 30필드짜리 패킹 블록은 접을 수 있어야 값이 크다.
- 6개 미만은 빈 줄로만 띄운다. region 두 줄이 오히려 손해다.
- 저장소 관례를 따른다: 열 0, 앞에 빈 줄, `endregion` 은 마지막 멤버 뒤. (`Engine/Public/Sound_Manager.h`, `Client/Public/Client_Constants.h` 참조)
- region 이 이름을 맡으므로 그 안 섹션 주석에서는 접두사를 되풀이하지 않는다.

## 공통

- 기존 주석 내용이 틀리지 않았다면 내용 재작성보다 위치, 분류, 정렬 개선을 우선한다. 단 영어 조어가 섞여 읽기 어려운 주석은 쉬운 한국어로 다시 쓴다.
- 정리 작업은 **주석을 제외한 코드가 바이트 단위로 동일한지** 확인하며 진행한다. 이 검사 하나가 코드가 주석 처리되거나 변형되는 사고를 다 잡는다. 선언 순서를 옮긴 커밋은 줄 집합이 같은지로 확인한다.
- 기존 팀 코드에 이 기준을 소급 적용하지 않는다. 새 코드나 명시적으로 승인된 헤더 정리 범위에서만 참고한다.
