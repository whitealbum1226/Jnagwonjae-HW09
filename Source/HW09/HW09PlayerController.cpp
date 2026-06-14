// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09PlayerController.h"
#include "HW09GameModeBase.h"
#include "HW09ChatWidget.h"
#include "HW09ResultWidget.h"
#include "HW09TimerWidget.h"
#include "Blueprint/UserWidget.h"

AHW09PlayerController::AHW09PlayerController()
{
    ChatWidget   = nullptr;
    ResultWidget = nullptr;
    TimerWidget  = nullptr;
}

void AHW09PlayerController::BeginPlay()
{
    Super::BeginPlay();

    // 로컬 플레이어에게만 위젯 생성
    if (!IsLocalController()) return;

    if (ChatWidgetClass)
    {
        ChatWidget = CreateWidget<UHW09ChatWidget>(this, ChatWidgetClass);
        if (ChatWidget)
        {
            ChatWidget->AddToViewport(0);
            ChatWidget->SetOwningController(this);
        }
    }

    if (ResultWidgetClass)
    {
        ResultWidget = CreateWidget<UHW09ResultWidget>(this, ResultWidgetClass);
        if (ResultWidget)
        {
            ResultWidget->AddToViewport(1);
            ResultWidget->SetVisibility(ESlateVisibility::Hidden);
        }
    }

    if (TimerWidgetClass)
    {
        TimerWidget = CreateWidget<UHW09TimerWidget>(this, TimerWidgetClass);
        if (TimerWidget)
        {
            TimerWidget->AddToViewport(2);
        }
    }

    bShowMouseCursor = true;
    SetInputMode(FInputModeUIOnly());
}

// ── 서버 RPC 구현 ──────────────────────────────────────────────

void AHW09PlayerController::Server_SubmitGuess_Implementation(const FString& GuessStr)
{
    AHW09GameModeBase* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AHW09GameModeBase>() : nullptr;
    if (GM)
    {
        GM->SubmitGuess(this, GuessStr);
    }
}

// ── 클라이언트 RPC 구현 ────────────────────────────────────────

void AHW09PlayerController::Client_ReceiveMessage_Implementation(const FString& Message)
{
    if (ChatWidget)
    {
        ChatWidget->AddMessage(Message);
    }
}

void AHW09PlayerController::Client_ShowResultWidget_Implementation(const FString& ResultMessage, bool bIsWin)
{
    if (ResultWidget)
    {
        ResultWidget->ShowResult(ResultMessage, bIsWin);
    }
}

void AHW09PlayerController::Client_UpdateTimerWidget_Implementation(
    float RemainingTime, const FString& ActivePlayerName, bool bIsMyTurn)
{
    if (TimerWidget)
    {
        TimerWidget->UpdateDisplay(RemainingTime, ActivePlayerName, bIsMyTurn);
    }
}

void AHW09PlayerController::Client_SetInputEnabled_Implementation(bool bEnabled)
{
    if (ChatWidget)
    {
        ChatWidget->SetInputEnabled(bEnabled);
    }
}
