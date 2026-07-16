#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ChatWidgetTools.generated.h"

/**
 * Editor-only helpers for generating the chat UI asset from script.
 * Exposed to Python so WBP_ChatWindow can be built without manual editor steps.
 */
UCLASS()
class UChatWidgetTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Creates /Game/UI/WBP_ChatWindow (parented to ChatWidgetBase) with a dark
	 * background, a MessageScrollBox, and an input row (InputTextBox + SendButton),
	 * then compiles and saves it. Returns a status string.
	 */
	UFUNCTION(BlueprintCallable, Category = "Chat|Tools")
	static FString BuildChatWindowAsset();
};
