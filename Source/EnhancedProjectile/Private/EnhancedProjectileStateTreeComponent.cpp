// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileStateTreeComponent.h"

UEnhancedProjectileStateTreeComponent::UEnhancedProjectileStateTreeComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetStartLogicAutomatically(false);
}

void UEnhancedProjectileStateTreeComponent::SetProjectileStateTree(UStateTree* NewStateTree, bool bRestartIfRunning)
{
	if (HasAnyFlags(RF_BeginDestroyed) || IsUnreachable() || IsBeingDestroyed())
	{
		return;
	}

	if (IsRunning())
	{
		if (!bRestartIfRunning)
		{
			return;
		}
		StopLogic(TEXT("Changing enhanced projectile StateTree"));
	}

	SetStateTree(NewStateTree);

	if (NewStateTree)
	{
		StartLogic();
	}
}

void UEnhancedProjectileStateTreeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAnyFlags(RF_BeginDestroyed) || IsUnreachable())
	{
		bIsRunning = false;
		bIsPaused = false;
		DisableTick();
		UActorComponent::EndPlay(EndPlayReason);
		return;
	}

	Super::EndPlay(EndPlayReason);
}
