#include "LootContainerActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "UIManagerComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    UUIManagerComponent* FindLootUIManager(AActor* Interactor)
    {
        APawn* Pawn = Cast<APawn>(Interactor);
        if (!IsValid(Pawn) || !Pawn->FindComponentByClass<UInventoryComponent>())
            return nullptr;

        APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
        return IsValid(PC) && PC->IsLocalController() ? PC->FindComponentByClass<UUIManagerComponent>() : nullptr;
    }
}

ALootContainerActor::ALootContainerActor()
{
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
    return IsValid(InventoryComponent) && IsValid(FindLootUIManager(Interactor));
}

bool ALootContainerActor::Interact_Implementation(AActor* Interactor)
{
    UUIManagerComponent* Manager = FindLootUIManager(Interactor);
    return IsValid(Manager) && Manager->OpenInteractInventory(InventoryComponent);
}

void ALootContainerActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
    InteractionWidget->SetVisibility(bFocused);
}
