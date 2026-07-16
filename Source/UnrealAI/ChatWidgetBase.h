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

	/** Builds a styled, role-aware chat bubble row and returns the row widget to add to the scroll box. */
	class UWidget* CreateBubbleRow(ELlamaRole Role, const FString& Text);
};
