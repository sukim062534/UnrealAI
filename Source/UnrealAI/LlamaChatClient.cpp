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
	TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Output);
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
