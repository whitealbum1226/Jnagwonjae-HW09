// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HW09TimerWidget.generated.h"

class UTextBlock;
class UProgressBar;

UCLASS()
class HW09_API UHW09TimerWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void UpdateDisplay(float RemainingTime, const FString& ActivePlayerName, bool bIsMyTurn);

protected:
    /** 최대 턴 시간 — 프로그레스 바 비율 계산용 (GameMode 기본값과 일치) */
    UPROPERTY(EditDefaultsOnly, Category = "Timer")
    float MaxTurnDuration = 30.0f;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TimerText;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* TurnPlayerText;

    /** 선택 바인딩 */
    UPROPERTY(meta = (BindWidgetOptional))
    UProgressBar* TimerBar;
};
