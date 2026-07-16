# 로컬 AI 대화 시스템 (Unreal 5.7 + llama.cpp) 구현 계획

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Unreal 5.7에서 llama.cpp 서버(OpenAI 호환 API)와 통신해 대화하는, Blueprint에서도 쓸 수 있는 로컬 AI 채팅 시스템과 UI를 구현한다.

**Architecture:** Blueprint 전용 프로젝트에 `UnrealAI` C++ 게임 모듈을 추가한다. 데이터 구조(`ChatTypes.h`), 통신 계층(`ULlamaChatClient`, HTTP/JSON), 위젯 로직 베이스(`UChatWidgetBase`)를 C++로 만들고, 실제 채팅 UI 레이아웃은 에디터에서 `UChatWidgetBase`를 상속한 `WBP_ChatWindow`로 만든다.

**Tech Stack:** Unreal Engine 5.7 C++, 모듈 의존성 HTTP / Json / JsonUtilities / UMG / Slate / SlateCore, Automation Spec 테스트, Visual Studio 빌드.

## Global Constraints

- 엔진 버전: **UE 5.7** (`EngineAssociation "5.7"`).
- 모듈 이름: **`UnrealAI`** (Primary Game Module, 프로젝트명과 동일).
- API: OpenAI 호환 `POST {ServerUrl}/v1/chat/completions`, `stream:false`.
- 서버 기본 URL: `http://127.0.0.1:8080`.
- 모든 UObject/USTRUCT/UENUM은 Blueprint 노출 (`BlueprintType`, `BlueprintCallable`, `BlueprintAssignable`).
- 각 C++ 파일은 단일 책임. 헤더/구현 분리.
- 코드 주석·식별자는 영어, 로그/사용자 메시지 문자열은 자유.
- 커밋 메시지 마지막 줄: `Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>`.

## 파일 구조

| 파일 | 책임 |
|---|---|
| `UnrealAI.uproject` (수정) | `Modules` 항목 추가 |
| `Source/UnrealAI.Target.cs` | 게임 빌드 타겟 |
| `Source/UnrealAIEditor.Target.cs` | 에디터 빌드 타겟 |
| `Source/UnrealAI/UnrealAI.Build.cs` | 모듈 의존성 |
| `Source/UnrealAI/UnrealAI.h/.cpp` | 모듈 진입점 |
| `Source/UnrealAI/ChatTypes.h` | `ELlamaRole`, `FChatMessage`, 역할<->문자열 헬퍼 |
| `Source/UnrealAI/LlamaChatClient.h/.cpp` | JSON 요청 생성/응답 파싱 + HTTP 왕복, 델리게이트 |
| `Source/UnrealAI/ChatWidgetBase.h/.cpp` | 위젯 로직: 입력/Enter 전송/메시지 렌더 |
| `Source/UnrealAI/Tests/LlamaChatClientSpec.cpp` | JSON 직렬화/파싱 Automation Spec |
| `Content/UI/WBP_ChatWindow` (에디터) | 실제 UI 레이아웃 (수동 가이드) |

**빌드 참고:** C++ 파일 생성/변경 후에는 `.uproject` 우클릭 → "Generate Visual Studio project files" → Visual Studio에서 `Development Editor | Win64` 빌드. 에디터는 빌드 중 닫아 둔다.

---

### Task 1: C++ 모듈 스캐폴딩 (빌드 통과)

**Files:**
- Modify: `UnrealAI.uproject`
- Create: `Source/UnrealAI.Target.cs`
- Create: `Source/UnrealAIEditor.Target.cs`
- Create: `Source/UnrealAI/UnrealAI.Build.cs`
- Create: `Source/UnrealAI/UnrealAI.h`
- Create: `Source/UnrealAI/UnrealAI.cpp`

**Interfaces:**
- Consumes: 없음.
- Produces: 빌드 가능한 `UnrealAI` 모듈. 이후 모든 C++ 클래스가 이 모듈에 속함. 공개 API 매크로는 사용하지 않음(같은 모듈 내 사용).

- [ ] **Step 1: `.uproject`에 Modules 추가**

`UnrealAI.uproject`를 다음으로 교체:

