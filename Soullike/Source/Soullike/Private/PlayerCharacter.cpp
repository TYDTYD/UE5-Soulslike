// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "SoullikePlayerController.h"
#include "UIManagerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "UObject/ConstructorHelpers.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "Components/SphereComponent.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UInputAction> One(TEXT("/Game/Input/Actions/Combat/IA_WeaponSlot1.IA_WeaponSlot1"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Two(TEXT("/Game/Input/Actions/Combat/IA_WeaponSlot2.IA_WeaponSlot2"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Holster(TEXT("/Game/Input/Actions/Combat/IA_Holster.IA_Holster"));
	static ConstructorHelpers::FObjectFinder<UInputAction> Use(TEXT("/Game/Input/Actions/Combat/IA_UseConsumable.IA_UseConsumable"));
	WeaponOneAction = One.Object;
	WeaponTwoAction = Two.Object;
	HolsterAction = Holster.Object;
	UseConsumableAction = Use.Object;
	PlayerInventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("PlayerInventoryComponent"));
	PlayerInteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("PlayerInteractionComponent"));
	ItemSearchSphere = CreateDefaultSubobject<USphereComponent>(TEXT("ItemSearchSphere"));
	ItemSearchSphere->SetupAttachment(RootComponent);
	// Preserve the existing BP sphere's radius and local offset.
	ItemSearchSphere->InitSphereRadius(50.f);
	ItemSearchSphere->SetRelativeLocation(FVector(60.f, 0.f, -60.f));
	// InteractionComponent performs explicit overlap queries using this volume.
	ItemSearchSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemSearchSphere->SetGenerateOverlapEvents(false);
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	CameraBoom->TargetArmLength = 350.f;

	CameraBoom->TargetOffset = FVector(0.f, 0.f, 75.f);
	CameraBoom->SetRelativeRotation(FRotator(-15.f, 0.f, 0.f));

	CameraBoom->bUsePawnControlRotation = true;
	
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(PlayerInteractionComponent) && IsValid(ItemSearchSphere))
		PlayerInteractionComponent->InitializeInteraction(ItemSearchSphere);
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (WeaponOneAction)
			Input->BindAction(WeaponOneAction, ETriggerEvent::Started, this, &ThisClass::SelectWeapon, 0);
		if (WeaponTwoAction)
			Input->BindAction(WeaponTwoAction, ETriggerEvent::Started, this, &ThisClass::SelectWeapon, 1);
		if (HolsterAction)
			Input->BindAction(HolsterAction, ETriggerEvent::Started, this, &ThisClass::SelectWeapon, int32(INDEX_NONE));
		if (UseConsumableAction)
			Input->BindAction(UseConsumableAction, ETriggerEvent::Started, this, &ThisClass::UseConsumable);
		if (MoveAction)
			Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		if (MouseLookAction)
			Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		if (LookAction)
			Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		if (JumpAction)
		{
			Input->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::StartJumpInput);
			Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
			Input->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
		}
		if (InteractionAction)
			Input->BindAction(InteractionAction, ETriggerEvent::Started, this, &APlayerCharacter::Interact);
	}
}

void APlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(Controller))
		PC->RefreshInputContexts();
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller)
		return;

	const FVector2D Movement = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Movement.Y);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Movement.X);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	if (!Controller)
		return;

	const FVector2D LookAxis = Value.Get<FVector2D>();
	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);
}

// Context rebuilds are deferred, so a popup may already be open in this input frame.
bool APlayerCharacter::CanProcessGameplayInput() const
{
	const ASoullikePlayerController* PC = Cast<ASoullikePlayerController>(Controller);
	return Controller && (!PC || !PC->UIManagerComponent || !PC->UIManagerComponent->HasOpenPopups());
}

void APlayerCharacter::StartJumpInput()
{
	if (CanProcessGameplayInput())
		Jump();
}

void APlayerCharacter::Interact()
{
	if (CanProcessGameplayInput() && IsValid(PlayerInteractionComponent))
		PlayerInteractionComponent->TryInteract();
}

void APlayerCharacter::SelectWeapon(int32 Index)
{
	if (CanProcessGameplayInput() && PlayerInventoryComponent)
		PlayerInventoryComponent->SelectSlot(EInventoryArea::Weapon, Index);
}

void APlayerCharacter::UseConsumable()
{
	if (CanProcessGameplayInput() && PlayerInventoryComponent)
		PlayerInventoryComponent->UseQuickSlot();
}

