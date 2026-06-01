// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

bool FEnhancedProjectileTask_AcquireTarget::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_AcquireTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	UWorld* World = Projectile.GetWorld();
	if (!World || InstanceData.Radius <= 0.0f)
	{
		return EStateTreeRunStatus::Failed;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(InstanceData.ObjectChannel);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnhancedProjectileAcquireTarget), false, &Projectile);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(
		Overlaps,
		Projectile.GetActorLocation(),
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(InstanceData.Radius),
		QueryParams);

	AActor* BestActor = nullptr;
	USceneComponent* BestComponent = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();

	const FVector ProjectileLocation = Projectile.GetActorLocation();
	const FVector Forward = Projectile.GetActorForwardVector();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Candidate == &Projectile)
		{
			continue;
		}

		if (InstanceData.TargetClass && !Candidate->IsA(InstanceData.TargetClass))
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - ProjectileLocation;
		const float DistanceSq = ToCandidate.SizeSquared();
		const FVector Direction = ToCandidate.GetSafeNormal();
		if (FVector::DotProduct(Forward, Direction) < InstanceData.MinimumForwardDot)
		{
			continue;
		}

		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestActor = Candidate;
			BestComponent = Overlap.GetComponent();
		}
	}

	if (!BestActor)
	{
		return EStateTreeRunStatus::Failed;
	}

	Projectile.SetCurrentTarget(BestActor, BestComponent ? BestComponent : BestActor->GetRootComponent());
	return EStateTreeRunStatus::Succeeded;
}
