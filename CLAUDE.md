# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 빌드

```bash
# CMake 빌드 (C++17, 최소 CMake 3.15 필요)
cmake -B build
cmake --build build

# 실행 파일 위치: build/Debug/semi_dp.exe 또는 build/Release/semi_dp.exe
```

Visual Studio에서는 `DataPersistence.slnx`를 열어 빌드 가능 (x64/x86 지원).

빌드 후 `data/` 폴더가 실행 파일 디렉토리로 자동 복사된다 (CMake post-build 단계).

별도의 테스트 프레임워크는 없으며, `src/main.cpp`가 모든 CRUD 기능을 검증하는 데모 겸 통합 테스트 역할을 한다.

## 아키텍처

반도체 제조 공정 데이터를 JSON 파일로 영속 관리하는 C++ 레이어. 외부 DB 없이 `data/` 디렉토리의 세 JSON 파일에 직접 저장한다.

### 세 개의 Manager 클래스 (Manager Pattern)

| 클래스 | 데이터 파일 | 역할 |
|---|---|---|
| `InventoryManager` | `data/inventory.json` | 샘플 재고 및 제품 사양 관리 |
| `OrderManager` | `data/orders.json` | 고객 주문 관리 (`ORD-YYYYMMDD-XXXX` 자동 번호) |
| `ProductionManager` | `data/production.json` | 생산 큐 및 진행 상태 관리 (`PROD-YYYYMMDD-XXXX` 자동 번호) |

### 데이터 흐름

```
OrderManager (주문 생성)
    ↓
ProductionManager (생산 큐 등록 → 진행 → 완료)
    ↓
InventoryManager (재고 수량 반영)
```

### 상태 전이

- **주문(Order):** `pending` → `in_progress` → `shipped` | `cancelled`
- **생산(Production):** `waiting` → `in_production` → 완료 시 레코드 삭제
  - `waiting` 상태만 취소(삭제) 가능

### 직렬화

모든 구조체에 `to_json()` / `from_json()` 함수가 정의되어 있으며 nlohmann/json을 통해 처리된다. 타임스탬프는 ISO 8601 형식(`YYYY-MM-DDTHH:MM:SS`).

### 코드 구성

- `src/DataPersistence.h` — 구조체 및 Manager 클래스 선언 전체
- `src/DataPersistence.cpp` — Manager 구현 + JSON 직렬화/역직렬화
- `src/main.cpp` — 전체 CRUD 흐름을 보여주는 데모 (한국어 샘플 데이터 사용)
- `include/nlohmann/` — 헤더 온리 JSON 라이브러리 (v3.11.3)
