// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "EnhancedProjectileDebugTypes.generated.h"

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileMovementSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float InitialSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float MaxSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float GravityScale = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bSimulationEnabled = false;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bSweepCollision = false;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bShouldBounce = false;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsHomingProjectile = false;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float HomingAcceleration = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileDebugSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	FTransform Transform = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	float DistanceTraveled = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	bool bIsArmed = false;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	bool bHasImpacted = false;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	bool bHasSourceTransform = false;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	bool bHealthEnabled = false;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	float MaxHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	int32 ExternalHitCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Health")
	bool bHealthDepleted = false;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	int32 BounceCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FGameplayTagContainer SurfaceTags;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FGameplayTagContainer TargetTags;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FGameplayTagContainer ResponseTags;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	FTransform SourceTransform = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	FEnhancedProjectileMovementSnapshot Movement;
};
