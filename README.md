# UE5 Multiplayer Number Baseball Game

UE5 C++ 기반의 멀티플레이어 숫자야구 게임 프로젝트입니다.  
서버 권위 설계, RPC 통신, 플레이어 상태 복제를 활용하여 정밀한 네트워크 동기화를 구현했습니다. 타이머 제한 없이 플레이어가 유효한 숫자를 입력할 때마다 턴이 교대되는 방식으로 작동합니다.

---

## 파일 구조

```
Source/HW09/
├── HW09GameModeBase.h / .cpp      # 핵심 서버 로직 (턴 제어 및 판정)
├── HW09PlayerState.h  / .cpp      # 플레이어별 상태 (시도 횟수 복제)
├── HW09PlayerController.h / .cpp  # RPC 허브 및 위젯 관리
├── HW09ChatWidget.h   / .cpp      # 입력 및 채팅 입출력 UI
└── HW09ResultWidget.h / .cpp      # 게임 결과 공지 UI
```

---

## 클래스별 역할 및 핵심 로직

### 1. GameModeBase
게임의 규칙, 정답 관리, 승패 판정 및 턴 제어를 담당하는 핵심 클래스입니다.

| 함수명 | 역할 |
|---|---|
| `GenerateSecretNumbers()` | 1~9 사이의 중복 없는 3자리 정답 생성 |
| `ValidateInput()` | 3자리, 숫자만, 0 제외, 중복 없음 검사 |
| `EvaluateGuess()` | 스트라이크, 볼, 아웃 판정 후 결과 문자열 반환 |
| `StartTurn()` | 활성 플레이어 인덱스 검증 및 해당 플레이어 턴 개시 공지 |
| `EndCurrentTurn()` | 유효 입력 처리 후 다음 활성 플레이어로 인덱스 전환 및 턴 시작 |
| `SubmitGuess()` | 턴 및 기회 확인, 입력 유효성 검사 후 판정 및 승패 체크 |
| `HandleWin()` / `HandleDraw()` | 승패 처리, 입력 전체 차단 및 5초 후 리셋 타이머 예약 |
| `ResetGame()` | 정답 재생성 및 모든 플레이어의 시도 횟수 초기화 후 재시작 |

#### 턴 흐름 아키텍처
```
BeginPlay
 └─ StartTurn()
       ├─ SyncInputState()      // 활성 플레이어만 입력 활성화 (나머지 차단)
       └─ BroadcastMessage()    // 현재 차례 플레이어 알림 공지

SubmitGuess() (플레이어 입력 시)
 ├─ 현재 턴 플레이어 및 남은 기회 검증
 ├─ ValidateInput() (유효하지 않으면 기회 차감 없이 재입력 유도)
 ├─ IncrementAttempt() + MarkActedThisTurn()
 ├─ BroadcastMessage()    // 입력 값 및 판정 결과 중계
 ├─ 3스트라이크 달성 시 ──> HandleWin()
 └─ 정답 실패 시 ─> 모든 플레이어 기회 소진? HandleDraw() : EndCurrentTurn()
```

### 2. PlayerState
플레이어 개개인의 게임 상태를 저장하며, 서버에서 클라이언트로 안전하게 복제됩니다.
* `AttemptCount`: 현재 시도 횟수 (복제)
* `MaxAttemptCount`: 최대 시도 횟수 = 3 (복제)
* `bActedThisTurn`: 이번 턴 입력 완료 여부 플래그 (복제)

### 3. PlayerController
서버와 클라이언트 간의 통신 가교 역할을 하며 로컬 UI를 생성하고 제어합니다.

