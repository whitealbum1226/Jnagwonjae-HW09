// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09GameModeBase.h"
#include "HW09PlayerController.h"
#include "HW09PlayerState.h"
#include "GameFramework/GameState.h"

AHW09GameModeBase::AHW09GameModeBase()
{
    PlayerControllerClass = AHW09PlayerController::StaticClass();
    PlayerStateClass      = AHW09PlayerState::StaticClass();
}

void AHW09GameModeBase::BeginPlay()
{
    Super::BeginPlay();
    GenerateSecretNumbers();

    // 짧은 딜레이 후 첫 턴 시작 (모든 플레이어 접속 대기)
    FTimerHandle StartDelay;
    GetWorld()->GetTimerManager().SetTimer(StartDelay, this, &AHW09GameModeBase::StartTurn, 1.5f, false);
}

// ══════════════════════════════════════════════════════════════
//  정답 생성
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::GenerateSecretNumbers()
{
    SecretNumbers.Empty();

    while (SecretNumbers.Num() < 3)
    {
        int32 Candidate = FMath::RandRange(1, 9);
        if (!SecretNumbers.Contains(Candidate))
        {
            SecretNumbers.Add(Candidate);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[GameMode] 정답: %d%d%d"),
        SecretNumbers[0], SecretNumbers[1], SecretNumbers[2]);
}

// ══════════════════════════════════════════════════════════════
//  입력 유효성 검사
// ══════════════════════════════════════════════════════════════
bool AHW09GameModeBase::ValidateInput(const FString& GuessStr, FString& OutReason) const
{
    if (GuessStr.Len() != 3)
    {
        OutReason = TEXT("3자리 숫자를 입력해주세요. 다시 입력하세요.");
        return false;
    }

    for (TCHAR Ch : GuessStr)
    {
        if (!FChar::IsDigit(Ch))
        {
            OutReason = TEXT("숫자만 입력 가능합니다. 다시 입력하세요.");
            return false;
        }
    }

    if (GuessStr.Contains(TEXT("0")))
    {
        OutReason = TEXT("1~9 사이의 숫자만 입력 가능합니다. 다시 입력하세요.");
        return false;
    }

    TSet<TCHAR> CharSet;
    for (TCHAR Ch : GuessStr)
    {
        CharSet.Add(Ch);
    }
    if (CharSet.Num() != 3)
    {
        OutReason = TEXT("중복된 숫자가 있습니다. 다시 입력하세요.");
        return false;
    }

    return true;
}

// ══════════════════════════════════════════════════════════════
//  S/B 판정
// ══════════════════════════════════════════════════════════════
FString AHW09GameModeBase::EvaluateGuess(const TArray<int32>& Guess) const
{
    int32 Strikes = 0;
    int32 Balls   = 0;

    for (int32 i = 0; i < 3; ++i)
    {
        if (Guess[i] == SecretNumbers[i])
        {
            ++Strikes;
        }
        else if (SecretNumbers.Contains(Guess[i]))
        {
            ++Balls;
        }
    }

    if (Strikes == 0 && Balls == 0) return TEXT("OUT");

    FString Result;
    if (Strikes > 0) Result += FString::Printf(TEXT("%dS"), Strikes);
    if (Balls   > 0) Result += FString::Printf(TEXT("%dB"), Balls);
    return Result;
}

// ══════════════════════════════════════════════════════════════
//  플레이어 숫자 제출 (서버 전용)
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::SubmitGuess(APlayerController* PC, const FString& GuessStr)
{
    if (!HasAuthority()) return;

    AHW09PlayerState* PS = PC ? PC->GetPlayerState<AHW09PlayerState>() : nullptr;
    if (!PS) return;

    // ── 턴 제어: 현재 활성 플레이어인지 확인 ──────────────
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS || GS->PlayerArray.Num() == 0) return;

    APlayerState* ActivePS = GS->PlayerArray[ActivePlayerIndex];
    if (PS != ActivePS)
    {
        AHW09PlayerController* HW09PC = Cast<AHW09PlayerController>(PC);
        if (HW09PC)
        {
            HW09PC->Client_ReceiveMessage(TEXT("[시스템] 지금은 당신의 턴이 아닙니다."));
        }
        return;
    }

    // ── 타이머 실행 중인지 확인 (시간 초과 차단) ───────────
    if (!bTurnTimerRunning)
    {
        AHW09PlayerController* HW09PC = Cast<AHW09PlayerController>(PC);
        if (HW09PC)
        {
            HW09PC->Client_ReceiveMessage(TEXT("[시스템] 시간이 종료되었습니다. 입력할 수 없습니다."));
        }
        return;
    }

    // ── 기회 소진 확인 ─────────────────────────────────────
    if (PS->GetAttemptCount() >= PS->GetMaxAttemptCount())
    {
        AHW09PlayerController* HW09PC = Cast<AHW09PlayerController>(PC);
        if (HW09PC)
        {
            HW09PC->Client_ReceiveMessage(TEXT("[시스템] 기회를 모두 소진했습니다."));
        }
        return;
    }

    // ── 이미 이번 턴에 입력했는지 확인 ────────────────────
    if (PS->HasActedThisTurn())
    {
        AHW09PlayerController* HW09PC = Cast<AHW09PlayerController>(PC);
        if (HW09PC)
        {
            HW09PC->Client_ReceiveMessage(TEXT("[시스템] 이번 턴에 이미 입력했습니다."));
        }
        return;
    }

    // ── 입력 유효성 검사 (기회 소진 없음) ─────────────────
    FString ValidationReason;
    if (!ValidateInput(GuessStr, ValidationReason))
    {
        AHW09PlayerController* HW09PC = Cast<AHW09PlayerController>(PC);
        if (HW09PC)
        {
            HW09PC->Client_ReceiveMessage(FString::Printf(TEXT("[시스템] %s"), *ValidationReason));
        }
        return;
    }

    // ── 유효 입력 처리 ─────────────────────────────────────
    PS->IncrementAttempt();
    PS->MarkActedThisTurn();

    TArray<int32> Guess;
    for (TCHAR Ch : GuessStr)
    {
        Guess.Add(Ch - TEXT('0'));
    }

    FString ResultStr   = EvaluateGuess(Guess);
    FString PlayerName  = PS->GetPlayerName();
    FString AttemptInfo = FString::Printf(TEXT("[%d/%d]"),
        PS->GetAttemptCount(), PS->GetMaxAttemptCount());

    BroadcastMessage(FString::Printf(TEXT("%s %s → %s  %s"),
        *AttemptInfo, *PlayerName, *GuessStr, *ResultStr));

    // ── 승리 확인 ──────────────────────────────────────────
    if (ResultStr == TEXT("3S"))
    {
        HandleWin(PC);
        return;
    }

    // ── 턴 즉시 종료 (입력 완료) ───────────────────────────
    EndCurrentTurn();
}

