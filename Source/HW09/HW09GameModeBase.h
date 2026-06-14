// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HW09GameModeBase.generated.h"

UCLASS()
class HW09_API AHW09GameModeBase : public AGameModeBase
{
    GENERATED_BODY()

public:
    AHW09GameModeBase();

    virtual void BeginPlay() override;

    /** PlayerController가 숫자를 제출할 때 호출 (서버 전용) */
    void SubmitGuess(APlayerController* PC, const FString& GuessStr);

    /** 외부(타이머 만료 등)에서 게임 전체 리셋 */
    void ResetGame();

protected:
    /** 한 턴의 제한 시간 (초). BP/에디터에서 조정 가능 */
    UPROPERTY(EditDefaultsOnly, Category = "Turn")
    float TurnDuration = 30.0f;

private:
    // ── 게임 데이터 ─────────────────────────────────
    /** 서버에서만 보관하는 정답 숫자 배열 */
    TArray<int32> SecretNumbers;

    /** 현재 활성 플레이어의 PlayerArray 인덱스 */
    int32 ActivePlayerIndex = 0;

    /** 남은 턴 시간 (초) */
    float RemainingTurnTime = 0.0f;

    /** 타이머가 실행 중인가? */
    bool bTurnTimerRunning = false;

    FTimerHandle TurnTickHandle;
    FTimerHandle ResetDelayHandle;

    // ── 초기화 ──────────────────────────────────────
    void GenerateSecretNumbers();

    // ── 턴 제어 ─────────────────────────────────────
    /** 현재 ActivePlayerIndex 기준으로 턴 시작 */
    void StartTurn();

    /** 1초 틱 — 타이머 감소 및 브로드캐스트 */
    void OnTurnTick();

    /** 시간 초과 처리 (입력 없이 턴 종료) */
    void OnTurnTimeout();

    /** 턴 종료 공통 처리 (다음 플레이어로 이동) */
    void EndCurrentTurn();

    // ── 검증 / 판정 ─────────────────────────────────
    bool ValidateInput(const FString& GuessStr, FString& OutReason) const;
    FString EvaluateGuess(const TArray<int32>& Guess) const;

    // ── 승패 ────────────────────────────────────────
    bool AllPlayersExhausted() const;
    void HandleWin(APlayerController* WinnerPC);
    void HandleDraw();

    // ── 브로드캐스트 헬퍼 ───────────────────────────
    /** 모든 클라이언트의 채팅 로그에 메시지 추가 */
    void BroadcastMessage(const FString& Message);

    /** 모든 클라이언트에 결과 공지 위젯 표시 */
    void BroadcastResult(const FString& ResultMessage, bool bIsWin);

    /** 모든 클라이언트의 타이머 위젯 갱신 */
    void BroadcastTimerUpdate();

    /** 활성 플레이어에게만 입력 허용, 나머지는 차단 */
    void SyncInputState();

    // ── 유틸 ────────────────────────────────────────
    /** PlayerArray[ActivePlayerIndex]의 PlayerController 반환 */
    APlayerController* GetActivePlayerController() const;

    /** PlayerArray[ActivePlayerIndex]의 이름 반환 */
    FString GetActivePlayerName() const;
};
