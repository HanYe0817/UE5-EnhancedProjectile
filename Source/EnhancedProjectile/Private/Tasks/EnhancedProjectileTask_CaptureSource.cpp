// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "GameFramework/Pawn.h"

bool FEnhancedProjectileTask_CaptureSource::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_CaptureSource::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	switch (InstanceData.CaptureMode)
	{
	case EEnhancedProjectileSourceCaptureMode::OwnerRoot:
		if (AActor* Owner = Projectile.GetOwner())
		{
			Projectile.SetProjectileSource(Owner, Owner->GetRootComponent(), InstanceData.SocketName);
			return EStateTreeRunStatus::Succeeded;
		}
		break;
	case EEnhancedProjectileSourceCaptureMode::InstigatorRoot:
		if (APawn* Instigator = Projectile.GetInstigator())
		{
			Projectile.SetProjectileSource(Instigator, Instigator->GetRootComponent(), InstanceData.SocketName);
			return EStateTreeRunStatus::Succeeded;
		}
		break;
	case EEnhancedProjectileSourceCaptureMode::CurrentProjectileTransform:
	default:
		Projectile.CaptureCurrentTransformAsSource();
		return EStateTreeRunStatus::Succeeded;
	}

	Projectile.CaptureCurrentTransformAsSource();
	return EStateTreeRunStatus::Succeeded;
}