```json
{
	"FileVersion": 3,
	"EngineAssociation": "5.7",
	"Category": "",
	"Description": "",
	"Modules": [
		{
			"Name": "UnrealAI",
			"Type": "Runtime",
			"LoadingPhase": "Default"
		}
	],
	"Plugins": [
		{
			"Name": "ModelingToolsEditorMode",
			"Enabled": true,
			"TargetAllowList": [
				"Editor"
			]
		}
	]
}
```

- [ ] **Step 2: 게임 타겟 생성** — `Source/UnrealAI.Target.cs`

```csharp
using UnrealBuildTool;
using System.Collections.Generic;

public class UnrealAITarget : TargetRules
{
	public UnrealAITarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("UnrealAI");
	}
}
```

- [ ] **Step 3: 에디터 타겟 생성** — `Source/UnrealAIEditor.Target.cs`

```csharp
using UnrealBuildTool;
using System.Collections.Generic;

public class UnrealAIEditorTarget : TargetRules
{
	public UnrealAIEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("UnrealAI");
	}
}
```

- [ ] **Step 4: Build.cs 생성** — `Source/UnrealAI/UnrealAI.Build.cs`

```csharp
using UnrealBuildTool;

public class UnrealAI : ModuleRules
{
	public UnrealAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"HTTP",
			"Json",
			"JsonUtilities",
			"UMG",
			"Slate",
			"SlateCore"
		});
	}
}
```

- [ ] **Step 5: 모듈 헤더 생성** — `Source/UnrealAI/UnrealAI.h`

```cpp
#pragma once

#include "CoreMinimal.h"
```

- [ ] **Step 6: 모듈 구현 생성** — `Source/UnrealAI/UnrealAI.cpp`

```cpp
#include "UnrealAI.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, UnrealAI, "UnrealAI");
```

- [ ] **Step 7: 프로젝트 파일 생성 및 빌드**

Run (PowerShell, 엔진 경로는 설치에 맞게):
```
& "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" UnrealAIEditor Win64 Development -Project="C:\Work\UnrealAI\UnrealAI.uproject" -WaitMutex
```
Expected: `Build succeeded`. (또는 `.uproject` 우클릭 → Generate VS project files 후 VS에서 빌드.)

- [ ] **Step 8: 커밋**

```bash
git add UnrealAI.uproject Source
git commit -m "feat: add UnrealAI C++ game module scaffolding

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

### Task 2: 채팅 데이터 타입 — `ChatTypes.h`

**Files:**
- Create: `Source/UnrealAI/ChatTypes.h`

**Interfaces:**
- Consumes: Task 1 모듈.
- Produces:
  - `enum class ELlamaRole : uint8 { System, User, Assistant }`
  - `struct FChatMessage { ELlamaRole Role; FString Content; }`
  - `namespace LlamaRole { FString ToApiString(ELlamaRole); ELlamaRole FromApiString(const FString&); }`
  - 이후 Task 3/4에서 이 타입들을 사용.

- [ ] **Step 1: 헤더 작성** — `Source/UnrealAI/ChatTypes.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "ChatTypes.generated.h"

UENUM(BlueprintType)
enum class ELlamaRole : uint8
{
	System   UMETA(DisplayName = "System"),
	User     UMETA(DisplayName = "User"),
	Assistant UMETA(DisplayName = "Assistant")
};

USTRUCT(BlueprintType)
struct FChatMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Chat")
	ELlamaRole Role = ELlamaRole::User;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Chat")
	FString Content;

	FChatMessage() = default;
	FChatMessage(ELlamaRole InRole, const FString& InContent)
		: Role(InRole), Content(InContent) {}
};

namespace LlamaRole
{
	inline FString ToApiString(ELlamaRole Role)
	{
		switch (Role)
		{
		case ELlamaRole::System:    return TEXT("system");
		case ELlamaRole::Assistant: return TEXT("assistant");
		case ELlamaRole::User:
		default:                    return TEXT("user");
		}
	}

	inline ELlamaRole FromApiString(const FString& Str)
	{
		if (Str.Equals(TEXT("system"), ESearchCase::IgnoreCase))    return ELlamaRole::System;
		if (Str.Equals(TEXT("assistant"), ESearchCase::IgnoreCase)) return ELlamaRole::Assistant;
		return ELlamaRole::User;
	}
}
```

- [ ] **Step 2: 컴파일 확인**

Run: Task 1 Step 7의 Build.bat 재실행.
Expected: `Build succeeded` (헤더만 추가되어도 `ChatTypes.generated.h` 생성 확인).

- [ ] **Step 3: 커밋**

```bash
git add Source/UnrealAI/ChatTypes.h
git commit -m "feat: add FChatMessage and ELlamaRole chat data types

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

