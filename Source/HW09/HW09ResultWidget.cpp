// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09ResultWidget.h"
#include "Components/TextBlock.h"

void UHW09ResultWidget::ShowResult(const FString& Message, bool bIsWin)
{
    if (ResultText)
    {
        ResultText->SetText(FText::FromString(Message));

        // 승리: 노란색, 무승부: 흰색
        FSlateColor TextColor = bIsWin
            ? FSlateColor(FLinearColor(1.f, 0.85f, 0.f, 1.f))   // 골드
            : FSlateColor(FLinearColor(0.8f, 0.8f, 0.8f, 1.f)); // 회색
        ResultText->SetColorAndOpacity(TextColor);
    }

    SetVisibility(ESlateVisibility::Visible);

    // 4.5초 후 자동 숨김 (게임 리셋 타이머 5초보다 짧게)
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            HideTimerHandle, this, &UHW09ResultWidget::HideWidget, 4.5f, false);
    }
}

void UHW09ResultWidget::HideWidget()
{
    SetVisibility(ESlateVisibility::Hidden);
}
