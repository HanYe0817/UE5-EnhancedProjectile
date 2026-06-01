// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "EnhancedProjectileTask_MoveForward.generated.h"

class AEnhancedProjectileBase;
class UEnhancedProjectileMovementComponent;

/**
 * Instance data for FEnhancedProjectileTask_MoveForward.
 */
USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_MoveForwardInstanceData
{
	GENERATED_BODY()

	/** Speed of the projectile in cm/s */
	UPROPERTY(EditAnywhere, Category = "Movement")
	float Speed = 1000.0f;
};

/**
 * Task to move the projectile forward at a constant speed.
 */
USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_MoveForward : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_MoveForwardInstanceData;

	FEnhancedProjectileTask_MoveForward();

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};