### Task 3: 통신 계층 — `ULlamaChatClient` (JSON 생성/파싱)

이 태스크는 순수 로직(요청 JSON 생성, 응답 파싱)을 먼저 만들고 Automation Spec으로 검증한다. HTTP 왕복은 Task 4에서 붙인다.

**Files:**
- Create: `Source/UnrealAI/LlamaChatClient.h`
- Create: `Source/UnrealAI/LlamaChatClient.cpp`
- Create: `Source/UnrealAI/Tests/LlamaChatClientSpec.cpp`

**Interfaces:**
- Consumes: `ChatTypes.h` (`FChatMessage`, `ELlamaRole`, `LlamaRole::*`).
- Produces:
  - `UCLASS(BlueprintType) ULlamaChatClient : public UObject`
  - `FString BuildRequestJson(const TArray<FChatMessage>& Messages) const;` (public, 테스트 대상)
  - `bool ParseResponseJson(const FString& Json, FString& OutContent, FString& OutError) const;` (public, 테스트 대상)
  - 프로퍼티: `ServerUrl`, `ModelName`, `SystemPrompt`, `Temperature`, `MaxTokens`.
  - `TArray<FChatMessage> History;` (BlueprintReadOnly)
  - Task 4에서 `SendMessage`, 델리게이트, HTTP 콜백 추가.

- [ ] **Step 1: 헤더 작성** — `Source/UnrealAI/LlamaChatClient.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "ChatTypes.h"
#include "Interfaces/IHttpRequest.h"
#include "LlamaChatClient.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMessageReceived, FChatMessage, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRequestFailed, const FString&, Error);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRequestStarted);

UCLASS(BlueprintType, Blueprintable)
class ULlamaChatClient : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Llama")
	FString ServerUrl = TEXT("http://127.0.0.1:8080");

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Llama")
	FString ModelName = TEXT("gemma");

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Llama")
	FString SystemPrompt;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Llama")
	float Temperature = 0.7f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Llama")
	int32 MaxTokens = 512;

	UPROPERTY(BlueprintReadOnly, Category = "Llama")
	TArray<FChatMessage> History;

	UPROPERTY(BlueprintAssignable, Category = "Llama")
	FOnMessageReceived OnMessageReceived;

	UPROPERTY(BlueprintAssignable, Category = "Llama")
	FOnRequestFailed OnRequestFailed;

	UPROPERTY(BlueprintAssignable, Category = "Llama")
	FOnRequestStarted OnRequestStarted;

	UFUNCTION(BlueprintCallable, Category = "Llama")
	void SendMessage(const FString& UserText);

	UFUNCTION(BlueprintCallable, Category = "Llama")
	void ClearHistory();

	UFUNCTION(BlueprintCallable, Category = "Llama")
	TArray<FChatMessage> GetHistory() const { return History; }

	// Pure helpers (테스트 대상)
	FString BuildRequestJson(const TArray<FChatMessage>& Messages) const;
	bool ParseResponseJson(const FString& Json, FString& OutContent, FString& OutError) const;

private:
	bool bRequestInProgress = false;

	TArray<FChatMessage> BuildMessagesWithSystem() const;
	void OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
};
```

- [ ] **Step 2: 구현 작성** — `Source/UnrealAI/LlamaChatClient.cpp`

