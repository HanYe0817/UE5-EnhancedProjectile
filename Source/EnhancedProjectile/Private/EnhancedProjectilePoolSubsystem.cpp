// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectilePoolSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "Engine/World.h"

bool UEnhancedProjectilePoolSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->IsGameWorld() || World->WorldType == EWorldType::PIE || World->WorldType == EWorldType::EditorPreview);
}

void UEnhancedProjectilePoolSubsystem::Deinitialize()
{
	Pools.Reset();
	ProjectileToPoolKey.Reset();
	Super::Deinitialize();
}

AEnhancedProjectileBase* UEnhancedProjectilePoolSubsystem::AcquireProjectileDeferred(
	const FEnhancedProjectilePoolRequest& Request,
	const FTransform& SpawnTransform,
	AActor* OwnerActor,
	APawn* InstigatorPawn,
	bool& bOutFromPool)
{
	bOutFromPool = false;
	if (!CanAcquireOnThisWorld(Request))
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World || !Request.ProjectileClass)
	{
		return nullptr;
	}

	const FString PoolKey = BuildPoolKey(Request.ProjectileClass, Request.Definition, Request.PoolName);
	FRuntimePool& Pool = Pools.FindOrAdd(PoolKey);
	Pool.MaxPoolSize = FMath::Max(1, Request.MaxPoolSize);
	PrunePool(Pool);

	while (!Pool.Inactive.IsEmpty())
	{
		TWeakObjectPtr<AEnhancedProjectileBase> CandidatePtr = Pool.Inactive.Pop(EAllowShrinking::No);
		AEnhancedProjectileBase* Candidate = CandidatePtr.Get();
		if (!Candidate || Candidate->IsActorBeingDestroyed())
		{
			continue;
		}

		Pool.Active.AddUnique(Candidate);
		ProjectileToPoolKey.Add(Candidate, PoolKey);
		Candidate->SetRuntimePoolKey(FName(*PoolKey));
		Candidate->OnDestroyRequestOverride.BindUObject(this, &ThisClass::HandleProjectileDestroyRequest);
		Candidate->ActivateFromPool(SpawnTransform, OwnerActor, InstigatorPawn);
		bOutFromPool = true;
		return Candidate;
	}

	if (Pool.Active.Num() + Pool.Inactive.Num() >= Pool.MaxPoolSize)
	{
		return nullptr;
	}

	AEnhancedProjectileBase* SpawnedProjectile = World->SpawnActorDeferred<AEnhancedProjectileBase>(
		Request.ProjectileClass,
		SpawnTransform,
		OwnerActor,
		InstigatorPawn,
		Request.CollisionHandling);
	if (!SpawnedProjectile)
	{
		return nullptr;
	}

	Pool.Active.AddUnique(SpawnedProjectile);
	ProjectileToPoolKey.Add(SpawnedProjectile, PoolKey);
	SpawnedProjectile->SetRuntimePoolKey(FName(*PoolKey));
	SpawnedProjectile->OnDestroyRequestOverride.BindUObject(this, &ThisClass::HandleProjectileDestroyRequest);
	return SpawnedProjectile;
}

bool UEnhancedProjectilePoolSubsystem::ReleaseProjectile(AEnhancedProjectileBase* Projectile)
{
	if (!Projectile || Projectile->IsActorBeingDestroyed())
	{
		return false;
	}

	const FString PoolKey = BuildPoolKeyForProjectile(Projectile);
	if (PoolKey.IsEmpty())
	{
		return false;
	}

	FRuntimePool* Pool = Pools.Find(PoolKey);
	if (!Pool)
	{
		return false;
	}

	PrunePool(*Pool);
	Pool->Active.Remove(Projectile);
	if (Pool->Active.Num() + Pool->Inactive.Num() > Pool->MaxPoolSize)
	{
		return false;
	}

	Pool->Inactive.AddUnique(Projectile);
	ProjectileToPoolKey.Add(Projectile, PoolKey);
	Projectile->OnDestroyRequestOverride.BindUObject(this, &ThisClass::HandleProjectileDestroyRequest);
	Projectile->DeactivateForPool();
	return true;
}

void UEnhancedProjectilePoolSubsystem::RegisterProjectile(AEnhancedProjectileBase* Projectile)
{
	if (!Projectile)
	{
		return;
	}

	const FString PoolKey = BuildPoolKeyForProjectile(Projectile);
	if (PoolKey.IsEmpty())
	{
		return;
	}

	FRuntimePool& Pool = Pools.FindOrAdd(PoolKey);
	PrunePool(Pool);
	if (Projectile->IsPooledInactive())
	{
		Pool.Inactive.AddUnique(Projectile);
		Pool.Active.Remove(Projectile);
	}
	else
	{
		Pool.Active.AddUnique(Projectile);
		Pool.Inactive.Remove(Projectile);
	}
	ProjectileToPoolKey.Add(Projectile, PoolKey);
}

