#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionTarget.h"
#include "LootContainerActor.generated.h"

class UBoxComponent;
class UInventoryComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class ASoullikePlayerController;

UCLASS(Blueprintable)
class SOULLIKE_API ALootContainerActor : public AActor, public IInteractionTarget
{
    GENERATED_BODY()

public:
    ALootContainerActor();

    UFUNCTION(BlueprintPure, Category="Loot")
    bool IsInUse() const { return bInUse; }

    bool IsLootingBy(const ASoullikePlayerController* Player) const;
    bool IsWithinReach(const APawn* Pawn) const;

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

protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    friend class ASoullikePlayerController;
    bool TryStartLooting(ASoullikePlayerController* Player);
    void EndLooting(ASoullikePlayerController* Player);

    UPROPERTY(Replicated)
    bool bInUse = false;

    TWeakObjectPtr<ASoullikePlayerController> CurrentLooter;
};
