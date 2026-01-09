# Embedded Linux C Project Skeleton (CMake + CTest)

> 작성 기준일: 2026-01-09 (Asia/Seoul)

이 저장소는 **임베디드 리눅스(C99)** 환경에서 바로 빌드/실행/테스트까지 가능한 “설계용 스켈레톤”입니다.  
핵심 목표는 다음 4가지입니다.

- **폐쇄형(Closed) 계층 아키텍처** 기반으로 모듈 경계/역할을 명확히 유지
- CMake에서 **엔트리(예제/테스트) 자동 수집** + 빌드/설치 규칙 일관화
- CTest를 활용한 **테스트 자동 등록/라벨링/타임아웃/의존성** 지원
- 타깃(NFS/보드)에 설치 후에도 **설치 트리에서 그대로 CTest 실행** 가능하도록 파일 생성

---

## 1) 빠른 시작

### 1.1 호스트(PC) 네이티브 빌드 (예: Ubuntu)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/bin/debug/prj_main /dev/ttyS1
```

### 1.2 테스트 실행 (호스트)

```bash
ctest --test-dir build -V
# 라벨로 필터 (예: RA 계열만)
ctest --test-dir build -L ra -V
```

### 1.3 크로스 컴파일(ARM) 구성 예시

```bash
cmake -S . -B _arm_linux_build/Debug \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE=arm_none_linux_gnuabi.cmake \
  -DCMAKE_INSTALL_PREFIX=/nfs/your/path \
  -DUSE_ARM_TOOLCHAIN=ON
cmake --build _arm_linux_build/Debug
cmake --build _arm_linux_build/Debug --target install
```

> 제공된 스크립트: `_arm_make_cmd`, `_build_cmd`, `_install_cmd` 등 참고.

---

## 2) 디렉토리 구조

주요 파일/디렉토리는 아래와 같습니다.

```text
.gitignore
CMakeLists.txt
_build_cmd
_clean_cmd
_distclean_cmd
_install_cmd
_arm_make_cmd
arm_linux_gnueabi.cmake
arm_none_linux_gnuabi.cmake
cmake/run_ctest.sh.in
example/add_uart_main.c
example/uart_basic_main.c
example/uart_cli_main.c
include/prj_add_engine.h
include/prj_app_mgr.h
include/prj_types.h
include/prj_uart.h
src/engine/add_engine.c
src/main.c
src/manager/app_mgr.c
src/ra/uart_ra.c
src/resource/uart_res_posix.c
test/engine/t_add_engine_main.c
test/ra/t_uart_ra_main.c
test/ra/t_uart_ra_main.c.cmake
test/ra/uart_res_mock.c
```

### 2.1 레이어(계층)별 코드 위치

- **Client/App(진입점)**: `src/main.c`
- **Manager (정책/흐름/CLI)**: `src/manager/app_mgr.c`
- **Engine (도메인 로직)**: `src/engine/*`
- **RA(Resource Access, 프레임/요청 단위 API)**: `src/ra/*`
- **Resource (OS/드라이버 의존 구현)**: `src/resource/*`
- **Example 엔트리**: `example/*_main.c`
- **Test 엔트리**: `test/**/t_*_main.c`
- **Mock(Resource 대체)**: `test/ra/uart_res_mock.c`

---

## 3) 아키텍처 설명 (Closed Architecture)

기본 호출 흐름은 다음 형태를 지향합니다.

```text
[Client / main]
      |
      v
[Manager]  - 사용자 입력/상태/정책/조율(오케스트레이션)
      |
      v
[Engine]   - 순수 로직(검증/계산/상태 전이), IO 직접 접근 금지
      |
      v
[RA]       - 프레임/요청 단위의 접근 API(읽기/쓰기/파싱/포맷)
      |
      v