| RPC 함수명 | 통신 방향 | 역할 |
|---|---|---|
| `Server_SubmitGuess` | 클라이언트 ➡️ 서버 | 입력 상자의 숫자를 서버로 제출 |
| `Client_ReceiveMessage` | 서버 ➡️ 클라이언트 | 로컬 채팅 로그 UI에 메시지 텍스트 추가 |
| `Client_ShowResultWidget` | 서버 ➡️ 클라이언트 | 승리 및 무승부 결과 공지 위젯 표시 |
| `Client_SetInputEnabled` | 서버 ➡️ 클라이언트 | 현재 턴 여부에 따라 로컬 입력창 활성 및 비활성 |

---

## UI 위젯 및 바인딩 요구사항

언리얼 위젯 제작 시, C++의 바인딩 매크로와 매핑되도록 컴포넌트의 이름을 아래 표와 완전히 일치시켜야 합니다.

| C++ 클래스 | 권장 블루프린트 명 | 필수 바인딩 위젯 컴포넌트 이름 |
|---|---|---|
| `UHW09ChatWidget` | `WBP_HW09Chat` | `ChatScrollBox`<br>`InputBox`<br>`SendButton` (선택 사항) |
| `UHW09ResultWidget` | `WBP_HW09Result` | `ResultText` |

---

## 에디터 및 프로젝트 설정 순서

1. **블루프린트 클래스 생성** C++ 클래스를 우클릭하여 각각 블루프린트 서브 클래스를 생성합니다.
   * `AHW09GameModeBase` ➡️ `BP_HW09GameModeBase`
   * `AHW09PlayerController` ➡️ `BP_HW09PlayerController`

2. **UI 컴포넌트 이름 맞추기** `WBP_HW09Chat`, `WBP_HW09Result` 위젯 블루프린트를 열고 계층 구조의 컴포넌트 이름을 위 바인딩 테이블에 맞춘 후 컴파일합니다.

3. **플레이어 컨트롤러에 위젯 등록** `BP_HW09PlayerController`를 열어 디테일 패널의 UI 카테고리에서 클래스를 할당합니다.
   * `Chat Widget Class` ➡️ `WBP_HW09Chat`
   * `Result Widget Class` ➡️ `WBP_HW09Result`

4. **월드 세팅 지정** 레벨의 월드 세팅에서 게임모드를 오버라이드합니다.
   * `GameMode Override` ➡️ `BP_HW09GameModeBase`
   * 하위의 `Player Controller Class` ➡️ `BP_HW09PlayerController`

5. **멀티플레이 네트워크 테스트** * 플레이 버튼 옆 옵션 클릭 후 플레이어 수를 2 이상으로 설정합니다.
   * 넷 모드를 릿슨 서버 혹은 클라이언트로 설정 후 테스트를 진행합니다.

---

## 게임 규칙

* **턴제 진행**: 플레이어들은 순서대로 돌아가며 턴을 부여받습니다.
* **입력 권한**: 자신의 턴인 플레이어만 입력 박스가 활성화되며, 나머지 플레이어는 입력이 잠금 처리됩니다.
* **유효성 검사**: 규칙에 어긋난 입력(문자 포함, 중복 숫자, 3자리 미만, 0 포함)은 기회를 차감하지 않으며 시스템 안내 후 재입력을 요구합니다.
* **턴 교대**: 유효한 3자리 숫자를 제출하여 판정이 끝나면 턴이 즉시 다음 플레이어에게 교대됩니다.
* **한정된 기회**: 각 플레이어에게는 총 3번의 입력 시도 기회가 주어집니다. 기회를 모두 소진한 플레이어의 턴은 자동으로 건너뜁니다.
* **게임 종료 조건**:
  * **승리**: 3스트라이크를 맞힌 플레이어가 나오는 즉시 해당 플레이어의 승리로 종료됩니다.
  * **무승부**: 모든 참여 플레이어가 3번의 기회를 모두 소진할 때까지 정답자가 없으면 무승부 처리됩니다.
* **자동 리셋**: 게임 종료 결과 UI가 화면에 공지된 후, 5초의 대기 시간을 거쳐 게임이 자동으로 리셋되며 새 정답과 함께 다음 판이 시작됩니다.