// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HW09ChatWidget.generated.h"

class UScrollBox;
class UEditableTextBox;
class UButton;
class AHW09PlayerController;

UCLASS()
class HW09_API UHW09ChatWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void AddMessage(const FString& Message);
    void SetOwningController(AHW09PlayerController* InController);

    /** 턴 외 입력 차단 / 허용 */
    void SetInputEnabled(bool bEnabled);

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void OnSendButtonClicked();

    UFUNCTION()
    void OnInputCommitted(const FText& Text, ETextCommit::Type CommitMethod);

    UPROPERTY(meta = (BindWidget))
    UScrollBox* ChatScrollBox;

    UPROPERTY(meta = (BindWidget))
    UEditableTextBox* InputBox;

    UPROPERTY(meta = (BindWidgetOptional))
    UButton* SendButton;

private:
    UPROPERTY()
    AHW09PlayerController* OwningController;

    void SubmitInput();
};
