// Fill out your copyright notice in the Description page of Project Settings.


#include "SoullikePlayerController.h"
#include "EnhancedInputComponent.h"
#include "UIManagerComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "LootContainerActor.h"
#include "TimerManager.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "PlayerCharacter.h"
#include "UObject/ConstructorHelpers.h"

bool ASoullikePlayerController::RequestLoot(ALootContainerActor* Target)
{
	if (!IsLocalController() || !IsValid(Target) || ViewedLootId.IsValid() || Target->IsInUse())
		return false;

	ServerRequestLoot(Target);
	// Remote clients report request dispatch. Only the server can grant access.
	return !HasAuthority() || (IsValid(Target) && IsViewingLoot(Target->InventoryComponent));
}

void ASoullikePlayerController::ServerRequestLoot_Implementation(ALootContainerActor* Target)
{
	APawn* InteractingPawn = GetPawn();
	if (ServerLootId.IsValid() || !IsValid(Target) || !IsValid(InteractingPawn) || Target->GetWorld() != GetWorld())
		return;

	UInteractionComponent* Interaction = InteractingPawn->FindComponentByClass<UInteractionComponent>();
	if (!Interaction || !Target->IsWithinReach(InteractingPawn))
		return;

	// Repeat the same range, facing, visibility and candidate checks on the server.
	Interaction->UpdateInteractionTarget();
	if (!IsValid(Target) || GetPawn() != InteractingPawn || ServerLootId.IsValid()
		|| Interaction->CurrentTarget != Target || !Target->TryStartLooting(this))
		return;

	ServerLootTarget = Target;
	LootPawn = InteractingPawn;
	ServerLootId = FGuid::NewGuid();
	GetWorldTimerManager().SetTimer(LootTimer, this, &ThisClass::ValidateLoot, 0.1f, true);
	ClientOpenLoot(Target, ServerLootId);
}

void ASoullikePlayerController::ValidateLoot()
{
	ALootContainerActor* Target = ServerLootTarget.Get();
	if (!Target || !Target->IsLootingBy(this) || !IsValid(Target->InventoryComponent)
		|| !LootPawn.IsValid() || LootPawn.Get() != GetPawn() || !Target->IsWithinReach(GetPawn()))
		ReleaseLoot();
}

void ASoullikePlayerController::ReleaseLoot()
{
	if (!HasAuthority() || !ServerLootId.IsValid())
		return;

	const FGuid ClosingId = ServerLootId;
	ServerLootId.Invalidate();
	GetWorldTimerManager().ClearTimer(LootTimer);
	if (ALootContainerActor* Target = ServerLootTarget.Get())
		Target->EndLooting(this);
	ServerLootTarget.Reset();
	LootPawn.Reset();
	if (!IsActorBeingDestroyed())
		ClientCloseLoot(ClosingId);
}

void ASoullikePlayerController::ServerEndLoot_Implementation(FGuid SessionId)
{
	if (ServerLootId == SessionId)
		ReleaseLoot();
}

bool ASoullikePlayerController::IsViewingLoot(const UInventoryComponent* Inventory) const
{
	return ViewedLootId.IsValid() && ViewedLootTarget.IsValid() && IsValid(Inventory)
		&& ViewedLootTarget->InventoryComponent.Get() == Inventory;
}

void ASoullikePlayerController::ClientOpenLoot_Implementation(ALootContainerActor* Target, FGuid SessionId)
{
	ViewedLootId = SessionId;
	ViewedLootTarget = Target;
	if (!IsValid(Target) || !IsValid(GetPawn()) || !IsValid(UIManagerComponent)
		|| !UIManagerComponent->OpenInteractInventory(Target->InventoryComponent))
		NotifyLootClosed();
}

void ASoullikePlayerController::NotifyLootClosed()
{
	if (!ViewedLootId.IsValid())
		return;
	const FGuid ClosingId = ViewedLootId;
	ViewedLootId.Invalidate();
	ViewedLootTarget.Reset();
	ServerEndLoot(ClosingId);
}

void ASoullikePlayerController::ClientCloseLoot_Implementation(FGuid SessionId)
{
	// An old close notification must never close a subsequently opened container.
	if (ViewedLootId != SessionId)
		return;
	ViewedLootId.Invalidate();
	ViewedLootTarget.Reset();
	if (IsValid(UIManagerComponent))
		UIManagerComponent->CloseInteractInventory();
}

