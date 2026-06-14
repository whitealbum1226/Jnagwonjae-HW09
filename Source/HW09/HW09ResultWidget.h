// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HW09ResultWidget.generated.h"

class UTextBlock;

UCLASS()
class HW09_API UHW09ResultWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 결과 표시 (자동으로 숨김 타이머 시작)
    void ShowResult(const FString& Message, bool bIsWin);

protected:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* ResultText;

private:
    FTimerHandle HideTimerHandle;

    void HideWidget();
};
