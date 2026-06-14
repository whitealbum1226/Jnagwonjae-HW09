// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "HW09PlayerState.generated.h"

UCLASS()
class HW09_API AHW09PlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    AHW09PlayerState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // ── Getter ──────────────────────────────
    int32 GetAttemptCount()    const { return AttemptCount; }
    int32 GetMaxAttemptCount() const { return MaxAttemptCount; }
    bool  HasActedThisTurn()   const { return bActedThisTurn; }

    // ── Setter / 조작 ────────────────────────
    /** 유효한 숫자 입력 성공 시 시도 횟수 1 증가 */
    void IncrementAttempt();

    /** 턴 시작 시 활동 플래그 초기화 */
    void ResetTurnActivity();

    /** 이번 턴에 입력했음을 표시 */
    void MarkActedThisTurn();

    /** 게임 리셋 시 모든 수치 초기화 */
    void ResetAttempts();

private:
    /** 현재까지 유효 입력한 횟수 */
    UPROPERTY(Replicated)
    int32 AttemptCount;

    /** 최대 허용 시도 횟수 (기본 3) */
    UPROPERTY(Replicated)
    int32 MaxAttemptCount;

    /** 이번 턴에 숫자를 입력했는가? */
    UPROPERTY(Replicated)
    bool bActedThisTurn;
};