void ASoullikePlayerController::OnUnPossess()
{
	ReleaseLoot();
	Super::OnUnPossess();
	RefreshInputContexts();
}

void ASoullikePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseLoot();
	ViewedLootId.Invalidate();
	ViewedLootTarget.Reset();
	bInputContextsReady = false;
	ClearInputContexts();
	Super::EndPlay(EndPlayReason);
}

void ASoullikePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();	
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (Input && QuickMenuAction && UIManagerComponent)
	{
		auto* UI = UIManagerComponent.Get();
		Input->BindAction(QuickMenuAction, ETriggerEvent::Started, UI, &UUIManagerComponent::BeginQuickMenuInput);
		Input->BindAction(QuickMenuAction, ETriggerEvent::Triggered, UI, &UUIManagerComponent::OpenQuickMenu);
		Input->BindAction(QuickMenuAction, ETriggerEvent::Completed, UI, &UUIManagerComponent::ConfirmQuickMenu);
		Input->BindAction(QuickMenuAction, ETriggerEvent::Canceled, UI, &UUIManagerComponent::CancelQuickMenu);
	}
	if (Input && UIAction && UIManagerComponent)
	{
		Input->BindAction(UIAction, ETriggerEvent::Started, UIManagerComponent.Get(), &UUIManagerComponent::ToggleInventory);
	}
}

ASoullikePlayerController::ASoullikePlayerController()
{
	UIManagerComponent = CreateDefaultSubobject<UUIManagerComponent>(TEXT("UIManagerComponent"));

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Combat(TEXT("/Game/Input/IMC_Combat.IMC_Combat"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> System(TEXT("/Game/Input/IMC_System.IMC_System"));
	static ConstructorHelpers::FObjectFinder<UInputAction> QuickMenu(TEXT("/Game/Input/Actions/UI/IA_ConsumableMenu.IA_ConsumableMenu"));
	QuickMenuAction = QuickMenu.Object;
	CombatMappingContext = Combat.Object;
	SystemMappingContext = System.Object;
}

void ASoullikePlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
		return;

	bInputContextsReady = true;
	RefreshInputContexts();
	if (!UIManagerComponent->HasOpenPopups())
	{
		SetInputMode(FInputModeGameOnly());
		FlushPressedKeys();
		bShowMouseCursor = false;
	}
}

void ASoullikePlayerController::RefreshInputContexts()
{
	if (!bInputContextsReady)
		return;

	ULocalPlayer* Local = GetLocalPlayer();
	auto* Input = Local ? Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Input)
		return;

	const bool bPopup = UIManagerComponent->HasOpenPopups();
	const APlayerCharacter* PlayerPawn = Cast<APlayerCharacter>(GetPawn());
	UInputMappingContext* Gameplay = PlayerPawn && !bPopup ? PlayerPawn->DefaultMappingContext.Get() : nullptr;
	if (ActiveGameplayContext && ActiveGameplayContext != Gameplay)
		Input->RemoveMappingContext(ActiveGameplayContext);
	ActiveGameplayContext = Gameplay;

	// Leave unrelated local-player contexts intact. Rebuild after current input dispatch.
	auto SetContext = [Input](UInputMappingContext* Context, int32 Priority, bool bEnabled)
	{
		if (!Context || Input->HasMappingContext(Context) == bEnabled)
			return;
		if (bEnabled)
			Input->AddMappingContext(Context, Priority);
		else
			Input->RemoveMappingContext(Context);
	};
	SetContext(Gameplay, 0, true);
	SetContext(CombatMappingContext, 10, PlayerPawn && !bPopup);
	SetContext(UIMappingContext, 20, true);
	SetContext(SystemMappingContext, 30, !bPopup);
}

void ASoullikePlayerController::ClearInputContexts()
{
	ULocalPlayer* Local = GetLocalPlayer();
	auto* Input = Local ? Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Input)
		return;
	for (UInputMappingContext* Context : { ActiveGameplayContext.Get(), CombatMappingContext.Get(),
		UIMappingContext.Get(), SystemMappingContext.Get() })
	{
		if (Context && Input->HasMappingContext(Context))
			Input->RemoveMappingContext(Context);
	}
	ActiveGameplayContext = nullptr;
}

