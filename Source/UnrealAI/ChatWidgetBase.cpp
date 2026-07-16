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
	case ELlamaRole::User:      Prefix = TEXT("나: "); Color = FLinearColor(0.6f, 0.8f, 1.0f); break;
	case ELlamaRole::Assistant: Prefix = TEXT("AI: "); Color = FLinearColor(0.8f, 1.0f, 0.8f); break;
	case ELlamaRole::System:    Prefix = TEXT("");      Color = FLinearColor(1.0f, 0.6f, 0.6f); break;
	}

	Line->SetText(FText::FromString(Prefix + Text));
	Line->SetColorAndOpacity(FSlateColor(Color));
	Line->SetAutoWrapText(true);

	MessageScrollBox->AddChild(Line);
	MessageScrollBox->ScrollToEnd();
}
