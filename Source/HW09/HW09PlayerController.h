// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HW09PlayerController.generated.h"

class UHW09ChatWidget;
class UHW09ResultWidget;
class UHW09TimerWidget;

UCLASS()
class HW09_API AHW09PlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AHW09PlayerController();

    virtual void BeginPlay() override;

    // ── 서버 RPC (Client → Server) ──────────────────
    /** 플레이어가 숫자를 제출 */
    UFUNCTION(Server, Reliable)
    void Server_SubmitGuess(const FString& GuessStr);

    // ── 클라이언트 RPC (Server → Client) ────────────
    /** 채팅 로그에 메시지 추가 */
    UFUNCTION(Client, Reliable)
    void Client_ReceiveMessage(const FString& Message);

    /** 승/무승부 결과 공지 위젯 표시 */
    UFUNCTION(Client, Reliable)
    void Client_ShowResultWidget(const FString& ResultMessage, bool bIsWin);

    /** 타이머 위젯 갱신 (남은 초, 현재 턴 플레이어 이름) */
    UFUNCTION(Client, Reliable)
    void Client_UpdateTimerWidget(float RemainingTime, const FString& ActivePlayerName, bool bIsMyTurn);

    /** 입력창 활성/비활성 */
    UFUNCTION(Client, Reliable)
    void Client_SetInputEnabled(bool bEnabled);

protected:
    /** 채팅 위젯 클래스 — BP에서 WBP_HW09Chat 지정 */
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UHW09ChatWidget> ChatWidgetClass;

    /** 결과 공지 위젯 클래스 — BP에서 WBP_HW09Result 지정 */
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UHW09ResultWidget> ResultWidgetClass;

    /** 타이머 위젯 클래스 — BP에서 WBP_HW09Timer 지정 */
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UHW09TimerWidget> TimerWidgetClass;

private:
    UPROPERTY()
    UHW09ChatWidget* ChatWidget;

    UPROPERTY()
    UHW09ResultWidget* ResultWidget;

    UPROPERTY()
    UHW09TimerWidget* TimerWidget;
};