[Resource] - OS/드라이버/시스템콜/장치 접근(tty, socket 등)
```

### 3.1 이 스켈레톤에서의 예

- `app_mgr`(Manager)가 CLI를 제공하고 필요 시
  - `add_engine`(Engine)로 계산 수행
  - `uart_ra`(RA)로 UART 읽기/쓰기/타임아웃 설정 수행
- `uart_ra`는 내부에서 `uart_res_posix`(Resource)를 통해 `open/read/write/termios`를 처리합니다.
- 테스트에서는 `uart_res_posix` 대신 `uart_res_mock`로 교체하여 **장치 없이도 RA 테스트**가 가능하도록 구성합니다.

---

## 4) 빌드 스크립트(루트의 *_cmd) 사용법

루트에 있는 스크립트들은 “현장/팀 환경에서 자주 치는 커맨드” 단축용입니다.

- `_arm_make_cmd [Debug|Release]`  
  - CMake configure(생성) 단계 실행 (크로스 컴파일 옵션 포함 예시)
- `_build_cmd [Debug|Release]`  
  - 빌드 실행 (`cmake --build <빌드디렉토리>`)
- `_clean_cmd [Debug|Release]`  
  - `clean` 타깃
- `_distclean_cmd [Debug|Release]`  
  - `distclean` 타깃(빌드 디렉토리 제거)
- `_install_cmd [Debug|Release]`  
  - `install` 타깃

> `_arm_make_cmd` 내 `INSTALL_DIR`은 NFS 경로 예시이므로 프로젝트에 맞게 수정하세요.

---

## 5) CMakeLists.txt 설계 포인트 & 사용법

이 CMake는 “엔트리 자동 수집 + 테스트 자동 등록 + 설치 트리 테스트 실행”을 중심으로 구성됩니다.

### 5.1 주요 옵션

- `BUILD_EXAMPLES` (기본 ON)  
  `example/*_main.c` 엔트리 빌드
- `BUILD_TESTS` (기본 ON)  
  `test/**/t_*_main.c` 엔트리 빌드 + `enable_testing()`
- `CTEST_AUTO_ADD` (기본 ON)  
  타깃 이름이 `t_`로 시작하면 자동으로 `add_test()` 등록
- `CTEST_NAME_MODE=target|path` (기본 target)  
  - `target`: 테스트 이름 = 타깃명(예: `t_uart_ra_main`)
  - `path`: 테스트 이름 = 소스 상대경로 기반(예: `test/ra/t_uart_ra`)
- `UNIQUE_TARGET_NAME_BY_PATH`  
  동일 stem이 다른 디렉토리에 있을 때 충돌 회피(경로 해시 suffix)
- `ENTRY_SIDECAR_CONFIG` (기본 ON)  
  엔트리 파일 옆의 사이드카(예: `t_xxx_main.c.cmake`)를 자동 include
- `ENTRY_LINK_SRC_COMMON` (기본 ON)  
  `src/`의 공통 소스(`*_main.c` 제외)를 예제/테스트에 함께 링크
- `ENTRY_EXCLUDE_SRC_COMMON_FOR_TEST_RA` (기본 ON)  
  RA 테스트에서 실제 resource 구현이 끼어들어 mock과 **중복 심볼**이 나는 것을 방지하기 위한 필터
- `INSTALL_SPLIT_TREE` (기본 ON)  
  설치 트리를 app/examples/tests로 분리(타깃 배포에 유리)
- `INSTALL_CTEST_FILES` (기본 ON)  
  설치 트리에서 바로 CTest를 돌릴 수 있도록 `CTestTestfile.cmake` 생성/설치
- `USE_ARM_TOOLCHAIN` (기본 OFF)  
  가이드용 옵션입니다. 실제 크로스 컴파일은 **configure 시점에**
  `-DCMAKE_TOOLCHAIN_FILE=...` 를 주는 방식이 정석입니다.

### 5.2 엔트리 자동 수집 규칙

- 예제/테스트는 **파일명 패턴**으로 엔트리를 인식합니다.
  - 예제: `example/*_main.c` → `ex_<stem>` 실행파일 생성
  - 테스트: `test/**/t_*_main.c` → `t_<stem>` 실행파일 생성
- 같은 디렉토리의 나머지 `.c` 파일은 해당 엔트리 타깃에 자동 포함됩니다.
- `src/`의 공통 소스는(옵션에 따라) 엔트리 타깃에 자동 링크됩니다.

### 5.3 사이드카(Entry Sidecar)로 엔트리별 옵션 주기

엔트리 파일 옆에 `<entry>.cmake` 형태로 파일을 두면 그 엔트리에만 설정을 주입할 수 있습니다.

예: `test/ra/t_uart_ra_main.c.cmake`

- `ENTRY_EXTRA_SOURCES`: 추가 소스 포함
- `ENTRY_EXTRA_GROUPS`: preset 그룹 사용(아래)
- `ENTRY_TEST_ARGS / ENV / TIMEOUT / LABELS / WORKDIR ...`: CTest 속성 지정

### 5.4 preset 그룹(ENTRY_EXTRA_GROUPS)

사이드카에서 소스 나열을 줄이기 위한 기본 그룹(디렉토리 기반 glob 수집)입니다.

- `util_base`  : `src/util/**/*.c` (없으면 무시)
- `engine_min` : `src/engine/**/*.c`

---

## 6) CTest 사용법 (호스트)

### 6.1 전체 테스트

```bash
ctest --test-dir build -V
```

### 6.2 라벨 필터

CMake는 엔트리 경로를 보고 기본 라벨을 추론합니다.

- `test/ra/*`     → `ra`, `all`
- `test/engine/*` → `engine`, `all`
- 그 외          → `other`, `all`

```bash
ctest --test-dir build -L ra -V
ctest --test-dir build -L engine -V
```

### 6.3 테스트 이름 모드

```bash
cmake -S . -B build -DCTEST_NAME_MODE=path
ctest --test-dir build -N
```

### 6.4 사이드카에서 지정 가능한 주요 속성(일부)

- `ENTRY_TEST_ARGS`, `ENTRY_TEST_ENV`, `ENTRY_TEST_TIMEOUT`
- `ENTRY_TEST_LABELS`, `ENTRY_TEST_WORKING_DIRECTORY`
- `ENTRY_TEST_RESOURCE_LOCK` (동일 자원 테스트 동시 실행 방지)
- `ENTRY_TEST_DEPENDS` (테스트 이름 기반)
- `ENTRY_TEST_DEPENDS_TARGET` (타깃명 기반 → 최종 단계에서 테스트 이름으로 변환)

---

## 7) 설치(install) 트리에서 CTest 실행 (타깃/보드/NFS)

`INSTALL_SPLIT_TREE=ON`일 때 설치 구조는 다음과 같습니다.

```text
<prefix>/
  app/bin/<debug|release>/prj_main[_BUILD_NUMBER]
  examples/<debug|release>/ex_...
  tests/<debug|release>/
    run_ctest.sh
    CTestTestfile.cmake
    ra/CTestTestfile.cmake + t_... 바이너리들
    engine/...
    integration/...
    other/...
```

### 7.1 실행

```bash
cd <prefix>/tests/debug
./run_ctest.sh -V
./run_ctest.sh -L ra -V
```

> `run_ctest.sh`는 기본적으로 `/data/ctest`에 CMake(CTEST 포함)가 설치되어 있다는 가정이 있습니다.  
> 타깃 환경에 맞게 `CTEST_BASE`를 수정하세요.

---

## 8) 예제/테스트 엔트리 요약

### 8.1 examples

- `uart_basic_main.c` : UART 기본 확인용
- `uart_cli_main.c`   : CLI 기반 TX/RX/timeout
- `add_uart_main.c`   : Engine 계산 결과를 UART로 전송

### 8.2 tests

- `test/engine/t_add_engine_main.c` : Engine 단위 테스트
- `test/ra/t_uart_ra_main.c`        : RA 단위 테스트(리소스 mock 사용)

---

## 9) 주의점

### 9.1 “multiple definition” 링크 에러(중복 심볼)

RA 테스트에서 `uart_res_posix.c`(실제 resource)와 `uart_res_mock.c`(mock)가 동시에 링크되면
`uart_res_open/close/...` 중복 정의로 링크 에러가 발생합니다.

이 스켈레톤은 이를 방지하기 위해:

- `ENTRY_EXCLUDE_SRC_COMMON_FOR_TEST_RA=ON` 기본값으로  
  `test/ra/*` 엔트리에는 `SRC_COMMON`을 자동 링크하지 않도록 필터를 둡니다.
- 필요한 소스는 사이드카에서 `ENTRY_EXTRA_SOURCES`로 선택적으로 넣습니다.

---

## 10) 확장 아이디어

- `src/util/` 추가 후 `util_base` 그룹 활용(로그/타이머/CRC/링버퍼 등)
- `test/integration/` 추가 후 `integration` 라벨 기반 스위트 구성
- UART 외 CAN/TCP/UDP Resource + RA 확장
- CI용 `ctest -T test` / `CTestConfig.cmake` 추가
