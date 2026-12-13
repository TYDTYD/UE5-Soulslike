// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ItemDefinitionData.h"
#include "SoullikeGameInstance.generated.h"

/**
 * 
 */
UCLASS()
class SOULLIKE_API USoullikeGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Game")
	void OpenGame();

	static const FItemDefinitionData* FindItemDefinition(const UObject* WorldContext, FName DefinitionId);

	UFUNCTION(BlueprintPure, Category="Inventory")
	bool GetItemDefinition(FName DefinitionId, FItemDefinitionData& OutDefinition) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Inventory", meta=(RequiredAssetDataTags="RowStructure=/Script/Soullike.ItemDefinitionData"))
	TObjectPtr<UDataTable> ItemDefinitions;

	UPROPERTY(EditDefaultsOnly, Category = "Game|Maps")
	TSoftObjectPtr<UWorld> MainLevel;

};
