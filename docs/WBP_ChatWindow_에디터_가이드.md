# WBP_ChatWindow 채팅 UI 만들기 (에디터 가이드)

C++ 코드(모듈, `ULlamaChatClient`, `UChatWidgetBase`)는 이미 빌드/테스트 완료되었습니다.
이제 눈에 보이는 채팅 창을 에디터에서 만듭니다. (위젯 블루프린트는 바이너리 에셋이라 코드로 생성 불가)

## 사전 준비

1. `UnrealAI.uproject` 더블클릭으로 에디터 실행 (C++ 모듈이 로드됨).
2. llama.cpp 서버가 `http://127.0.0.1:8080`에서 실행 중인지 확인.

## 1단계: 위젯 블루프린트 생성

1. Content Browser에서 `Content` 우클릭 → **New Folder** → 이름 `UI`.
2. `Content/UI` 안에서 우클릭 → **User Interface → Widget Blueprint**.
3. "Pick Parent Class" 창이 뜨면 상단 **All Classes** 검색에 `ChatWidgetBase` 입력 → 선택.
   (이 창이 안 뜨고 기본 UserWidget으로 만들어지면, 만든 뒤 File → Reparent Blueprint → `ChatWidgetBase` 선택)
4. 이름을 **`WBP_ChatWindow`** 으로 지정.

## 2단계: 위젯 배치 (BindWidget 이름 정확히 일치 — 중요)

`WBP_ChatWindow`를 더블클릭해 Designer 탭에서:

1. 왼쪽 Palette에서 **Canvas Panel**(기본 루트) 위에 **Vertical Box**를 드래그해 올림.
   - Vertical Box 선택 → Details의 Anchors를 **전체 채우기(우하단 프리셋)** 로, Offset 0.
2. Vertical Box 안에 순서대로:
   - **Scroll Box** 드래그 → 이름(좌상단 Hierarchy에서 더블클릭)을 정확히 **`MessageScrollBox`**
     - Details → Slot → **Size: Fill**, Vertical Alignment: Fill (대화가 위쪽 영역 전체 차지)
   - **Horizontal Box** 드래그 (하단 입력줄):
     - 안에 **Editable Text Box** → 이름 **`InputTextBox`**
       - Slot → **Size: Fill** (가로로 늘어나게)
       - Details → Hint Text: "메시지를 입력하세요..." (선택)
     - 안에 **Button** → 이름 **`SendButton`**
       - Button 안에 **Text** 위젯을 넣고 Text: "전송"

> ⚠️ 세 위젯의 이름 `MessageScrollBox`, `InputTextBox`, `SendButton` 이 C++ `BindWidget` 이름과
> **철자·대소문자까지 정확히** 같아야 합니다. 다르면 위젯 컴파일 시 바인딩 에러가 납니다.

> 💡 **말풍선 스타일**은 C++에서 자동으로 그려집니다(사용자=인디고 우측, AI=슬레이트+청록 아웃라인 좌측,
> 시스템/오류=가운데). 팔레트가 가장 잘 보이려면 루트 Canvas/Vertical Box 뒤에 **어두운 배경**을 깔아주세요:
> Vertical Box 아래에 **Image**(또는 Border)를 깔고 색을 `#14161F` 정도의 짙은 남색/검정으로 설정.

3. 상단 **Compile** 클릭 → 에러 없으면 성공.

## 3단계: (선택) 서버 주소/시스템 프롬프트 설정

`WBP_ChatWindow` Details 패널(그래프 아님, 위젯 자체 선택 상태의 Class Defaults) 또는
Graph 탭의 Class Defaults에서:
- **Server Url**: 기본 `http://127.0.0.1:8080` (다르면 변경)
- **System Prompt**: 예) "너는 친절한 한국어 도우미야." (비워도 됨)

## 4단계: 화면에 띄우기 (Level Blueprint)

1. 툴바 **Blueprints → Open Level Blueprint**.
2. **Event BeginPlay** 노드에서:
   - **Create Widget** 노드 추가 → Class = `WBP_ChatWindow`.
   - Create Widget의 Return Value → **Add to Viewport**.
   - **Get Player Controller** → **Set Input Mode UI Only** (In Widget To Focus에 위 위젯 연결 가능).
   - **Get Player Controller** → **Set Show Mouse Cursor = true**.
3. Compile, Save.

## 5단계: 실행 및 검증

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
