#pragma once

#include "CoreMinimal.h"
#include "ChatTypes.generated.h"

UENUM(BlueprintType)
enum class ELlamaRole : uint8
{
	System    UMETA(DisplayName = "System"),
	User      UMETA(DisplayName = "User"),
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
