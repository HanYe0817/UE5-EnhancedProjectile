// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FEnhancedProjectileTask_PlayFX::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_PlayFX::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	if (!InstanceData.bShouldPlay)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	const AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	FName FXName = InstanceData.FXName;
	if (InstanceData.SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason)
	{
		switch (Projectile.GetDestroyReason())
		{
		case EEnhancedProjectileDestroyReason::Impact:
			FXName = InstanceData.ImpactFXName;
			break;
		case EEnhancedProjectileDestroyReason::DistanceLimit:
			FXName = InstanceData.DistanceLimitFXName;
			break;
		case EEnhancedProjectileDestroyReason::TimeLimit:
			FXName = InstanceData.TimeLimitFXName;
			break;
		case EEnhancedProjectileDestroyReason::ReturnCompleted:
			FXName = InstanceData.ReturnCompletedFXName;
			break;
		case EEnhancedProjectileDestroyReason::Detonate:
			FXName = InstanceData.DetonateFXName;
			break;
		case EEnhancedProjectileDestroyReason::Manual:
			FXName = InstanceData.ManualFXName;
			break;
		case EEnhancedProjectileDestroyReason::Unknown:
		default:
			FXName = InstanceData.DefaultFXName;
			break;
		}

		if (FXName == NAME_None)
		{
			FXName = InstanceData.DefaultFXName;
		}
	}

	const bool bPlayed = Projectile.PlayFX(FXName);
	return (bPlayed || !InstanceData.bFailIfFXMissing) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}
