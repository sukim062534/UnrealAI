# WBP_ChatWindow 채팅 UI (에디터 가이드)

C++ 코드(모듈, `ULlamaChatClient`, `UChatWidgetBase`)와 **위젯 에셋 `Content/UI/WBP_ChatWindow`까지
자동 생성·검증 완료**되었습니다. 남은 건 이 창을 화면에 띄우는 것뿐입니다.

> ✅ `WBP_ChatWindow`는 `ChatWidgetBase`를 상속하며, 다음이 이미 구성되어 있습니다:
> - 전체 화면 **어두운 배경**(`#14161F`)
> - **`MessageScrollBox`**(대화 영역, 공간 채움)
> - 하단 입력줄: **`InputTextBox`**(힌트: "메시지를 입력하세요...") + **`SendButton`**("전송")
> - 세 위젯 모두 C++ `BindWidget`에 정상 연결됨(재컴파일 시 경고 없음 확인).
>
> **말풍선 스타일**은 C++에서 자동 렌더됩니다: 사용자=인디고 우측, AI=슬레이트+청록 아웃라인 좌측,
> 시스템/오류=가운데.

## 사전 준비

1. `UnrealAI.uproject` 더블클릭으로 에디터 실행 (C++ 모듈이 로드됨).
2. llama.cpp 서버가 `http://127.0.0.1:8080`에서 실행 중인지 확인.

## 1단계: (선택) 위젯 커스터마이즈

`Content/UI/WBP_ChatWindow`를 더블클릭하면 Designer에서 배치를 확인·수정할 수 있습니다.
바로 써도 되고, 배경색/여백/입력창 스타일을 취향대로 바꿔도 됩니다.

> 직접 처음부터 만들고 싶다면: `Content/UI` 우클릭 → User Interface → Widget Blueprint →
> Parent Class에 `ChatWidgetBase` 선택. 위젯 이름을 `MessageScrollBox`/`InputTextBox`/`SendButton`으로
> **철자·대소문자까지 정확히** 맞춰야 바인딩됩니다.

## 2단계: (선택) 서버 주소/시스템 프롬프트 설정

`WBP_ChatWindow` Details 패널(그래프 아님, 위젯 자체 선택 상태의 Class Defaults) 또는
Graph 탭의 Class Defaults에서:
- **Server Url**: 기본 `http://127.0.0.1:8080` (다르면 변경)
- **System Prompt**: 예) "너는 친절한 한국어 도우미야." (비워도 됨)

> AI/시스템 프롬프트 관련 값은 `WBP_ChatWindow`를 열고 Details의 Class Defaults에서 설정합니다.

## 3단계: 화면에 띄우기 (Level Blueprint)

1. 툴바 **Blueprints → Open Level Blueprint**.
2. **Event BeginPlay** 노드에서:
   - **Create Widget** 노드 추가 → Class = `WBP_ChatWindow`.
   - Create Widget의 Return Value → **Add to Viewport**.
   - **Get Player Controller** → **Set Input Mode UI Only** (In Widget To Focus에 위 위젯 연결 가능).
   - **Get Player Controller** → **Set Show Mouse Cursor = true**.
3. Compile, Save.

## 4단계: 실행 및 검증

1. 툴바 **Play**.
2. 입력창에 "안녕" 입력 후 **Enter** → "나: 안녕" 표시, 잠시 후 "AI: ..." 응답.
3. 전송 버튼 클릭으로도 전송되는지 확인.
4. 서버를 끄고 다시 보내면 "[오류] 서버 연결 실패..." 표시 확인.
5. 여러 번 주고받으며 문맥이 유지되는지 확인 (History 누적).

## 문제 해결

| 증상 | 원인/해결 |
|---|---|
| 위젯 컴파일 시 "BindWidget" 에러 | 위젯 이름이 C++와 불일치. 이름 정확히 맞추기 |
| Parent Class에 ChatWidgetBase 안 보임 | C++ 빌드가 안 됨/에디터가 구버전. 에디터 껐다 `.uproject`로 재실행 |
| 응답이 안 옴 | llama.cpp 서버 미실행 또는 포트 다름. Server Url 확인 |
| 한글 깨짐 | 폰트가 한글 미지원. TextBlock 폰트를 한글 지원 폰트로 |