```cpp
#include "LlamaChatClient.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Dom/JsonObject.h"

TArray<FChatMessage> ULlamaChatClient::BuildMessagesWithSystem() const
{
	TArray<FChatMessage> Messages;
	if (!SystemPrompt.IsEmpty())
	{
		Messages.Add(FChatMessage(ELlamaRole::System, SystemPrompt));
	}
	Messages.Append(History);
	return Messages;
}

FString ULlamaChatClient::BuildRequestJson(const TArray<FChatMessage>& Messages) const
{
	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	Writer->WriteObjectStart();
	Writer->WriteValue(TEXT("model"), ModelName);
	Writer->WriteValue(TEXT("stream"), false);
	Writer->WriteValue(TEXT("temperature"), Temperature);
	Writer->WriteValue(TEXT("max_tokens"), MaxTokens);
	Writer->WriteArrayStart(TEXT("messages"));
	for (const FChatMessage& Msg : Messages)
	{
		Writer->WriteObjectStart();
		Writer->WriteValue(TEXT("role"), LlamaRole::ToApiString(Msg.Role));
		Writer->WriteValue(TEXT("content"), Msg.Content);
		Writer->WriteObjectEnd();
	}
	Writer->WriteArrayEnd();
	Writer->WriteObjectEnd();
	Writer->Close();
	return Output;
}

bool ULlamaChatClient::ParseResponseJson(const FString& Json, FString& OutContent, FString& OutError) const
{
	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("Invalid JSON response");
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Choices = nullptr;
	if (!Root->TryGetArrayField(TEXT("choices"), Choices) || Choices->Num() == 0)
	{
		OutError = TEXT("Response has no choices");
		return false;
	}

	const TSharedPtr<FJsonObject> First = (*Choices)[0]->AsObject();
	if (!First.IsValid())
	{
		OutError = TEXT("Malformed choice");
		return false;
	}

	const TSharedPtr<FJsonObject>* MessageObj = nullptr;
	if (!First->TryGetObjectField(TEXT("message"), MessageObj) || !MessageObj->IsValid())
	{
		OutError = TEXT("Choice has no message");
		return false;
	}

	if (!(*MessageObj)->TryGetStringField(TEXT("content"), OutContent))
	{
		OutError = TEXT("Message has no content");
		return false;
	}

	return true;
}

void ULlamaChatClient::ClearHistory()
{
	History.Reset();
}

void ULlamaChatClient::SendMessage(const FString& UserText)
{
	// Task 4에서 구현.
}

void ULlamaChatClient::OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	// Task 4에서 구현.
}
```

- [ ] **Step 3: Automation Spec 작성 (failing)** — `Source/UnrealAI/Tests/LlamaChatClientSpec.cpp`

```cpp
#include "Misc/AutomationTest.h"
#include "LlamaChatClient.h"

BEGIN_DEFINE_SPEC(FLlamaChatClientSpec, "UnrealAI.LlamaChatClient",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	ULlamaChatClient* Client;
END_DEFINE_SPEC(FLlamaChatClientSpec)

void FLlamaChatClientSpec::Define()
{
	BeforeEach([this]()
	{
		Client = NewObject<ULlamaChatClient>();
		Client->ModelName = TEXT("gemma");
		Client->Temperature = 0.7f;
		Client->MaxTokens = 512;
	});

	Describe("BuildRequestJson", [this]()
	{
		It("serializes role and content for each message", [this]()
		{
			TArray<FChatMessage> Msgs;
			Msgs.Add(FChatMessage(ELlamaRole::User, TEXT("hello")));
			const FString Json = Client->BuildRequestJson(Msgs);

			TestTrue("contains model", Json.Contains(TEXT("\"model\":\"gemma\"")));
			TestTrue("contains user role", Json.Contains(TEXT("\"role\":\"user\"")));
			TestTrue("contains content", Json.Contains(TEXT("\"content\":\"hello\"")));
			TestTrue("stream false", Json.Contains(TEXT("\"stream\":false")));
		});
	});

	Describe("ParseResponseJson", [this]()
	{
		It("extracts assistant content", [this]()
		{
			const FString Body = TEXT("{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"hi there\"}}]}");
			FString Content, Error;
			const bool bOk = Client->ParseResponseJson(Body, Content, Error);
			TestTrue("parse ok", bOk);
			TestEqual("content", Content, FString(TEXT("hi there")));
		});

		It("fails on missing choices", [this]()
		{
			const FString Body = TEXT("{\"foo\":true}");
			FString Content, Error;
			const bool bOk = Client->ParseResponseJson(Body, Content, Error);
			TestFalse("parse fails", bOk);
			TestFalse("error set", Error.IsEmpty());
		});
	});
}
```

- [ ] **Step 4: 빌드 후 테스트 실행 (fail→pass 확인)**

Run: 빌드 후 에디터 커맨드릿으로 실행:
```
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\Work\UnrealAI\UnrealAI.uproject" -ExecCmds="Automation RunTests UnrealAI.LlamaChatClient; Quit" -unattended -nopause -nullrhi -log
```
Expected: 3개 테스트 모두 PASS (`BuildRequestJson`, `ParseResponseJson` 2건). 로그 마지막 `Test Completed. Result={Success}`.

- [ ] **Step 5: 커밋**

