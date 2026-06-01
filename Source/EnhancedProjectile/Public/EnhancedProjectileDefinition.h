// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EnhancedProjectileTypes.h"
#include "EnhancedProjectileDefinition.generated.h"

class UStateTree;
class AEnhancedProjectileBase;

UCLASS(BlueprintType, Const)
class ENHANCEDPROJECTILE_API UEnhancedProjectileDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Class")
	TSubclassOf<AEnhancedProjectileBase> DefaultProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "StateTree")
	TObjectPtr<UStateTree> StateTreeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FEnhancedProjectileMovementConfig Movement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision", meta = (ClampMin = "0"))
	float CollisionRadius = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lifetime", meta = (ClampMin = "0"))
	float LifeSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lifetime")
	bool bAutoArmOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	FEnhancedProjectileHealthConfig Health;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	EEnhancedProjectileImpactPolicy ImpactPolicy = EEnhancedProjectileImpactPolicy::Stop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact", meta = (ClampMin = "0", EditCondition = "ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce"))
	int32 MaxPierceCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surface Response")
	TArray<FEnhancedProjectilePhysicalSurfaceTagMapping> PhysicalSurfaceTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surface Response")
	TArray<FEnhancedProjectileResponseRule> SurfaceResponses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Target Response")
	TArray<FEnhancedProjectileResponseRule> TargetResponses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	TMap<FName, FEnhancedProjectileFXInfo> FX;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TMap<FName, FEnhancedProjectileSpawnInfo> SpawnProjectiles;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Adapters", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileDamageAdapter"))
	TSubclassOf<UObject> DamageAdapterClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Adapters", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileEffectAdapter"))
	TSubclassOf<UObject> EffectAdapterClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Adapters", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileSurfaceAdapter"))
	TSubclassOf<UObject> SurfaceAdapterClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network")
	EEnhancedProjectileNetworkPolicy NetworkPolicy = EEnhancedProjectileNetworkPolicy::ServerAuthority;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network")
	EEnhancedProjectileContextReplicationMode ContextReplicationMode = EEnhancedProjectileContextReplicationMode::Minimal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network")
	FEnhancedProjectileReplicationConfig Replication;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prediction")
	FEnhancedProjectilePredictionValidationConfig PredictionValidation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prediction")
	bool bSkipClientPredictedDamageAdapterUntilServerValidation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pooling")
	bool bEnablePoolingByDefault = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pooling")
	FName DefaultPoolName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pooling", meta = (ClampMin = "1", EditCondition = "bEnablePoolingByDefault"))
	int32 DefaultPoolSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	FGameplayTagContainer DebugTags;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
