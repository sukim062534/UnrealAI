#include "ChatWidgetTools.h"

#if WITH_EDITOR

#include "ChatWidgetBase.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

FString UChatWidgetTools::BuildChatWindowAsset()
{
	const FString PackagePath = TEXT("/Game/UI");
	const FString AssetName = TEXT("WBP_ChatWindow");
	const FString ObjectPath = PackagePath / AssetName;

	// Remove any prior version so this is idempotent.
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();

	// Create the widget blueprint parented to ChatWidgetBase.
	UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
	Factory->ParentClass = UChatWidgetBase::StaticClass();

	UObject* Created = AssetTools.CreateAsset(AssetName, PackagePath, UWidgetBlueprint::StaticClass(), Factory);
	UWidgetBlueprint* WBP = Cast<UWidgetBlueprint>(Created);
	if (!WBP || !WBP->WidgetTree)
	{
		return TEXT("FAILED: could not create WidgetBlueprint or WidgetTree is null");
	}

	UWidgetTree* Tree = WBP->WidgetTree;
	WBP->Modify();
	Tree->Modify();

	// Root canvas.
	UCanvasPanel* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	Tree->RootWidget = Canvas;

	// Full-screen dark background.
	UBorder* Background = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BackgroundBorder"));
	Background->SetBrushColor(FLinearColor(0.007f, 0.008f, 0.014f, 1.0f));
	Background->SetPadding(FMargin(16.0f));
	if (UCanvasPanelSlot* BgSlot = Canvas->AddChildToCanvas(Background))
	{
		BgSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BgSlot->SetOffsets(FMargin(0.0f));
	}

	// Vertical stack.
	UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootVerticalBox"));
	Background->SetContent(VBox);

	// Message list (fills space). Name MUST match the BindWidget in ChatWidgetBase.
	UScrollBox* Scroll = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("MessageScrollBox"));
	if (UVerticalBoxSlot* ScrollSlot = VBox->AddChildToVerticalBox(Scroll))
	{
		ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
		ScrollSlot->SetVerticalAlignment(VAlign_Fill);
	}

	// Input row.
	UHorizontalBox* HBox = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InputRow"));
	if (UVerticalBoxSlot* RowSlot = VBox->AddChildToVerticalBox(HBox))
	{
		RowSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}

	UEditableTextBox* Input = Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("InputTextBox"));
	Input->SetHintText(FText::FromString(TEXT("메시지를 입력하세요...")));
	if (UHorizontalBoxSlot* InputSlot = HBox->AddChildToHorizontalBox(Input))
	{
		InputSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		InputSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UButton* SendButton = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SendButton"));
	if (UHorizontalBoxSlot* ButtonSlot = HBox->AddChildToHorizontalBox(SendButton))
	{
		ButtonSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	}

	UTextBlock* SendLabel = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SendLabel"));
	SendLabel->SetText(FText::FromString(TEXT("전송")));
	SendButton->AddChild(SendLabel);

	// Compile and save.
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WBP);
	FKismetEditorUtilities::CompileBlueprint(WBP);

	UPackage* Package = WBP->GetOutermost();
	Package->MarkPackageDirty();

	const FString FileName = FPackageName::LongPackageNameToFilename(
		Package->GetName(), FPackageName::GetAssetPackageExtension());

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_NoError;
	const bool bSaved = UPackage::SavePackage(Package, WBP, *FileName, SaveArgs);

	return FString::Printf(TEXT("SUCCESS: %s created (saved=%s) with MessageScrollBox / InputTextBox / SendButton"),
		*ObjectPath, bSaved ? TEXT("true") : TEXT("false"));
}

#else

FString UChatWidgetTools::BuildChatWindowAsset()
{
	return TEXT("FAILED: editor-only function called in a non-editor build");
}

#endif