```bash
git add Source/UnrealAI/LlamaChatClient.h Source/UnrealAI/LlamaChatClient.cpp Source/UnrealAI/Tests/LlamaChatClientSpec.cpp
git commit -m "feat: add LlamaChatClient with JSON build/parse and spec tests

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

### Task 4: HTTP 왕복 + SendMessage 파이프라인

**Files:**
- Modify: `Source/UnrealAI/LlamaChatClient.cpp` (SendMessage, OnHttpResponse 구현)

**Interfaces:**
- Consumes: Task 3의 `BuildRequestJson`, `ParseResponseJson`, `BuildMessagesWithSystem`, 프로퍼티, 델리게이트.
- Produces: 동작하는 `SendMessage(FString)` — History 갱신 + 델리게이트 브로드캐스트. Task 5 위젯이 이 델리게이트를 구독.

- [ ] **Step 1: `SendMessage` 구현** — `LlamaChatClient.cpp`의 기존 빈 `SendMessage` 교체

```cpp
void ULlamaChatClient::SendMessage(const FString& UserText)
{
	if (bRequestInProgress)
	{
		return;
	}
	if (UserText.TrimStartAndEnd().IsEmpty())
	{
		return;
	}

	History.Add(FChatMessage(ELlamaRole::User, UserText));

	const FString Payload = BuildRequestJson(BuildMessagesWithSystem());
	const FString Url = ServerUrl / TEXT("v1/chat/completions");

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(Payload);
	Request->OnProcessRequestComplete().BindUObject(this, &ULlamaChatClient::OnHttpResponse);

	bRequestInProgress = true;
	OnRequestStarted.Broadcast();
	Request->ProcessRequest();
}
```

참고: `FString / FString`는 URL 결합 연산자. `ServerUrl`에 스킴이 포함되므로 `http://127.0.0.1:8080/v1/chat/completions`가 된다.

- [ ] **Step 2: `OnHttpResponse` 구현** — 기존 빈 콜백 교체

```cpp
void ULlamaChatClient::OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	bRequestInProgress = false;

	if (!bWasSuccessful || !Response.IsValid())
	{
		OnRequestFailed.Broadcast(TEXT("서버 연결 실패 (llama.cpp 서버가 실행 중인지 확인하세요)"));
		return;
	}

	const int32 Code = Response->GetResponseCode();
	if (Code != 200)
	{
		OnRequestFailed.Broadcast(FString::Printf(TEXT("서버 오류 (HTTP %d): %s"),
			Code, *Response->GetContentAsString().Left(200)));
		return;
	}

	FString Content, Error;
	if (!ParseResponseJson(Response->GetContentAsString(), Content, Error))
	{
		OnRequestFailed.Broadcast(FString::Printf(TEXT("응답 파싱 실패: %s"), *Error));
		return;
	}

	FChatMessage Assistant(ELlamaRole::Assistant, Content);
	History.Add(Assistant);
	OnMessageReceived.Broadcast(Assistant);
}
```

- [ ] **Step 3: 빌드 + 기존 Spec 재실행 (회귀 확인)**

Run: Task 3 Step 4의 Automation 명령 재실행.
Expected: 기존 3개 테스트 여전히 PASS (SendMessage는 HTTP라 유닛 테스트 없음 — 회귀만 확인).

- [ ] **Step 4: 커밋**

```bash
git add Source/UnrealAI/LlamaChatClient.cpp
git commit -m "feat: implement SendMessage HTTP round-trip in LlamaChatClient

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

### Task 5: 위젯 로직 베이스 — `UChatWidgetBase`

**Files:**
- Create: `Source/UnrealAI/ChatWidgetBase.h`
- Create: `Source/UnrealAI/ChatWidgetBase.cpp`

**Interfaces:**
- Consumes: `ULlamaChatClient` (Task 3/4), `FChatMessage`.
- Produces:
  - `UCLASS(Abstract, Blueprintable) UChatWidgetBase : public UUserWidget`
  - `BindWidget` 멤버: `MessageScrollBox`, `InputTextBox`, `SendButton`.
  - Task 6의 WBP가 이 클래스를 상속.

- [ ] **Step 1: 헤더 작성** — `Source/UnrealAI/ChatWidgetBase.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChatTypes.h"
#include "ChatWidgetBase.generated.h"

