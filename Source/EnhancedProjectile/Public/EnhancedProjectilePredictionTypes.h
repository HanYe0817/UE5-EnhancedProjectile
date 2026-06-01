// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileLibrary.h"
#include "EnhancedProjectilePredictionTypes.generated.h"

class UPrimitiveComponent;

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePredictedImpactReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prediction")
	int32 PredictionId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prediction")
	int32 ImpactSequence = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prediction")
	float ClientFireTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prediction")
	float ClientImpactTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Definition")
	TObjectPtr<const UEnhancedProjectileDefinition> Definition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Definition")
	TSubclassOf<AEnhancedProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	FEnhancedProjectileReplicatedSpawnContext Context;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	FTransform ClientSpawnTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector ClientInitialVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector ClientImpactLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector ClientImpactNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector ClientImpactVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	float ClientDistanceTraveled = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	TObjectPtr<AActor> PredictedHitActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	TObjectPtr<UPrimitiveComponent> PredictedHitComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FName HitBoneName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	int32 PierceCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	int32 BounceCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer PredictionTags;
};
