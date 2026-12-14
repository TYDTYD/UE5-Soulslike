#include "PopupWidgetBase.h"
#include "InputCoreTypes.h"
#include "SoullikePlayerController.h"
#include "UIManagerComponent.h"

UPopupWidgetBase::UPopupWidgetBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    SetIsFocusable(true);
}

void UPopupWidgetBase::OpenPopup()
{
    SetVisibility(ESlateVisibility::Visible);
    NativeOnPopupOpened();
}

void UPopupWidgetBase::ClosePopup()
{
    SetVisibility(ESlateVisibility::Collapsed);
    NativeOnPopupClosed();
}

void UPopupWidgetBase::NativeOnPopupOpened()
{
    OnPopupOpened();
}

void UPopupWidgetBase::NativeOnPopupClosed()
{
    OnPopupClosed();
}

void UPopupWidgetBase::RequestClose()
{
    OnCloseRequested.Broadcast(this);
}

UWidget* UPopupWidgetBase::GetInitialFocusTarget_Implementation() const
{
    return nullptr;
}

void UPopupWidgetBase::FocusPopup()
{
    if (APlayerController* PC = GetOwningPlayer())
    {
        UWidget* Target = GetInitialFocusTarget();
        (Target ? Target : this)->SetUserFocus(PC);
    }
}

FReply UPopupWidgetBase::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
    if (ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(GetOwningPlayer()))
    {
        if (PC->UIManagerComponent && PC->UIManagerComponent->HandlePopupShortcut(this, KeyEvent))
            return FReply::Handled();
        if (KeyEvent.GetKey() == EKeys::Escape)
            return FReply::Unhandled();
    }
    if (KeyEvent.GetKey() == EKeys::Escape || KeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right)
    {
        if (!KeyEvent.IsRepeat())
            RequestClose();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}
