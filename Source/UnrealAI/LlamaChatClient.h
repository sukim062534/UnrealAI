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

	// Pure helpers (unit-tested via Automation Spec)
	FString BuildRequestJson(const TArray<FChatMessage>& Messages) const;
	bool ParseResponseJson(const FString& Json, FString& OutContent, FString& OutError) const;

private:
	bool bRequestInProgress = false;

	TArray<FChatMessage> BuildMessagesWithSystem() const;
	void OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
};
