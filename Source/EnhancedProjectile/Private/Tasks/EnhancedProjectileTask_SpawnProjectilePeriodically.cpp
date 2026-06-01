// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Tasks/EnhancedProjectileTasks.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileLibrary.h"
#include "EnhancedProjectileMovementComponent.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	AActor* ResolveSourceOwnerActor(const AEnhancedProjectileBase& Projectile)
	{
		AActor* SourceActor = nullptr;
		if (const USceneComponent* SourceComponent = Projectile.GetSourceComponent())
		{
			SourceActor = SourceComponent->GetOwner();
		}

		if (!SourceActor)
		{
			SourceActor = Projectile.GetSourceActor();
		}

		if (!SourceActor)
		{
			SourceActor = Projectile.GetOwner();
		}

		if (!SourceActor)
		{
			SourceActor = Projectile.GetInstigator();
		}

		AActor* BestActor = SourceActor;
		for (AActor* CurrentActor = SourceActor; CurrentActor; CurrentActor = CurrentActor->GetOwner())
		{
			if (APawn* Pawn = Cast<APawn>(CurrentActor))
			{
				return Pawn;
			}
			BestActor = CurrentActor;
		}

		return BestActor;
	}

	FVector GetActorViewDirection(const AActor* Actor)
	{
		if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			if (AController* Controller = Pawn->GetController())
			{
				if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
				{
					FVector ViewLocation = FVector::ZeroVector;
					FRotator ViewRotation = FRotator::ZeroRotator;
					PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
					return ViewRotation.Vector().GetSafeNormal();
				}

				return Controller->GetControlRotation().Vector().GetSafeNormal();
			}
		}
		else if (const AController* Controller = Cast<AController>(Actor))
		{
			return Controller->GetControlRotation().Vector().GetSafeNormal();
		}

		return Actor ? Actor->GetActorForwardVector() : FVector::ZeroVector;
	}

	FTransform ResolveSpawnOriginTransform(const AEnhancedProjectileBase& Projectile, EEnhancedProjectileSpawnOriginSource OriginSource)
	{
		switch (OriginSource)
		{
		case EEnhancedProjectileSpawnOriginSource::SourceTransform:
			{
				FTransform SourceTransform;
				if (Projectile.GetSourceTransform(SourceTransform, true))
				{
					return SourceTransform;
				}
			}
			break;
		case EEnhancedProjectileSpawnOriginSource::SourceOwner:
			if (const AActor* SourceOwner = ResolveSourceOwnerActor(Projectile))
			{
				return SourceOwner->GetActorTransform();
			}
			break;
		case EEnhancedProjectileSpawnOriginSource::Owner:
			if (const AActor* Owner = Projectile.GetOwner())
			{
				return Owner->GetActorTransform();
			}
			break;
		case EEnhancedProjectileSpawnOriginSource::Instigator:
			if (const APawn* Instigator = Projectile.GetInstigator())
			{
				return Instigator->GetActorTransform();
			}
			break;
		case EEnhancedProjectileSpawnOriginSource::Projectile:
		default:
			break;
		}

		return Projectile.GetActorTransform();
	}

	FVector ResolveSpawnDirection(const AEnhancedProjectileBase& Projectile, const FEnhancedProjectileTask_SpawnProjectilePeriodicallyInstanceData& InstanceData)
	{
		FVector Direction = FVector::ZeroVector;

		switch (InstanceData.DirectionSource)
		{
		case EEnhancedProjectileSpawnDirectionSource::SourceForward:
			{
				FTransform SourceTransform;
				if (Projectile.GetSourceTransform(SourceTransform, true))
				{
					Direction = SourceTransform.GetUnitAxis(EAxis::X);
				}
			}
			break;
		case EEnhancedProjectileSpawnDirectionSource::SourceOwnerForward:
			if (const AActor* SourceOwner = ResolveSourceOwnerActor(Projectile))
			{
				Direction = SourceOwner->GetActorForwardVector();
			}
			break;
		case EEnhancedProjectileSpawnDirectionSource::SourceOwnerViewDirection:
			Direction = GetActorViewDirection(ResolveSourceOwnerActor(Projectile));
			break;
		case EEnhancedProjectileSpawnDirectionSource::OwnerForward:
			if (const AActor* Owner = Projectile.GetOwner())
			{
				Direction = Owner->GetActorForwardVector();
			}
			break;
		case EEnhancedProjectileSpawnDirectionSource::OwnerViewDirection:
			Direction = GetActorViewDirection(Projectile.GetOwner());
			break;
		case EEnhancedProjectileSpawnDirectionSource::InstigatorForward:
			if (const APawn* Instigator = Projectile.GetInstigator())
			{
				Direction = Instigator->GetActorForwardVector();
			}
			break;
		case EEnhancedProjectileSpawnDirectionSource::InstigatorViewDirection:
			Direction = GetActorViewDirection(Projectile.GetInstigator());
			break;
		case EEnhancedProjectileSpawnDirectionSource::WorldDirection:
			Direction = InstanceData.WorldDirection;
			break;
		case EEnhancedProjectileSpawnDirectionSource::ProjectileForward:
		default:
			Direction = Projectile.GetActorForwardVector();
			break;
		}

		Direction = Direction.GetSafeNormal();
		if (Direction.IsNearlyZero())
		{
			Direction = Projectile.GetActorForwardVector();
		}

		if (!InstanceData.DirectionRotationOffset.IsNearlyZero())
		{
			Direction = (Direction.Rotation().Quaternion() * InstanceData.DirectionRotationOffset.Quaternion()).GetForwardVector();
		}

		return Direction.GetSafeNormal();
	}

	bool HasReachedSpawnLimit(const FEnhancedProjectileTask_SpawnProjectilePeriodicallyInstanceData& InstanceData)
	{
		return InstanceData.MaxSpawnCount > 0 && InstanceData.SpawnedCount >= InstanceData.MaxSpawnCount;
	}

	const FEnhancedProjectileSpawnInfo* ResolveSpawnInfo(const AEnhancedProjectileBase& Projectile, FName SpawnKey)
	{
		if (SpawnKey == NAME_None)
		{
			return nullptr;
		}

		if (const UEnhancedProjectileDefinition* ProjectileDefinition = Projectile.GetProjectileDefinition())
		{
			return ProjectileDefinition->SpawnProjectiles.Find(SpawnKey);
		}

		return nullptr;
	}

	bool SpawnProjectileFromTask(AEnhancedProjectileBase& Projectile, FEnhancedProjectileTask_SpawnProjectilePeriodicallyInstanceData& InstanceData)
	{
		const FEnhancedProjectileSpawnInfo* SpawnInfo = ResolveSpawnInfo(Projectile, InstanceData.SpawnKey);
		if (!SpawnInfo || !SpawnInfo->ProjectileClass)
		{
			return false;
		}

		if (InstanceData.bSpawnOnlyOnAuthority && !Projectile.HasAuthority())
		{
			++InstanceData.SpawnedCount;
			return false;
		}

		UWorld* World = Projectile.GetWorld();
		if (!World)
		{
			return false;
		}

		const FVector Direction = ResolveSpawnDirection(Projectile, InstanceData);
		if (Direction.IsNearlyZero())
		{
			return false;
		}

		const FTransform OriginTransform = ResolveSpawnOriginTransform(Projectile, InstanceData.OriginSource);
		const FVector SpawnLocation = OriginTransform.TransformPosition(InstanceData.SpawnLocationOffset);
		const FTransform SpawnTransform(Direction.Rotation(), SpawnLocation);

		AActor* SpawnOwner = Projectile.GetOwner();
		if (!SpawnOwner)
		{
			SpawnOwner = ResolveSourceOwnerActor(Projectile);
		}
		if (!SpawnOwner)
		{
			SpawnOwner = &Projectile;
		}

		APawn* SpawnInstigator = Projectile.GetInstigator();
		if (!SpawnInstigator)
		{
			SpawnInstigator = Cast<APawn>(SpawnOwner);
		}

		AEnhancedProjectileBase* SpawnedProjectile = World->SpawnActorDeferred<AEnhancedProjectileBase>(
			SpawnInfo->ProjectileClass,
			SpawnTransform,
			SpawnOwner,
			SpawnInstigator,
			SpawnInfo->CollisionHandling);

		if (!SpawnedProjectile)
		{
			return false;
		}

		SpawnedProjectile->SetOwner(SpawnOwner);
		if (SpawnInfo->ProjectileDefinition)
		{
			SpawnedProjectile->ProjectileDefinition = SpawnInfo->ProjectileDefinition;
		}

		if (SpawnInfo->bInheritSource)
		{
			if (Projectile.GetSourceComponent() || Projectile.GetSourceActor())
			{
				SpawnedProjectile->SetProjectileSource(Projectile.GetSourceActor(), Projectile.GetSourceComponent(), Projectile.GetSourceSocketName());
			}
			else if (SpawnOwner)
			{
				SpawnedProjectile->SetProjectileSource(SpawnOwner, SpawnOwner->GetRootComponent());
			}
		}

		if (Projectile.GetCurrentTargetActor() || Projectile.GetCurrentTargetComponent())
		{
			SpawnedProjectile->SetCurrentTarget(Projectile.GetCurrentTargetActor(), Projectile.GetCurrentTargetComponent());
		}
		if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = Projectile.FindComponentByClass<UEnhancedProjectileSpawnContextComponent>())
		{
			UEnhancedProjectileLibrary::ApplyProjectileSpawnContext(SpawnedProjectile, ContextComponent->Context, false, false);
		}

		SpawnedProjectile->FinishSpawning(SpawnTransform);

		if (SpawnInfo->bOverrideInitialSpeed && SpawnInfo->InitialSpeed > 0.0f)
		{
			if (UEnhancedProjectileMovementComponent* MovementComponent = SpawnedProjectile->GetProjectileMovementComponent())
			{
				MovementComponent->InitialSpeed = SpawnInfo->InitialSpeed;
				if (MovementComponent->MaxSpeed > 0.0f && MovementComponent->MaxSpeed < SpawnInfo->InitialSpeed)
				{
					MovementComponent->RequestMaxSpeed(SpawnInfo->InitialSpeed);
				}
				MovementComponent->RequestVelocityOverride(Direction * SpawnInfo->InitialSpeed);
				MovementComponent->UpdateTickRegistration();
			}
		}

		++InstanceData.SpawnedCount;
		return true;
	}
}

