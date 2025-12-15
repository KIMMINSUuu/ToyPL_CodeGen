# ToyPL Code Generator

ToyPL 언어의 소스 코드를 스택 기반 가상 머신 명령어로 변환하는 목적코드 생성기

---

## 목차

- [개요](#개요)
- [빌드 및 실행](#빌드-및-실행)
- [가상 머신 구조](#가상-머신-구조)
- [명령어 집합](#명령어-집합)
- [코드 생성 규칙](#코드-생성-규칙)
- [예제](#예제)

---

## 개요

ToyPL 컴파일러의 백엔드 구현. AST를 입력받아 스택 기반 가상 머신의 목적코드를 생성한다.

### 파일 구성

| 파일 | 설명 |
|------|------|
| `toypl.l` | 어휘 분석기 (Flex) |
| `toypl.y` | 구문 분석기 (Bison) |
| `ast.h/ast.c` | AST 구조 및 관리 |
| `codegen.h/codegen.c` | 목적코드 생성기 |
| `parser_types.h` | 파서 타입 정의 |

### 주요 기능

- 스택 기반 가상 머신 코드 생성
- 간접 주소 지정 방식 (indirect addressing)
- 심볼 테이블 관리
- 제어 흐름 처리 (if-then-else, while)
- 자동 레이블 생성

---

## 빌드 및 실행

### 빌드

```bash
make
```

### 실행

```bash
./toypl <소스파일.toypl>
```

### 정리

```bash
make clean
```

---

## 가상 머신 구조

### 메모리

```
┌─────────────────┐
│   CODE Memory   │  ← 명령어
├─────────────────┤
│  STORE Memory   │  ← 데이터, 스택
└─────────────────┘
```

### 레지스터

- **PC** (Program Counter): 현재 명령어 주소
- **SP** (Stack Pointer): 스택 최상단 위치

범용 레지스터 없음. 모든 연산은 스택 기반.

---

## 명령어 집합

### 메모리 연산

| 명령어 | 설명 | 동작 |
|--------|------|------|
| `ldc v` | Load Constant | `SP++; STORE[SP] = v` |
| `ldo a` | Load Offset | `SP++; STORE[SP] = STORE[a]` |
| `sro a` | Store Offset | `STORE[a] = STORE[SP]; SP--` |
| `ind` | Indirect Load | `STORE[SP] = STORE[STORE[SP]]` |
| `sto` | Indirect Store | `STORE[STORE[SP-1]] = STORE[SP]; SP -= 2` |

### 산술 연산

| 명령어 | 설명 | 동작 |
|--------|------|------|
| `add` | 덧셈 | `STORE[SP-1] = STORE[SP-1] + STORE[SP]; SP--` |
| `sub` | 뺄셈 | `STORE[SP-1] = STORE[SP-1] - STORE[SP]; SP--` |
| `mul` | 곱셈 | `STORE[SP-1] = STORE[SP-1] * STORE[SP]; SP--` |
| `div` | 나눗셈 | `STORE[SP-1] = STORE[SP-1] / STORE[SP]; SP--` |
| `neg` | 부호 반전 | `STORE[SP] = -STORE[SP]` |

### 비교 연산

| 명령어 | 설명 |
|--------|------|
| `equ` | 같음 |
| `neq` | 다름 |
| `grt` | 큼 |
| `les` | 작음 |
| `geq` | 크거나 같음 |
| `leq` | 작거나 같음 |

### 제어 흐름

| 명령어 | 설명 |
|--------|------|
| `ujp a` | 무조건 분기 |
| `fjp a` | 거짓이면 분기 |

### 입출력

| 명령어 | 설명 |
|--------|------|
| `in` | 입력 |
| `out` | 출력 |
| `stp` | 종료 |

---

## 코드 생성 규칙

### 변수와 수식

```
codeL(x)        ≡ ldc ρ(x)              // 변수 주소
codeR(x)        ≡ codeL(x); ind         // 변수 값
codeR(c)        ≡ ldc c                 // 상수
codeR(e1 + e2)  ≡ codeR(e1); codeR(e2); add
codeR(-e)       ≡ codeR(e); neg
```

### 문장

```
code(x = e)     ≡ codeL(x); codeR(e); sto
code(st1; st2)  ≡ code(st1); code(st2)
```

### 제어문

**if-then:**
```
code(if e then st) ≡
    codeR(e); fjp l; code(st); l:
```

**if-then-else:**
```
code(if e then st1 else st2) ≡
    codeR(e); fjp l1; code(st1); ujp l2; l1: code(st2); l2:
```

**while:**
```
code(while e do st) ≡
    l1: codeR(e); fjp l2; code(st); ujp l1; l2:
```

---

## 예제

### simple_test.toypl

```pascal
program simple;
var
    a, b, c : int;
begin
    read(a, b);
    c := a + b;
    write(c)
end.
```

**생성된 코드:**

```
in          # 입력
ldc 0       # a 주소
sto         # a에 저장
in          # 입력
ldc 1       # b 주소
sto         # b에 저장
ldc 2       # c 주소
ldc 0       # a 주소
ind         # a 값 로드
ldc 1       # b 주소
ind         # b 값 로드
add         # 덧셈
sto         # c에 저장
ldc 2       # c 주소
ind         # c 값 로드
out         # 출력
stp         # 종료
```

### test.toypl

종합 테스트 프로그램. 다음 기능 포함:

- 변수 선언 (int, real, bool)
- 산술 연산, 복합 수식
- 조건문 (if-then-else)
- 반복문 (while)
- 입출력 (read, write)

---

## 구현 특징

### 간접 주소 지정

변수 접근 시 간접 주소 지정 방식 사용:

- 변수 값 읽기: `ldc address; ind`
- 변수에 저장: `ldc address; codeR(expr); sto`

### 심볼 테이블

- 변수명, 타입(INT/REAL/BOOL), 메모리 주소 관리
- 선언 순서대로 주소 할당 (0, 1, 2, ...)

### 레이블 생성

- if-then-else: L0 (else), L1 (end)
- while: L2 (start), L3 (end)
- 고유한 레이블 번호 자동 생성

### 출력

**콘솔:**
- AST 구조 (preorder 순회)
- 심볼 테이블
- 생성된 코드

**파일:**
- 입력 파일명에 `.code` 확장자 추가
- 예: `test.toypl` → `test.toypl.code`

---

## 기술 스택

- Flex (어휘 분석)
- Bison (구문 분석)
- C (코드 생성기)
- Make (빌드)

---

## License

MIT License

---

## Author

KIMMINSU
GitHub: [@KIMMINSUuu](https://github.com/KIMMINSUuu)