// ══════════════════════════════════════════════════════════════
//  턴 시작
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::StartTurn()
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS || GS->PlayerArray.Num() == 0) return;

    // ActivePlayerIndex 범위 보정
    ActivePlayerIndex = ActivePlayerIndex % GS->PlayerArray.Num();

    // 현재 활성 플레이어의 턴 활동 플래그 초기화
    if (AHW09PlayerState* ActivePS = Cast<AHW09PlayerState>(GS->PlayerArray[ActivePlayerIndex]))
    {
        // 기회가 이미 소진된 플레이어라면 건너뜀
        if (ActivePS->GetAttemptCount() >= ActivePS->GetMaxAttemptCount())
        {
            ActivePlayerIndex = (ActivePlayerIndex + 1) % GS->PlayerArray.Num();

            // 모든 플레이어 소진 여부 재확인
            if (AllPlayersExhausted())
            {
                HandleDraw();
                return;
            }

            StartTurn();
            return;
        }

        ActivePS->ResetTurnActivity();
    }

    // 타이머 시작
    RemainingTurnTime = TurnDuration;
    bTurnTimerRunning = true;

    GetWorld()->GetTimerManager().SetTimer(
        TurnTickHandle, this, &AHW09GameModeBase::OnTurnTick, 1.0f, true);

    // 입력 상태 동기화
    SyncInputState();
    BroadcastTimerUpdate();

    FString ActiveName = GetActivePlayerName();
    BroadcastMessage(FString::Printf(TEXT("[턴] %s 의 차례입니다. (%.0f초)"), *ActiveName, TurnDuration));
}