class UScrollBox;
class UEditableTextBox;
class UButton;
class ULlamaChatClient;

UCLASS(Abstract, Blueprintable)
class UChatWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Chat")
	ULlamaChatClient* Client = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chat")
	FString ServerUrl = TEXT("http://127.0.0.1:8080");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chat")
	FString SystemPrompt;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UScrollBox* MessageScrollBox;

	UPROPERTY(meta = (BindWidget))
	UEditableTextBox* InputTextBox;

	UPROPERTY(meta = (BindWidget))
	UButton* SendButton;

	UFUNCTION()
	void HandleSendClicked();

	UFUNCTION()
	void HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleMessageReceived(FChatMessage Message);

	UFUNCTION()
	void HandleRequestFailed(const FString& Error);

	UFUNCTION()
	void HandleRequestStarted();

	void SubmitInput();
	void AddMessageToView(ELlamaRole Role, const FString& Text);
};
```

- [ ] **Step 2: 구현 작성** — `Source/UnrealAI/ChatWidgetBase.cpp`

```cpp
#include "ChatWidgetBase.h"
#include "LlamaChatClient.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UChatWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	Client = NewObject<ULlamaChatClient>(this);
	Client->ServerUrl = ServerUrl;
	Client->SystemPrompt = SystemPrompt;

	Client->OnMessageReceived.AddDynamic(this, &UChatWidgetBase::HandleMessageReceived);
	Client->OnRequestFailed.AddDynamic(this, &UChatWidgetBase::HandleRequestFailed);
	Client->OnRequestStarted.AddDynamic(this, &UChatWidgetBase::HandleRequestStarted);

	if (SendButton)
	{
		SendButton->OnClicked.AddDynamic(this, &UChatWidgetBase::HandleSendClicked);
	}
	if (InputTextBox)
	{
		InputTextBox->OnTextCommitted.AddDynamic(this, &UChatWidgetBase::HandleTextCommitted);
	}
}

void UChatWidgetBase::HandleSendClicked()
{
	SubmitInput();
}

void UChatWidgetBase::HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		SubmitInput();
	}
}

void UChatWidgetBase::SubmitInput()
{
	if (!InputTextBox || !Client)
	{
		return;
	}

	const FString UserText = InputTextBox->GetText().ToString().TrimStartAndEnd();
	if (UserText.IsEmpty())
	{
		return;
	}

	AddMessageToView(ELlamaRole::User, UserText);
	InputTextBox->SetText(FText::GetEmpty());
	Client->SendMessage(UserText);
}

void UChatWidgetBase::HandleMessageReceived(FChatMessage Message)
{
	AddMessageToView(Message.Role, Message.Content);
	if (SendButton)
	{
		SendButton->SetIsEnabled(true);
	}
	if (InputTextBox)
	{
		InputTextBox->SetIsEnabled(true);
	}
}

void UChatWidgetBase::HandleRequestFailed(const FString& Error)
{
	AddMessageToView(ELlamaRole::System, FString::Printf(TEXT("[오류] %s"), *Error));
	if (SendButton)
	{
		SendButton->SetIsEnabled(true);
	}
	if (InputTextBox)
	{
		InputTextBox->SetIsEnabled(true);
	}
}

void UChatWidgetBase::HandleRequestStarted()
{
	if (SendButton)
	{
		SendButton->SetIsEnabled(false);
	}
	if (InputTextBox)
	{
		InputTextBox->SetIsEnabled(false);
	}
}

void UChatWidgetBase::AddMessageToView(ELlamaRole Role, const FString& Text)
{
	if (!MessageScrollBox)
	{
		return;
	}

	UTextBlock* Line = NewObject<UTextBlock>(this);
	FString Prefix;
	FLinearColor Color = FLinearColor::White;
	switch (Role)
	{
	case ELlamaRole::User:      Prefix = TEXT("나: ");   Color = FLinearColor(0.6f, 0.8f, 1.0f); break;
	case ELlamaRole::Assistant: Prefix = TEXT("AI: ");   Color = FLinearColor(0.8f, 1.0f, 0.8f); break;
	case ELlamaRole::System:    Prefix = TEXT("");        Color = FLinearColor(1.0f, 0.6f, 0.6f); break;
	}

	Line->SetText(FText::FromString(Prefix + Text));
	Line->SetColorAndOpacity(FSlateColor(Color));
	Line->SetAutoWrapText(true);

	MessageScrollBox->AddChild(Line);
	MessageScrollBox->ScrollToEnd();
}
```

- [ ] **Step 3: 빌드**

Run: Task 1 Step 7의 Build.bat 재실행.
Expected: `Build succeeded`.

- [ ] **Step 4: 커밋**

```bash
git add Source/UnrealAI/ChatWidgetBase.h Source/UnrealAI/ChatWidgetBase.cpp
git commit -m "feat: add ChatWidgetBase with input, Enter-send, and message rendering

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

