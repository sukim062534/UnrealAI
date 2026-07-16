# 로컬 AI 대화 시스템 (Unreal 5.7 + llama.cpp) 설계 문서

작성일: 2026-07-16

## 1. 목표

Unreal Engine 5.7에서 로컬 llama.cpp 서버와 HTTP/JSON으로 통신하는 대화 시스템을 구현한다.
사용자가 위젯에 입력한 텍스트를 서버로 보내고, 받은 답변을 채팅 UI(ScrollBox)에 표시한다.
Blueprint에서도 재사용 가능하도록 노출한다.

## 2. 확정된 결정 사항

| 항목 | 결정 |
|---|---|
| API 형식 | OpenAI 호환 `POST /v1/chat/completions` (`messages` 배열, `stream:false`) |
| 응답 방식 | 전체 응답 대기 (스트리밍 없음) |
| UI 구현 | C++ 베이스 위젯(`UChatWidgetBase`) + 에디터 WBP 파생(`WBP_ChatWindow`) |
| 빌드 환경 | Visual Studio + UE 5.7 설치됨 (C++ 모듈 빌드 가능) |
| 모듈 이름 | `UnrealAI` (프로젝트명과 동일, Primary Game Module) |
| 버전 관리 | git 저장소 초기화 완료 (main 브랜치) |

## 3. 현재 프로젝트 상태 (실측)

- UE 5.7, **Blueprint 전용 프로젝트** — `Source/` 폴더 없음, C++ 미설정.
- `Content/` **완전히 비어 있음** (블루프린트/위젯 에셋 없음).
- 존재하는 것: `UnrealAI.uproject`, `Config/*.ini`, 자동 생성 폴더.
- git 저장소로 초기화됨 (`.gitignore`로 빌드/캐시 폴더 제외).

→ C++ 모듈을 새로 추가하고, 위젯 에셋은 에디터에서 생성해야 한다.

## 4. 생성/수정 파일

### A. 디스크에 직접 생성하는 C++ 파일

| 파일 | 경로 | 역할 |
|---|---|---|
| `UnrealAI.uproject` | 루트 (수정) | `Modules` 항목 추가 |
| `UnrealAI.Target.cs` | `Source/` | 게임 빌드 타겟 |
| `UnrealAIEditor.Target.cs` | `Source/` | 에디터 빌드 타겟 |
| `UnrealAI.Build.cs` | `Source/UnrealAI/` | 의존성: Core, CoreUObject, Engine, InputCore, HTTP, Json, JsonUtilities, UMG, Slate, SlateCore |
| `UnrealAI.h` / `.cpp` | `Source/UnrealAI/` | 모듈 진입점 (`IMPLEMENT_PRIMARY_GAME_MODULE`) |
| `ChatTypes.h` | `Source/UnrealAI/` | `ELlamaRole`, `FChatMessage`, 델리게이트 선언 |
| `LlamaChatClient.h/.cpp` | `Source/UnrealAI/` | HTTP/JSON 통신 |
| `ChatWidgetBase.h/.cpp` | `Source/UnrealAI/` | 위젯 로직 베이스 |

### B. 에디터 안에서 만드는 에셋 (단계별 가이드 제공)

| 에셋 | 위치 | 방법 |
|---|---|---|
| `WBP_ChatWindow` | `Content/UI/` | `UChatWidgetBase` 상속 위젯 블루프린트. ScrollBox/입력창/전송버튼 배치 및 `BindWidget` 이름 매칭 |

## 5. 데이터 모델 — `ChatTypes.h`

- `UENUM(BlueprintType) ELlamaRole { System, User, Assistant }`
- `USTRUCT(BlueprintType) FChatMessage { ELlamaRole Role; FString Content; }`
  - 역할 <-> OpenAI role 문자열("system"/"user"/"assistant") 변환 헬퍼 포함.
- 대화 기록: `TArray<FChatMessage> History`.

## 6. 통신 계층 — `ULlamaChatClient` (UObject, BlueprintType)

프로퍼티 (EditAnywhere, BlueprintReadWrite):
- `ServerUrl` (기본 `http://127.0.0.1:8080`)
- `ModelName` (기본 `"gemma"` — llama.cpp는 로드된 모델을 사용하므로 라벨 용도)
- `SystemPrompt` (선택, 있으면 History 맨 앞 System 메시지로 주입)
- `Temperature` (기본 0.7), `MaxTokens` (기본 512)

메서드:
- `SendMessage(FString UserText)` — BlueprintCallable
  1. 진행 중이면 무시(중복 전송 방지 `bRequestInProgress`).
  2. History에 User 메시지 추가.
  3. `TJsonWriter`로 `{model, messages:[{role,content}...], stream:false, temperature, max_tokens}` 직렬화. SystemPrompt가 있으면 messages 선두에 삽입.
  4. `FHttpModule`로 `POST {ServerUrl}/v1/chat/completions`, `Content-Type: application/json`.
  5. 응답에서 `choices[0].message.content` 추출 → History에 Assistant 메시지 추가.
- `ClearHistory()`, `GetHistory()` — BlueprintCallable.

델리게이트 (BlueprintAssignable, Dynamic Multicast):
- `OnMessageReceived(FChatMessage Message)` — 성공.
- `OnRequestFailed(FString Error)` — 실패/타임아웃/파싱 오류.
- (선택) `OnRequestStarted()` — UI 대기 상태 표시용.

## 7. UI 계층 — `UChatWidgetBase` (UUserWidget)

`BindWidget` 참조:
- `UScrollBox* MessageScrollBox`
- `UEditableTextBox* InputTextBox`
- `UButton* SendButton`

동작:
- `NativeConstruct`에서 `ULlamaChatClient` 인스턴스 생성, 델리게이트 바인딩, 버튼/텍스트 커밋 이벤트 바인딩.
- **Enter 전송**: `InputTextBox->OnTextCommitted`에서 `ETextCommit::OnEnter`일 때만 전송.
- 전송 시: 입력 텍스트를 사용자 메시지로 UI에 추가 → 입력창 비움 → `Client->SendMessage`.
- `OnMessageReceived`: AI 메시지를 UI에 추가.
- `OnRequestStarted`/완료: 전송 버튼 활성/비활성 토글.
- 메시지 표시: 역할별로 정렬/색을 달리한 `UTextBlock`을 ScrollBox에 동적 추가 후 `ScrollToEnd()`.
  - 초기 구현은 단순 좌(AI)/우(User) 정렬 TextBlock. 말풍선 등 정교한 디자인은 WBP에서 개선.
- `OnRequestFailed`: 오류 메시지를 시스템 라인으로 UI에 표시.

## 8. 에러 처리

- HTTP 연결 실패(`bWasSuccessful=false`) → `OnRequestFailed("연결 실패")`.
- HTTP 상태코드 != 200 → 상태코드와 본문 일부 포함한 오류.
- JSON 파싱 실패 또는 `choices` 없음 → 파싱 오류 메시지.
- 요청 진행 중 재전송 차단.

## 9. 테스트 / 검증

- llama.cpp 서버 실행 상태에서 에디터로 위젯을 뷰포트에 띄우고 실제 왕복 확인.
- 서버 미실행 시 UI에 실패 메시지가 표시되는지 확인.
- Enter 키 및 전송 버튼 양쪽 동작 확인.
- 대화 기록이 누적되어 문맥이 유지되는지 확인(여러 턴).

## 10. 범위 밖 (YAGNI)

- 토큰 스트리밍(추후 확장 가능하도록 델리게이트 구조는 유지).
- 대화 저장/불러오기(디스크 영속화).
- 다중 세션/멀티 캐릭터.
