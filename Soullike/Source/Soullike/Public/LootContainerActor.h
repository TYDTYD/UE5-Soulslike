#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionTarget.h"
#include "LootContainerActor.generated.h"

class UBoxComponent;
class UInventoryComponent;
class UStaticMeshComponent;
class UWidgetComponent;

UCLASS(Blueprintable)
class SOULLIKE_API ALootContainerActor : public AActor, public IInteractionTarget
{
    GENERATED_BODY()

public:
    ALootContainerActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    TObjectPtr<UBoxComponent> ContainerCollision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    TObjectPtr<UStaticMeshComponent> ContainerMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    TObjectPtr<UInventoryComponent> InventoryComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    TObjectPtr<UWidgetComponent> InteractionWidget;

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual bool Interact_Implementation(AActor* Interactor) override;
    virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;
};