bool FEnhancedProjectileTask_SpawnProjectilePeriodically::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ProjectileHandle);
	return true;
}

EStateTreeRunStatus FEnhancedProjectileTask_SpawnProjectilePeriodically::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	InstanceData.Elapsed = 0.0f;
	InstanceData.SpawnedCount = 0;
	InstanceData.TimeUntilNextSpawn = FMath::Max(0.0f, InstanceData.SpawnInterval);

	if (InstanceData.SpawnKey == NAME_None)
	{
		return InstanceData.bFailIfSpawnKeyMissing ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}

	if (InstanceData.SpawnInterval <= 0.0f && !InstanceData.bSpawnOnEnter)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.bSpawnOnEnter)
	{
		const bool bSpawned = SpawnProjectileFromTask(Projectile, InstanceData);
		if (!bSpawned && InstanceData.bFailIfSpawnKeyMissing && !ResolveSpawnInfo(Projectile, InstanceData.SpawnKey))
		{
			return EStateTreeRunStatus::Failed;
		}
	}

	if (HasReachedSpawnLimit(InstanceData) || InstanceData.SpawnInterval <= 0.0f)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnhancedProjectileTask_SpawnProjectilePeriodically::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	AEnhancedProjectileBase& Projectile = Context.GetExternalData(ProjectileHandle);
	FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	if (HasReachedSpawnLimit(InstanceData))
	{
		return EStateTreeRunStatus::Succeeded;
	}

	if (InstanceData.Duration > 0.0f)
	{
		InstanceData.Elapsed += DeltaTime;
		if (InstanceData.Elapsed >= InstanceData.Duration)
		{
			return EStateTreeRunStatus::Succeeded;
		}
	}

	const float SpawnInterval = FMath::Max(UE_KINDA_SMALL_NUMBER, InstanceData.SpawnInterval);
	InstanceData.TimeUntilNextSpawn -= DeltaTime;

	while (InstanceData.TimeUntilNextSpawn <= 0.0f && !HasReachedSpawnLimit(InstanceData))
	{
		const bool bSpawned = SpawnProjectileFromTask(Projectile, InstanceData);
		if (!bSpawned && InstanceData.bFailIfSpawnKeyMissing && !ResolveSpawnInfo(Projectile, InstanceData.SpawnKey))
		{
			return EStateTreeRunStatus::Failed;
		}
		InstanceData.TimeUntilNextSpawn += SpawnInterval;
	}

	return HasReachedSpawnLimit(InstanceData) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}
