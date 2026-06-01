// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileTypes.h"
#include "UObject/Interface.h"
#include "EnhancedProjectileAdapters.generated.h"

class AEnhancedProjectileBase;

UINTERFACE(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileDamageAdapter : public UInterface
{
	GENERATED_BODY()
};

class ENHANCEDPROJECTILE_API IEnhancedProjectileDamageAdapter
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Damage")
	void ApplyImpactDamage(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileImpactResult& Impact, float DamageMultiplier, const FGameplayTagContainer& ResponseTags);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Damage")
	void ApplyAreaDamage(AEnhancedProjectileBase* Projectile, FVector Origin, float Radius, float DamageMultiplier, const FGameplayTagContainer& ResponseTags);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Damage")
	void ApplyProjectileSelfDamage(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileDamageEvent& DamageEvent);
};

UINTERFACE(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileEffectAdapter : public UInterface
{
	GENERATED_BODY()
};

class ENHANCEDPROJECTILE_API IEnhancedProjectileEffectAdapter
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Effects")
	void ApplyImpactEffects(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileImpactResult& Impact, const FEnhancedProjectilePostHitDecision& Decision);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Effects")
	void ApplyForce(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileImpactResult& Impact, float ForceScale, const FGameplayTagContainer& ResponseTags);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Effects")
	void ApplyHitReaction(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileImpactResult& Impact, const FGameplayTagContainer& ResponseTags);
};

UINTERFACE(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileSurfaceAdapter : public UInterface
{
	GENERATED_BODY()
};

class ENHANCEDPROJECTILE_API IEnhancedProjectileSurfaceAdapter
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Surface")
	FGameplayTagContainer ResolveSurfaceTags(AEnhancedProjectileBase* Projectile, const FHitResult& Hit);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Surface")
	FGameplayTagContainer ResolveTargetTags(AEnhancedProjectileBase* Projectile, const FHitResult& Hit);
};
