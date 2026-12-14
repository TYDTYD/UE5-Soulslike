// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SoullikePlayerController.generated.h"

class ALootContainerActor;
class UInventoryComponent;

/**
 * 
 */
UCLASS()
class SOULLIKE_API ASoullikePlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnUnPossess() override;

	virtual void SetupInputComponent() override;

	ASoullikePlayerController();

public:
	bool RequestLoot(ALootContainerActor* Target);
	bool IsViewingLoot(const UInventoryComponent* Inventory) const;
	void NotifyLootClosed();

	/** Also usable by death handlers that keep the pawn possessed. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Inventory|Loot")
	void ReleaseLoot();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<class UUIManagerComponent> UIManagerComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputMappingContext> UIMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> UIAction;

private:
	friend class UUIManagerComponent;
	friend class APlayerCharacter;
	void RefreshInputContexts();
	void ClearInputContexts();

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<class UInputMappingContext> CombatMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<class UInputMappingContext> SystemMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<class UInputMappingContext> ActiveGameplayContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<class UInputAction> QuickMenuAction;

	bool bInputContextsReady = false;

	UFUNCTION(Server, Reliable)
	void ServerRequestLoot(ALootContainerActor* Target);

	UFUNCTION(Server, Reliable)
	void ServerEndLoot(FGuid SessionId);

	UFUNCTION(Client, Reliable)
	void ClientOpenLoot(ALootContainerActor* Target, FGuid SessionId);

	UFUNCTION(Client, Reliable)
	void ClientCloseLoot(FGuid SessionId);

	void ValidateLoot();
	FTimerHandle LootTimer;
	TWeakObjectPtr<ALootContainerActor> ServerLootTarget;
	TWeakObjectPtr<APawn> LootPawn;
	FGuid ServerLootId;
	TWeakObjectPtr<ALootContainerActor> ViewedLootTarget;
	FGuid ViewedLootId;
};

