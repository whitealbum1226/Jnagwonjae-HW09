// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09ChatWidget.h"
#include "HW09PlayerController.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void UHW09ChatWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (InputBox)
    {
        InputBox->OnTextCommitted.AddDynamic(this, &UHW09ChatWidget::OnInputCommitted);
    }
    if (SendButton)
    {
        SendButton->OnClicked.AddDynamic(this, &UHW09ChatWidget::OnSendButtonClicked);
    }
}

void UHW09ChatWidget::SetOwningController(AHW09PlayerController* InController)
{
    OwningController = InController;
}

void UHW09ChatWidget::SetInputEnabled(bool bEnabled)
{
    if (InputBox)
    {
        InputBox->SetIsEnabled(bEnabled);
    }
    if (SendButton)
    {
        SendButton->SetIsEnabled(bEnabled);
    }
}

void UHW09ChatWidget::AddMessage(const FString& Message)
{
    if (!ChatScrollBox) return;

    UTextBlock* Line = NewObject<UTextBlock>(this);
    if (Line)
    {
        Line->SetText(FText::FromString(Message));

        FSlateFontInfo Font = Line->GetFont();
        Font.Size = 14;
        Line->SetFont(Font);

        ChatScrollBox->AddChild(Line);
        ChatScrollBox->ScrollToEnd();
    }
}

void UHW09ChatWidget::OnSendButtonClicked()
{
    SubmitInput();
}

void UHW09ChatWidget::OnInputCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
    if (CommitMethod == ETextCommit::OnEnter)
    {
        SubmitInput();
    }
}

void UHW09ChatWidget::SubmitInput()
{
    if (!InputBox || !OwningController) return;
    if (!InputBox->GetIsEnabled()) return;     // 차단 상태이면 무시

    FString InputStr = InputBox->GetText().ToString().TrimStartAndEnd();
    if (InputStr.IsEmpty()) return;

    OwningController->Server_SubmitGuess(InputStr);
    InputBox->SetText(FText::GetEmpty());
}
