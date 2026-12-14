#include "UIManagerComponent.h"
#include "InventoryComponent.h"
#include "SoullikeGameInstance.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"

namespace
{
    FText SlotName(const FItemInstanceData* Item, const FItemDefinitionData* Row)
    {
        if (!Item)
            return FText::GetEmpty();
        return Row && !Row->ItemName.IsEmpty() ? Row->ItemName : FText::FromName(Item->DefinitionId);
    }

    void UpdateSlot(UUserWidget* HUD, const FString& Prefix, const FItemInstanceData* Item, bool bActive)
    {
        const auto* Row = Item ? USoullikeGameInstance::FindItemDefinition(HUD, Item->DefinitionId) : nullptr;
        const bool bIcon = Row && !Row->ItemIcon.IsNull();
        const auto Show = ESlateVisibility::HitTestInvisible;
        const auto Hide = ESlateVisibility::Collapsed;
        if (auto* Icon = Cast<UImage>(HUD->GetWidgetFromName(FName(*(Prefix + TEXT("Icon"))))))
        {
            Icon->SetVisibility(bIcon ? Show : Hide);
            if (bIcon)
                Icon->SetBrushFromSoftTexture(Row->ItemIcon);
        }
        if (auto* Label = Cast<UTextBlock>(HUD->GetWidgetFromName(FName(*(Prefix + TEXT("Label"))))))
        {
            Label->SetText(SlotName(Item, Row));
            Label->SetVisibility(Item && !bIcon ? Show : Hide);
        }
        if (auto* Mark = HUD->GetWidgetFromName(FName(*(Prefix + TEXT("Active")))))
            Mark->SetVisibility(bActive && Item ? Show : Hide);
    }
}

void UUIManagerComponent::OnPlayerPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
    CancelQuickMenu();
    if (UInventoryComponent* Previous = PlayerItems.Get())
    {
        Previous->OnChangeItem.RemoveDynamic(this, &ThisClass::RefreshLoadout);
        Previous->OnSlotSelectionChanged.RemoveDynamic(this, &ThisClass::RefreshLoadout);
    }
    PlayerItems = NewPawn ? NewPawn->FindComponentByClass<UInventoryComponent>() : nullptr;
    if (auto* Inventory = PlayerItems.Get())
    {
        Inventory->OnChangeItem.AddUniqueDynamic(this, &ThisClass::RefreshLoadout);
        Inventory->OnSlotSelectionChanged.AddUniqueDynamic(this, &ThisClass::RefreshLoadout);
    }
    RefreshLoadout();
}

void UUIManagerComponent::RefreshLoadout()
{
    auto* Inventory = PlayerItems.Get();
    const auto* Quick = Inventory ? Inventory->FindSlot(EInventoryArea::Quick, Inventory->SelectedQuickSlotIndex) : nullptr;
    if (IsValid(MainHUDWidget))
    {
        for (int32 Index = 0; Index < 2; ++Index)
        {
            const auto* Item = Inventory ? Inventory->FindSlot(EInventoryArea::Weapon, Index) : nullptr;
            UpdateSlot(MainHUDWidget, Index == 0 ? TEXT("Weapon1") : TEXT("Weapon2"), Item,
                Inventory && Inventory->ActiveWeaponSlotIndex == Index);
        }
        UpdateSlot(MainHUDWidget, TEXT("Consumable"), Quick, false);
        if (auto* Count = Cast<UTextBlock>(MainHUDWidget->GetWidgetFromName(TEXT("QuickCount"))))
        {
            Count->SetVisibility(Quick ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
            if (Quick)
                Count->SetText(FText::FromString(FString::Printf(TEXT("×%d"), Quick->Quantity)));
        }
    }

    UPopupWidgetBase* Menu = PopupInstances.FindRef(EPopupType::ConsumableMenu);
    if (!Inventory || !Menu || !OpenPopupStack.Contains(Menu))
        return;
    auto* Choices = Cast<UHorizontalBox>(Menu->GetWidgetFromName(TEXT("Choices")));
    if (!Choices)
        return;
    Choices->ClearChildren();
    for (int32 Index = 0; Index < Inventory->QuickSlotCount; ++Index)
    {
        const auto* Item = Inventory->FindSlot(EInventoryArea::Quick, Index);
        const auto* Row = Item ? USoullikeGameInstance::FindItemDefinition(this, Item->DefinitionId) : nullptr;
        UButton* Button = Menu->WidgetTree->ConstructWidget<UButton>();
        USizeBox* Box = Menu->WidgetTree->ConstructWidget<USizeBox>();
        UTextBlock* Text = Menu->WidgetTree->ConstructWidget<UTextBlock>();
        Box->SetWidthOverride(FMath::Min(132.f, 1180.f / Inventory->QuickSlotCount));
        Box->SetHeightOverride(100.f);
        Button->SetIsEnabled(Item != nullptr);
        Button->SetBackgroundColor(Item && Item == Quick ? FLinearColor(1.f, .65f, .2f) : FLinearColor(.3f, .33f, .36f));
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = 14;
        Text->SetFont(Font);
        Text->SetJustification(ETextJustify::Center);
        Text->SetText(Item ? FText::FromString(FString::Printf(TEXT("%s\n×%d"),
            *SlotName(Item, Row).ToString(), Item->Quantity)) : FText::FromString(TEXT("—")));
        Button->SetContent(Text);
        Box->SetContent(Button);
        Choices->AddChildToHorizontalBox(Box)->SetPadding(FMargin(4.f));
    }
}

void UUIManagerComponent::BeginQuickMenuInput()
{
    bCanOpenQuickMenu = !HasOpenPopups() && PlayerItems.IsValid();
}

void UUIManagerComponent::OpenQuickMenu()
{
    if (!bCanOpenQuickMenu)
        return;
    bCanOpenQuickMenu = false;
    if (!HasOpenPopups() && PlayerItems.IsValid() && OpenPopup(EPopupType::ConsumableMenu))
        RefreshLoadout();
}

void UUIManagerComponent::ConfirmQuickMenu()
{
    FinishQuickMenu(true);
}

void UUIManagerComponent::CancelQuickMenu()
{
    FinishQuickMenu(false);
}

void UUIManagerComponent::FinishQuickMenu(bool bConfirm)
{
    bCanOpenQuickMenu = false;
    UPopupWidgetBase* Menu = PopupInstances.FindRef(EPopupType::ConsumableMenu);
    if (!Menu || !OpenPopupStack.Contains(Menu))
        return;
    int32 Hovered = INDEX_NONE;
    if (bConfirm && OpenPopupStack.Last() == Menu)
    {
        if (auto* Choices = Cast<UHorizontalBox>(Menu->GetWidgetFromName(TEXT("Choices"))))
        {
            for (int32 Index = 0; Index < Choices->GetChildrenCount(); ++Index)
                if (Choices->GetChildAt(Index)->IsHovered())
                {
                    Hovered = Index;
                    break;
                }
        }
    }
    ClosePopup(Menu);
    if (Hovered != INDEX_NONE && PlayerItems.IsValid())
        PlayerItems->SelectSlot(EInventoryArea::Quick, Hovered);
}