### Task 6: 에디터 UI 에셋 `WBP_ChatWindow` (수동 가이드)

바이너리 uasset이라 자동 생성 불가. 아래 단계를 에디터에서 수행하도록 안내한다.

**Files:**
- Create (에디터): `Content/UI/WBP_ChatWindow.uasset`

**Interfaces:**
- Consumes: `UChatWidgetBase` (Task 5).
- Produces: 실행 가능한 채팅 창.

- [ ] **Step 1: 에디터 열기 및 위젯 블루프린트 생성**

1. Task 5까지 빌드 완료된 에디터 실행.
2. Content Browser에서 `Content/UI/` 폴더 생성.
3. 우클릭 → User Interface → **Widget Blueprint** → Parent Class 선택 창에서 **`ChatWidgetBase`** 선택.
4. 이름 `WBP_ChatWindow`.

- [ ] **Step 2: 위젯 트리 구성 (BindWidget 이름 정확히 일치)**

Designer에서:
1. 루트에 **Vertical Box** 배치.
2. Vertical Box 안:
   - **Scroll Box** → 이름을 정확히 **`MessageScrollBox`** (Size: Fill, 세로 확장).
   - **Horizontal Box** (하단 입력줄):
     - **Editable Text Box** → 이름 **`InputTextBox`** (Fill).
     - **Button** → 이름 **`SendButton`**, 안에 Text "전송".

3. 세 위젯 이름이 C++ `BindWidget` 이름과 **정확히 일치**해야 컴파일/바인딩됨. 틀리면 위젯 컴파일 시 바인딩 에러.

- [ ] **Step 3: 뷰포트 표시 로직 (레벨 블루프린트 또는 GameMode)**

Level Blueprint의 `BeginPlay`에서:
1. **Create Widget** (Class = `WBP_ChatWindow`) → **Add to Viewport**.
2. **Set Input Mode UI Only** + **Show Mouse Cursor = true** (Player Controller 대상).

- [ ] **Step 4: 서버 실행 확인 후 Play**

1. llama.cpp 서버가 `127.0.0.1:8080`에서 실행 중인지 확인.
2. 에디터 Play.
3. 입력창에 "안녕" 입력 후 Enter → "나: 안녕" 표시, 잠시 후 "AI: ..." 응답 표시.
4. 서버를 끄고 재전송 → "[오류] 서버 연결 실패..." 표시 확인.

- [ ] **Step 5: 검증 체크리스트**

- [ ] Enter 키 전송 동작.
- [ ] 전송 버튼 클릭 전송 동작.
- [ ] 대기 중 입력/버튼 비활성.
- [ ] 여러 턴 대화 시 문맥 유지 (History 누적).
- [ ] 서버 미실행 시 오류 메시지 표시.

- [ ] **Step 6: 커밋**

```bash
git add Content/UI/WBP_ChatWindow.uasset
git commit -m "feat: add WBP_ChatWindow chat UI asset

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Self-Review 결과

- **Spec 커버리지:** API형식(Task 3/4), stream:false(Task 3), C++베이스+WBP(Task 5/6), FChatMessage 저장(Task 2/3), Enter 전송(Task 5), Http/Json/JsonUtilities(Task 1 Build.cs), Blueprint 노출(전 태스크), 에러처리(Task 4/5), 채팅 UI(Task 6) — 모두 태스크 존재.
- **Placeholder:** `SendMessage`/`OnHttpResponse`의 "Task 4에서 구현" 스텁은 Task 3에서 컴파일용 빈 함수로 명시, Task 4에서 실제 코드 제공 — 의도된 순서.
- **타입 일관성:** `ULlamaChatClient`, `FChatMessage`, `ELlamaRole`, `BuildRequestJson`, `ParseResponseJson`, `MessageScrollBox`/`InputTextBox`/`SendButton` 이름이 태스크 전체에서 일치.
