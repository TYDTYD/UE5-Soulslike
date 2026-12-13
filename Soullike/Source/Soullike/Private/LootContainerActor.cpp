#include "LootContainerActor.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InteractionComponent.h"
#include "SoullikePlayerController.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ALootContainerActor::ALootContainerActor()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = false;
    ContainerCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ContainerCollision"));
    SetRootComponent(ContainerCollision);
    ContainerCollision->InitBoxExtent(FVector(50.f));
    ContainerCollision->SetCollisionProfileName(TEXT("BlockAllDynamic"));

    ContainerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ContainerMesh"));
    ContainerMesh->SetupAttachment(ContainerCollision);
    ContainerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded())
        ContainerMesh->SetStaticMesh(Cube.Object);

    InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
    InteractionWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractionWidget"));
    InteractionWidget->SetupAttachment(ContainerCollision);
    InteractionWidget->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
    InteractionWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InteractionWidget->SetWidgetSpace(EWidgetSpace::Screen);
    InteractionWidget->SetDrawAtDesiredSize(true);
    InteractionWidget->SetVisibility(false);
}

bool ALootContainerActor::CanInteract_Implementation(AActor* Interactor) const
{
    const APawn* Pawn = Cast<APawn>(Interactor);
    return !bInUse && IsValid(InventoryComponent) && IsValid(Pawn)
        && Cast<ASoullikePlayerController>(Pawn->GetController()) && Pawn->FindComponentByClass<UInventoryComponent>();
}

bool ALootContainerActor::Interact_Implementation(AActor* Interactor)
{
    APawn* Pawn = Cast<APawn>(Interactor);
    ASoullikePlayerController* PC = IsValid(Pawn) ? Cast<ASoullikePlayerController>(Pawn->GetController()) : nullptr;
    return IsValid(PC) && PC->RequestLoot(this);
}

void ALootContainerActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
    const APawn* Pawn = Cast<APawn>(Interactor);
    if (Pawn && Pawn->IsLocallyControlled())
        InteractionWidget->SetVisibility(bFocused);
}

bool ALootContainerActor::IsWithinReach(const APawn* Pawn) const
{
    const UInteractionComponent* Interaction = IsValid(Pawn) ? Pawn->FindComponentByClass<UInteractionComponent>() : nullptr;
    const USphereComponent* Sphere = Interaction ? Interaction->SearchSphere.Get() : nullptr;
    if (!IsValid(Sphere) || !IsValid(ContainerCollision) || !ContainerCollision->IsQueryCollisionEnabled())
        return false;

    // Match the authored search sphere against the rotated container box.
    const FVector LocalCenter = ContainerCollision->GetComponentTransform().InverseTransformPositionNoScale(
        Sphere->GetComponentLocation());
    const FVector Extent = ContainerCollision->GetScaledBoxExtent();
    return FBox(-Extent, Extent).ComputeSquaredDistanceToPoint(LocalCenter) <= FMath::Square(Sphere->GetScaledSphereRadius());
}

bool ALootContainerActor::IsLootingBy(const ASoullikePlayerController* Player) const
{
    return HasAuthority() && bInUse && Player && CurrentLooter.Get() == Player;
}

bool ALootContainerActor::TryStartLooting(ASoullikePlayerController* Player)
{
    if (!HasAuthority() || bInUse || !IsValid(InventoryComponent) || !IsValid(Player)
        || !IsWithinReach(Player->GetPawn()))
        return false;

    CurrentLooter = Player;
    bInUse = true;
    ForceNetUpdate();
    return true;
}

void ALootContainerActor::EndLooting(ASoullikePlayerController* Player)
{
    if (!HasAuthority() || !bInUse || (CurrentLooter.IsValid() && CurrentLooter.Get() != Player))
        return;

    CurrentLooter.Reset();
    bInUse = false;
    ForceNetUpdate();
}

void ALootContainerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (ASoullikePlayerController* PC = CurrentLooter.Get())
        PC->ReleaseLoot();
    CurrentLooter.Reset();
    bInUse = false;
    Super::EndPlay(EndPlayReason);
}

void ALootContainerActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ALootContainerActor, bInUse);
}
