#include "ChatWidgetBase.h"
#include "LlamaChatClient.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Styling/SlateBrush.h"

namespace ChatBubbleStyle
{
	// Palette (defined as sRGB bytes; FLinearColor(FColor) converts to linear).
	static const FLinearColor UserBubble   = FLinearColor(FColor(79, 70, 229));    // #4F46E5 indigo
	static const FLinearColor UserText     = FLinearColor(FColor(245, 246, 255));  // near white
	static const FLinearColor AiBubble     = FLinearColor(FColor(35, 40, 56));     // #232838 slate
	static const FLinearColor AiText       = FLinearColor(FColor(215, 220, 229));  // #D7DCE5
	static const FLinearColor AiOutline    = FLinearColor(FColor(45, 212, 191));   // #2DD4BF teal
	static const FLinearColor SystemText   = FLinearColor(FColor(224, 108, 117));  // #E06C75 muted red

	static const float MaxBubbleWidth = 420.f;
	static const float CornerRadius   = 14.f;
	static const float TailRadius     = 4.f;

	// Builds a rounded-box brush for a bubble, with an optional outline and a reduced "tail" corner.
	static FSlateBrush MakeBubbleBrush(const FLinearColor& Fill, const FLinearColor& Outline, float OutlineWidth, ELlamaRole Role)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.Color = Outline;
		Brush.OutlineSettings.Width = OutlineWidth;

		// CornerRadii order: (TopLeft, TopRight, BottomRight, BottomLeft).
		if (Role == ELlamaRole::User)
		{
			Brush.OutlineSettings.CornerRadii = FVector4(CornerRadius, CornerRadius, TailRadius, CornerRadius);
		}
		else
		{
			Brush.OutlineSettings.CornerRadii = FVector4(CornerRadius, CornerRadius, CornerRadius, TailRadius);
		}
		return Brush;
	}
}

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

	if (UWidget* Row = CreateBubbleRow(Role, Text))
	{
		MessageScrollBox->AddChild(Row);
		MessageScrollBox->ScrollToEnd();
	}
}

UWidget* UChatWidgetBase::CreateBubbleRow(ELlamaRole Role, const FString& Text)
{
	using namespace ChatBubbleStyle;

	// System / error line: no bubble, centered, muted.
	if (Role == ELlamaRole::System)
	{
		UTextBlock* SystemLine = NewObject<UTextBlock>(this);
		SystemLine->SetText(FText::FromString(Text));
		SystemLine->SetColorAndOpacity(FSlateColor(SystemText));
		SystemLine->SetJustification(ETextJustify::Center);
		SystemLine->SetAutoWrapText(true);

		UBorder* SystemRow = NewObject<UBorder>(this);
		FSlateBrush NoBrush;
		NoBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		SystemRow->SetBrush(NoBrush);
		SystemRow->SetPadding(FMargin(12.f, 6.f));
		SystemRow->SetHorizontalAlignment(HAlign_Center);
		SystemRow->SetContent(SystemLine);
		return SystemRow;
	}

	const bool bIsUser = (Role == ELlamaRole::User);
	const FLinearColor FillColor    = bIsUser ? UserBubble : AiBubble;
	const FLinearColor TextColor    = bIsUser ? UserText   : AiText;
	const FLinearColor OutlineColor = bIsUser ? FLinearColor::Transparent : AiOutline;
	const float OutlineWidth        = bIsUser ? 0.f : 1.5f;

	// Message text.
	UTextBlock* Message = NewObject<UTextBlock>(this);
	Message->SetText(FText::FromString(Text));
	Message->SetColorAndOpacity(FSlateColor(TextColor));
	Message->SetAutoWrapText(true);

	// Rounded bubble around the text.
	UBorder* Bubble = NewObject<UBorder>(this);
	Bubble->SetBrush(MakeBubbleBrush(FillColor, OutlineColor, OutlineWidth, Role));
	Bubble->SetPadding(FMargin(14.f, 10.f));
	Bubble->SetContent(Message);

	// Constrain bubble width so long messages wrap instead of stretching full width.
	USizeBox* Sizer = NewObject<USizeBox>(this);
	Sizer->SetMaxDesiredWidth(MaxBubbleWidth);
	Sizer->AddChild(Bubble);

	// Row spans full width; content aligns left (AI) or right (user).
	UBorder* Row = NewObject<UBorder>(this);
	FSlateBrush RowBrush;
	RowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	Row->SetBrush(RowBrush);
	Row->SetPadding(FMargin(10.f, 4.f));
	Row->SetHorizontalAlignment(bIsUser ? HAlign_Right : HAlign_Left);
	Row->SetContent(Sizer);
	return Row;
}