// ══════════════════════════════════════════════════════════════
//  1초 틱
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::OnTurnTick()
{
    RemainingTurnTime -= 1.0f;
    BroadcastTimerUpdate();

    if (RemainingTurnTime <= 0.0f)
    {
        OnTurnTimeout();
    }
}

// ══════════════════════════════════════════════════════════════
//  시간 초과
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::OnTurnTimeout()
{
    GetWorld()->GetTimerManager().ClearTimer(TurnTickHandle);
    bTurnTimerRunning = false;

    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    AHW09PlayerState* ActivePS =
        Cast<AHW09PlayerState>(GS->PlayerArray[ActivePlayerIndex]);

    if (ActivePS && !ActivePS->HasActedThisTurn())
    {
        // 이번 턴에 입력하지 않았으면 기회 소진
        ActivePS->IncrementAttempt();

        FString PlayerName  = ActivePS->GetPlayerName();
        FString AttemptInfo = FString::Printf(TEXT("[%d/%d]"),
            ActivePS->GetAttemptCount(), ActivePS->GetMaxAttemptCount());

        BroadcastMessage(FString::Printf(
            TEXT("[시스템] %s 시간 초과! 기회가 차감되었습니다. %s"),
            *PlayerName, *AttemptInfo));
    }

    // 무승부 확인
    if (AllPlayersExhausted())
    {
        HandleDraw();
        return;
    }

    // 다음 턴으로
    ActivePlayerIndex = (ActivePlayerIndex + 1) %
        GS->PlayerArray.Num();
    StartTurn();
}

// ══════════════════════════════════════════════════════════════
//  턴 종료 (유효 입력 후 즉시 호출)
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::EndCurrentTurn()
{
    GetWorld()->GetTimerManager().ClearTimer(TurnTickHandle);
    bTurnTimerRunning = false;

    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    if (AllPlayersExhausted())
    {
        HandleDraw();
        return;
    }

    ActivePlayerIndex = (ActivePlayerIndex + 1) % GS->PlayerArray.Num();

    // 짧은 딜레이 후 다음 턴 시작
    FTimerHandle NextTurnDelay;
    GetWorld()->GetTimerManager().SetTimer(
        NextTurnDelay, this, &AHW09GameModeBase::StartTurn, 1.0f, false);
}

// ══════════════════════════════════════════════════════════════
//  승패 판정
// ══════════════════════════════════════════════════════════════
bool AHW09GameModeBase::AllPlayersExhausted() const
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return false;

    for (APlayerState* PS : GS->PlayerArray)
    {
        AHW09PlayerState* HW09PS = Cast<AHW09PlayerState>(PS);
        if (HW09PS && HW09PS->GetAttemptCount() < HW09PS->GetMaxAttemptCount())
        {
            return false;
        }
    }
    return true;
}

void AHW09GameModeBase::HandleWin(APlayerController* WinnerPC)
{
    GetWorld()->GetTimerManager().ClearTimer(TurnTickHandle);
    bTurnTimerRunning = false;

    AHW09PlayerState* PS = WinnerPC ? WinnerPC->GetPlayerState<AHW09PlayerState>() : nullptr;
    FString WinnerName   = PS ? PS->GetPlayerName() : TEXT("Unknown");

    FString ResultMsg = FString::Printf(
        TEXT("🎉 %s 님이 정답을 맞혔습니다! (정답: %d%d%d)"),
        *WinnerName, SecretNumbers[0], SecretNumbers[1], SecretNumbers[2]);

    BroadcastResult(ResultMsg, true);

    // 입력 전체 차단
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (GS)
    {
        for (APlayerState* APS : GS->PlayerArray)
        {
            if (AHW09PlayerController* PC = Cast<AHW09PlayerController>(APS->GetOwner()))
            {
                PC->Client_SetInputEnabled(false);
            }
        }
    }

    GetWorld()->GetTimerManager().SetTimer(
        ResetDelayHandle, this, &AHW09GameModeBase::ResetGame, 5.0f, false);
}