void UEnhancedProjectilePoolSubsystem::UnregisterProjectile(AEnhancedProjectileBase* Projectile)
{
	if (!Projectile)
	{
		return;
	}

	FString PoolKey;
	if (const FString* ExistingPoolKey = ProjectileToPoolKey.Find(Projectile))
	{
		PoolKey = *ExistingPoolKey;
	}
	if (FRuntimePool* Pool = Pools.Find(PoolKey))
	{
		Pool->Active.Remove(Projectile);
		Pool->Inactive.Remove(Projectile);
	}
	ProjectileToPoolKey.Remove(Projectile);
	if (Projectile->OnDestroyRequestOverride.IsBoundToObject(this))
	{
		Projectile->OnDestroyRequestOverride.Unbind();
	}
}

FEnhancedProjectilePoolStats UEnhancedProjectilePoolSubsystem::GetPoolStats(TSubclassOf<AEnhancedProjectileBase> ProjectileClass, const UEnhancedProjectileDefinition* Definition, FName PoolName) const
{
	FEnhancedProjectilePoolStats Stats;
	const FString PoolKey = BuildPoolKey(ProjectileClass, Definition, PoolName);
	if (const FRuntimePool* Pool = Pools.Find(PoolKey))
	{
		Stats.ActiveCount = Pool->Active.Num();
		Stats.InactiveCount = Pool->Inactive.Num();
		Stats.TotalCount = Stats.ActiveCount + Stats.InactiveCount;
		Stats.MaxPoolSize = Pool->MaxPoolSize;
	}
	return Stats;
}

bool UEnhancedProjectilePoolSubsystem::IsProjectileTracked(const AEnhancedProjectileBase* Projectile) const
{
	return Projectile && ProjectileToPoolKey.Contains(Projectile);
}

bool UEnhancedProjectilePoolSubsystem::HandleProjectileDestroyRequest(AEnhancedProjectileBase& Projectile)
{
	return ReleaseProjectile(&Projectile);
}

void UEnhancedProjectilePoolSubsystem::NotifyProjectilePooledStateChanged(AEnhancedProjectileBase& Projectile, bool bPooledInactive)
{
	const FString PoolKey = BuildPoolKeyForProjectile(&Projectile);
	if (PoolKey.IsEmpty())
	{
		return;
	}

	FRuntimePool& Pool = Pools.FindOrAdd(PoolKey);
	PrunePool(Pool);
	if (bPooledInactive)
	{
		Pool.Active.Remove(&Projectile);
		Pool.Inactive.AddUnique(&Projectile);
	}
	else
	{
		Pool.Inactive.Remove(&Projectile);
		Pool.Active.AddUnique(&Projectile);
	}
	ProjectileToPoolKey.Add(&Projectile, PoolKey);
}

FString UEnhancedProjectilePoolSubsystem::BuildPoolKey(TSubclassOf<AEnhancedProjectileBase> ProjectileClass, const UEnhancedProjectileDefinition* Definition, FName PoolName) const
{
	const UClass* Class = ProjectileClass ? ProjectileClass.Get() : AEnhancedProjectileBase::StaticClass();
	return FString::Printf(
		TEXT("%s|%s|%s"),
		*GetPathNameSafe(Class),
		*GetPathNameSafe(Definition),
		*PoolName.ToString());
}

FString UEnhancedProjectilePoolSubsystem::BuildPoolKeyForProjectile(const AEnhancedProjectileBase* Projectile) const
{
	if (!Projectile)
	{
		return FString();
	}

	if (const FString* ExistingPoolKey = ProjectileToPoolKey.Find(Projectile))
	{
		return *ExistingPoolKey;
	}

	const FName RuntimePoolKey = Projectile->GetRuntimePoolKey();
	if (!RuntimePoolKey.IsNone())
	{
		return RuntimePoolKey.ToString();
	}

	return FString();
}

void UEnhancedProjectilePoolSubsystem::PrunePool(FRuntimePool& Pool)
{
	auto RemoveInvalid = [](TArray<TWeakObjectPtr<AEnhancedProjectileBase>>& Projectiles)
	{
		for (int32 Index = Projectiles.Num() - 1; Index >= 0; --Index)
		{
			AEnhancedProjectileBase* Projectile = Projectiles[Index].Get();
			if (!Projectile || Projectile->IsActorBeingDestroyed())
			{
				Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			}
		}
	};

	RemoveInvalid(Pool.Active);
	RemoveInvalid(Pool.Inactive);
}

bool UEnhancedProjectilePoolSubsystem::CanAcquireOnThisWorld(const FEnhancedProjectilePoolRequest& Request) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const ENetMode NetMode = World->GetNetMode();
	if (NetMode == NM_Client && !Request.bAllowClientSideAcquire)
	{
		return false;
	}

	return true;
}
