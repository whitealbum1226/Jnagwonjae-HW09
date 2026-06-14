// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09TimerWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"

void UHW09TimerWidget::UpdateDisplay(float RemainingTime, const FString& ActivePlayerName, bool bIsMyTurn)
{
    // ── 남은 시간 텍스트 ──────────────────────────────────
    if (TimerText)
    {
        int32 Seconds = FMath::CeilToInt(FMath::Max(RemainingTime, 0.0f));
        TimerText->SetText(FText::FromString(FString::Printf(TEXT("%d"), Seconds)));

        // 10초 이하이면 빨간색으로 경고
        FLinearColor TimeColor = (Seconds <= 10)
            ? FLinearColor(1.f, 0.2f, 0.2f, 1.f)   // 빨강
            : FLinearColor(1.f, 1.f, 1.f, 1.f);     // 흰색
        TimerText->SetColorAndOpacity(FSlateColor(TimeColor));
    }

    // ── 현재 턴 플레이어 이름 ─────────────────────────────
    if (TurnPlayerText)
    {
        FString Label = bIsMyTurn
            ? FString::Printf(TEXT("🟢 내 턴: %s"), *ActivePlayerName)
            : FString::Printf(TEXT("⏳ %s 의 턴"), *ActivePlayerName);

        TurnPlayerText->SetText(FText::FromString(Label));

        // 내 턴이면 초록, 아니면 회색
        FLinearColor LabelColor = bIsMyTurn
            ? FLinearColor(0.2f, 1.f, 0.4f, 1.f)   // 초록
            : FLinearColor(0.6f, 0.6f, 0.6f, 1.f);  // 회색
        TurnPlayerText->SetColorAndOpacity(FSlateColor(LabelColor));
    }

    // ── 프로그레스 바 ─────────────────────────────────────
    if (TimerBar)
    {
        float Ratio = FMath::Clamp(RemainingTime / MaxTurnDuration, 0.0f, 1.0f);
        TimerBar->SetPercent(Ratio);

        // 비율에 따라 초록 → 노랑 → 빨강
        FLinearColor BarColor;
        if (Ratio > 0.5f)
        {
            BarColor = FLinearColor(0.1f, 0.9f, 0.3f, 1.f);   // 초록
        }
        else if (Ratio > 0.25f)
        {
            BarColor = FLinearColor(1.f, 0.85f, 0.f, 1.f);    // 노랑
        }
        else
        {
            BarColor = FLinearColor(1.f, 0.2f, 0.2f, 1.f);    // 빨강
        }
        TimerBar->SetFillColorAndOpacity(BarColor);
    }
}