void AHW09GameModeBase::HandleDraw()
{
    GetWorld()->GetTimerManager().ClearTimer(TurnTickHandle);
    bTurnTimerRunning = false;

    FString ResultMsg = FString::Printf(
        TEXT("😐 무승부! 모든 플레이어가 기회를 소진했습니다. (정답: %d%d%d)"),
        SecretNumbers[0], SecretNumbers[1], SecretNumbers[2]);

    BroadcastResult(ResultMsg, false);

    GetWorld()->GetTimerManager().SetTimer(
        ResetDelayHandle, this, &AHW09GameModeBase::ResetGame, 5.0f, false);
}

// ══════════════════════════════════════════════════════════════
//  게임 리셋
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::ResetGame()
{
    GetWorld()->GetTimerManager().ClearTimer(TurnTickHandle);
    bTurnTimerRunning = false;
    ActivePlayerIndex = 0;

    GenerateSecretNumbers();

    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (GS)
    {
        for (APlayerState* PS : GS->PlayerArray)
        {
            if (AHW09PlayerState* HW09PS = Cast<AHW09PlayerState>(PS))
            {
                HW09PS->ResetAttempts();
            }
        }
    }

    BroadcastMessage(TEXT("[시스템] 게임이 리셋되었습니다! 새 게임을 시작합니다."));

    FTimerHandle StartDelay;
    GetWorld()->GetTimerManager().SetTimer(
        StartDelay, this, &AHW09GameModeBase::StartTurn, 1.5f, false);
}

// ══════════════════════════════════════════════════════════════
//  브로드캐스트 헬퍼
// ══════════════════════════════════════════════════════════════
void AHW09GameModeBase::BroadcastMessage(const FString& Message)
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    for (APlayerState* PS : GS->PlayerArray)
    {
        if (AHW09PlayerController* PC = Cast<AHW09PlayerController>(PS->GetOwner()))
        {
            PC->Client_ReceiveMessage(Message);
        }
    }
}

void AHW09GameModeBase::BroadcastResult(const FString& ResultMessage, bool bIsWin)
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    for (APlayerState* PS : GS->PlayerArray)
    {
        if (AHW09PlayerController* PC = Cast<AHW09PlayerController>(PS->GetOwner()))
        {
            PC->Client_ShowResultWidget(ResultMessage, bIsWin);
        }
    }
}

void AHW09GameModeBase::BroadcastTimerUpdate()
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    FString ActiveName = GetActivePlayerName();

    for (APlayerState* PS : GS->PlayerArray)
    {
        if (AHW09PlayerController* PC = Cast<AHW09PlayerController>(PS->GetOwner()))
        {
            bool bIsMyTurn = (PS == GS->PlayerArray[ActivePlayerIndex]);
            PC->Client_UpdateTimerWidget(RemainingTurnTime, ActiveName, bIsMyTurn);
        }
    }
}

void AHW09GameModeBase::SyncInputState()
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS) return;

    for (int32 i = 0; i < GS->PlayerArray.Num(); ++i)
    {
        if (AHW09PlayerController* PC = Cast<AHW09PlayerController>(GS->PlayerArray[i]->GetOwner()))
        {
            PC->Client_SetInputEnabled(i == ActivePlayerIndex);
        }
    }
}

// ══════════════════════════════════════════════════════════════
//  유틸
// ══════════════════════════════════════════════════════════════
APlayerController* AHW09GameModeBase::GetActivePlayerController() const
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS || !GS->PlayerArray.IsValidIndex(ActivePlayerIndex)) return nullptr;

    return Cast<APlayerController>(GS->PlayerArray[ActivePlayerIndex]->GetOwner());
}

FString AHW09GameModeBase::GetActivePlayerName() const
{
    AGameStateBase* GS = GetGameState<AGameStateBase>();
    if (!GS || !GS->PlayerArray.IsValidIndex(ActivePlayerIndex)) return TEXT("?");

    return GS->PlayerArray[ActivePlayerIndex]->GetPlayerName();
}
