// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "EnhancedProjectilePoolSubsystem.generated.h"

class AEnhancedProjectileBase;
class UEnhancedProjectileDefinition;

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePoolRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TSubclassOf<AEnhancedProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TObjectPtr<const UEnhancedProjectileDefinition> Definition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	FName PoolName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool", meta = (ClampMin = "1"))
	int32 MaxPoolSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	ESpawnActorCollisionHandlingMethod CollisionHandling = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	bool bAllowClientSideAcquire = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePoolStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	int32 ActiveCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	int32 InactiveCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	int32 TotalCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pool")
	int32 MaxPoolSize = 0;
};

UCLASS()
class ENHANCEDPROJECTILE_API UEnhancedProjectilePoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

	AEnhancedProjectileBase* AcquireProjectileDeferred(
		const FEnhancedProjectilePoolRequest& Request,
		const FTransform& SpawnTransform,
		AActor* OwnerActor,
		APawn* InstigatorPawn,
		bool& bOutFromPool);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Pooling")
	bool ReleaseProjectile(AEnhancedProjectileBase* Projectile);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Pooling")
	void RegisterProjectile(AEnhancedProjectileBase* Projectile);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Pooling")
	void UnregisterProjectile(AEnhancedProjectileBase* Projectile);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Pooling")
	FEnhancedProjectilePoolStats GetPoolStats(TSubclassOf<AEnhancedProjectileBase> ProjectileClass, const UEnhancedProjectileDefinition* Definition, FName PoolName) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Pooling")
	bool IsProjectileTracked(const AEnhancedProjectileBase* Projectile) const;

	bool HandleProjectileDestroyRequest(AEnhancedProjectileBase& Projectile);
	void NotifyProjectilePooledStateChanged(AEnhancedProjectileBase& Projectile, bool bPooledInactive);

private:
	struct FRuntimePool
	{
		TArray<TWeakObjectPtr<AEnhancedProjectileBase>> Active;
		TArray<TWeakObjectPtr<AEnhancedProjectileBase>> Inactive;
		int32 MaxPoolSize = 30;
	};

	FString BuildPoolKey(TSubclassOf<AEnhancedProjectileBase> ProjectileClass, const UEnhancedProjectileDefinition* Definition, FName PoolName) const;
	FString BuildPoolKeyForProjectile(const AEnhancedProjectileBase* Projectile) const;
	void PrunePool(FRuntimePool& Pool);
	bool CanAcquireOnThisWorld(const FEnhancedProjectilePoolRequest& Request) const;

	TMap<FString, FRuntimePool> Pools;
	TMap<TObjectKey<const AEnhancedProjectileBase>, FString> ProjectileToPoolKey;
};
