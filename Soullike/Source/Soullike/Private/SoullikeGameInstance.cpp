// Fill out your copyright notice in the Description page of Project Settings.


#include "SoullikeGameInstance.h"
#include "Kismet/GameplayStatics.h"

const FItemDefinitionData* USoullikeGameInstance::FindItemDefinition(const UObject* WorldContext, FName DefinitionId)
{
	if (!WorldContext || DefinitionId.IsNone())
		return nullptr;

	const USoullikeGameInstance* Game = Cast<USoullikeGameInstance>(UGameplayStatics::GetGameInstance(WorldContext));
	return Game && Game->ItemDefinitions
		? Game->ItemDefinitions->FindRow<FItemDefinitionData>(DefinitionId, TEXT("ItemDefinitions"), false)
		: nullptr;
}

bool USoullikeGameInstance::GetItemDefinition(FName DefinitionId, FItemDefinitionData& OutDefinition) const
{
	const FItemDefinitionData* Row = FindItemDefinition(this, DefinitionId);
	OutDefinition = Row ? *Row : FItemDefinitionData();
	return Row != nullptr;
}

void USoullikeGameInstance::OpenGame()
{
	if (MainLevel.IsNull()) 
	{
		UE_LOG(LogTemp, Error, TEXT("MainLevel is not set in SoullikeGameInstance"));
		return;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainLevel);
}
