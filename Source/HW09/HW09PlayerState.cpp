// Copyright Epic Games, Inc. All Rights Reserved.

#include "HW09PlayerState.h"
#include "Net/UnrealNetwork.h"

AHW09PlayerState::AHW09PlayerState()
{
    AttemptCount    = 0;
    MaxAttemptCount = 3;
    bActedThisTurn  = false;
}

void AHW09PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AHW09PlayerState, AttemptCount);
    DOREPLIFETIME(AHW09PlayerState, MaxAttemptCount);
    DOREPLIFETIME(AHW09PlayerState, bActedThisTurn);
}

void AHW09PlayerState::IncrementAttempt()
{
    if (HasAuthority())
    {
        AttemptCount = FMath::Min(AttemptCount + 1, MaxAttemptCount);
    }
}

void AHW09PlayerState::ResetTurnActivity()
{
    if (HasAuthority())
    {
        bActedThisTurn = false;
    }
}

void AHW09PlayerState::MarkActedThisTurn()
{
    if (HasAuthority())
    {
        bActedThisTurn = true;
    }
}

void AHW09PlayerState::ResetAttempts()
{
    if (HasAuthority())
    {
        AttemptCount   = 0;
        bActedThisTurn = false;
    }
}
