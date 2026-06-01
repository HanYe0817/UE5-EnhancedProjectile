// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileTypes.h"
#include "Engine/CollisionProfile.h"
#include "StateTreeTaskBase.h"
#include "EnhancedProjectileTasks.generated.h"

class AEnhancedProjectileBase;
class UEnhancedProjectileMovementComponent;
class UEnhancedProjectileSpawnContextComponent;
class USceneComponent;

UENUM(BlueprintType)
enum class EEnhancedProjectileSourceCaptureMode : uint8
{
	CurrentProjectileTransform UMETA(DisplayName = "Current Projectile Transform"),
	OwnerRoot UMETA(DisplayName = "Owner Root"),
	InstigatorRoot UMETA(DisplayName = "Instigator Root")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileSpawnOriginSource : uint8
{
	Projectile UMETA(DisplayName = "Projectile"),
	SourceTransform UMETA(DisplayName = "Source Transform"),
	SourceOwner UMETA(DisplayName = "Source Owner"),
	Owner UMETA(DisplayName = "Owner"),
	Instigator UMETA(DisplayName = "Instigator")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileSpawnDirectionSource : uint8
{
	ProjectileForward UMETA(DisplayName = "Projectile Forward"),
	SourceForward UMETA(DisplayName = "Source Forward"),
	SourceOwnerForward UMETA(DisplayName = "Source Owner Forward"),
	SourceOwnerViewDirection UMETA(DisplayName = "Source Owner View Direction"),
	OwnerForward UMETA(DisplayName = "Owner Forward"),
	OwnerViewDirection UMETA(DisplayName = "Owner View Direction"),
	InstigatorForward UMETA(DisplayName = "Instigator Forward"),
	InstigatorViewDirection UMETA(DisplayName = "Instigator View Direction"),
	WorldDirection UMETA(DisplayName = "World Direction")
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetVelocityInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Velocity")
	EEnhancedProjectileVelocitySpace Space = EEnhancedProjectileVelocitySpace::ActorForward;

	UPROPERTY(EditAnywhere, Category = "Velocity")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, Category = "Velocity", meta = (ClampMin = "0"))
	float Speed = 3000.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetVelocity : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetVelocityInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_CaptureSourceInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Source")
	EEnhancedProjectileSourceCaptureMode CaptureMode = EEnhancedProjectileSourceCaptureMode::CurrentProjectileTransform;

	UPROPERTY(EditAnywhere, Category = "Source")
	FName SocketName = NAME_None;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_CaptureSource : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_CaptureSourceInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyGravityScaleInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Gravity")
	float GravityScale = 1.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyGravityScale : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ApplyGravityScaleInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetMaxSpeedInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Speed", meta = (ClampMin = "0"))
	float MaxSpeed = 3000.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetMaxSpeed : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetMaxSpeedInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_AcquireTargetInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "0"))
	float Radius = 2000.0f;

	UPROPERTY(EditAnywhere, Category = "Targeting")
	TSubclassOf<AActor> TargetClass;

	UPROPERTY(EditAnywhere, Category = "Targeting")
	TEnumAsByte<ECollisionChannel> ObjectChannel = ECC_Pawn;

	UPROPERTY(EditAnywhere, Category = "Targeting", meta = (ClampMin = "-1", ClampMax = "1"))
	float MinimumForwardDot = -1.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_AcquireTarget : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_AcquireTargetInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_HomingToTargetInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Homing", meta = (ClampMin = "0"))
	float Acceleration = 8000.0f;

	UPROPERTY(EditAnywhere, Category = "Homing")
	bool bFailIfNoTarget = true;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_HomingToTarget : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_HomingToTargetInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ClearHomingTargetInstanceData
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ClearHomingTarget : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ClearHomingTargetInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetBouncePolicyInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bounce")
	bool bShouldBounce = true;

	UPROPERTY(EditAnywhere, Category = "Bounce", meta = (ClampMin = "0"))
	float Bounciness = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Bounce", meta = (ClampMin = "0"))
	float Friction = 0.2f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetBouncePolicy : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetBouncePolicyInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetCollisionProfileInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Collision")
	FCollisionProfileName CollisionProfile = FCollisionProfileName(TEXT("NoCollision"));

	UPROPERTY(EditAnywhere, Category = "Collision")
	bool bUpdateOverlaps = true;

	UPROPERTY(EditAnywhere, Category = "Collision")
	bool bRestoreOnExit = true;

	UPROPERTY(VisibleAnywhere, Category = "Runtime")
	FName PreviousCollisionProfileName = NAME_None;

	UPROPERTY(VisibleAnywhere, Category = "Runtime")
	bool bHasPreviousCollisionProfile = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetCollisionProfile : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetCollisionProfileInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitTimeInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Wait", meta = (ClampMin = "0"))
	float Duration = 1.0f;

	UPROPERTY(VisibleAnywhere, Category = "Wait")
	float Elapsed = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitTime : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitTimeInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitDistanceInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Wait", meta = (ClampMin = "0"))
	float Distance = 1000.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitDistance : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitDistanceInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitImpactOrDistanceInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Wait")
	bool bCompleteOnImpact = true;

	UPROPERTY(EditAnywhere, Category = "Wait")
	bool bCompleteOnDistance = true;

	UPROPERTY(EditAnywhere, Category = "Wait", meta = (ClampMin = "0", EditCondition = "bCompleteOnDistance"))
	float Distance = 3000.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitImpactOrDistance : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitImpactOrDistanceInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitImpactInstanceData
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitImpact : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitImpactInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ReturnToSourceInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Return", meta = (ClampMin = "0"))
	float ReturnSpeed = 3500.0f;

	UPROPERTY(EditAnywhere, Category = "Return", meta = (ClampMin = "0"))
	float AcceptanceRadius = 30.0f;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bTrackLiveSource = true;

	UPROPERTY(EditAnywhere, Category = "Return", meta = (EditCondition = "bTrackLiveSource"))
	bool bUseOwnerAsLiveSourceFallback = true;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bStopOnArrival = true;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bDestroyOnArrival = false;

	UPROPERTY(EditAnywhere, Category = "Return", meta = (ClampMin = "0", EditCondition = "bDestroyOnArrival"))
	float LifeSpanBeforeDestroy = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bDisableGravityDuringReturn = true;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bDisableBounceDuringReturn = true;

	UPROPERTY(EditAnywhere, Category = "Return")
	bool bSweepCollisionDuringReturn = true;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ReturnToSource : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ReturnToSourceInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SpawnProjectilePeriodicallyInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FName SpawnKey = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	float SpawnInterval = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bSpawnOnEnter = true;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxSpawnCount = 0;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	float Duration = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bSpawnOnlyOnAuthority = true;

	UPROPERTY(EditAnywhere, Category = "Transform")
	EEnhancedProjectileSpawnOriginSource OriginSource = EEnhancedProjectileSpawnOriginSource::Projectile;

	UPROPERTY(EditAnywhere, Category = "Transform")
	EEnhancedProjectileSpawnDirectionSource DirectionSource = EEnhancedProjectileSpawnDirectionSource::ProjectileForward;

	UPROPERTY(EditAnywhere, Category = "Transform", meta = (EditCondition = "DirectionSource == EEnhancedProjectileSpawnDirectionSource::WorldDirection"))
	FVector WorldDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, Category = "Transform")
	FVector SpawnLocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Transform")
	FRotator DirectionRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bFailIfSpawnKeyMissing = true;

	UPROPERTY(VisibleAnywhere, Category = "Runtime")
	float Elapsed = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Runtime")
	float TimeUntilNextSpawn = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Runtime")
	int32 SpawnedCount = 0;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SpawnProjectilePeriodically : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SpawnProjectilePeriodicallyInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ResetImpactStateInstanceData
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ResetImpactState : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ResetImpactStateInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ArmAfterDelayInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Arm", meta = (ClampMin = "0"))
	float Delay = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Arm")
	float Elapsed = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ArmAfterDelay : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ArmAfterDelayInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_DetonateInstanceData
{
	GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_Detonate : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_DetonateInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_PlayFXInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bShouldPlay = true;

	UPROPERTY(EditAnywhere, Category = "FX")
	EEnhancedProjectileFXSelectionMode SelectionMode = EEnhancedProjectileFXSelectionMode::ExplicitFXName;

	UPROPERTY(EditAnywhere, Category = "FX", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::ExplicitFXName"))
	FName FXName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName DefaultFXName = TEXT("Destroy");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName ImpactFXName = TEXT("Impact");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName DistanceLimitFXName = TEXT("DistanceLimit");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName TimeLimitFXName = TEXT("TimeLimit");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName ReturnCompletedFXName = TEXT("ReturnCompleted");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName DetonateFXName = TEXT("Detonate");

	UPROPERTY(EditAnywhere, Category = "Destroy Reason", meta = (EditCondition = "SelectionMode == EEnhancedProjectileFXSelectionMode::DestroyReason"))
	FName ManualFXName = TEXT("Destroy");

	UPROPERTY(EditAnywhere, Category = "FX")
	bool bFailIfFXMissing = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_PlayFX : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_PlayFXInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyProjectileDamageInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float DamageAmount = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Damage", meta = (ClampMin = "0"))
	float ArmorPierce = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Damage")
	bool bUseProjectileForwardAsDirection = true;

	UPROPERTY(EditAnywhere, Category = "Damage", meta = (EditCondition = "!bUseProjectileForwardAsDirection"))
	FVector DamageDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, Category = "Damage")
	FGameplayTagContainer DamageTags;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyProjectileDamage : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ApplyProjectileDamageInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetProjectileHealthInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0"))
	float Health = 1.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetProjectileHealth : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetProjectileHealthInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitProjectileHealthBelowInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0"))
	float Threshold = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Health")
	bool bSucceedIfHealthDisabled = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitProjectileHealthBelow : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitProjectileHealthBelowInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitProjectileHealthDepletedInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Health")
	bool bSucceedIfHealthDisabled = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitProjectileHealthDepleted : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitProjectileHealthDepletedInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_AttachToImpactSurfaceInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Attach")
	bool bStopMovement = true;

	UPROPERTY(EditAnywhere, Category = "Attach")
	bool bDisableCollision = true;

	UPROPERTY(EditAnywhere, Category = "Attach")
	bool bFailIfNoImpact = true;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_AttachToImpactSurface : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_AttachToImpactSurfaceInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SpawnProjectileBurstInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FName SpawnKey = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "1", ClampMax = "128"))
	int32 Count = 3;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "180"))
	float SpreadAngleDegrees = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bUseProjectileForward = true;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bFailIfSpawnKeyMissing = true;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SpawnProjectileBurst : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SpawnProjectileBurstInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitBounceCountInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bounce", meta = (ClampMin = "0"))
	int32 RequiredBounceCount = 1;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitBounceCount : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitBounceCountInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyContextFloatToVelocityInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter")
	FName FloatParameterName = TEXT("Speed");

	UPROPERTY(EditAnywhere, Category = "Velocity")
	bool bUseProjectileForward = true;

	UPROPERTY(EditAnywhere, Category = "Velocity", meta = (EditCondition = "!bUseProjectileForward"))
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, Category = "Velocity")
	bool bAlsoSetMaxSpeed = true;

	UPROPERTY(EditAnywhere, Category = "Velocity", meta = (ClampMin = "0"))
	float FallbackSpeed = 3000.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_ApplyContextFloatToVelocity : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_ApplyContextFloatToVelocityInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileMovementComponent> MovementHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileSpawnContextComponent> SpawnContextHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetTargetFromContextInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Target")
	bool bFailIfNoTarget = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_SetTargetFromContext : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_SetTargetFromContextInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
	TStateTreeExternalDataHandle<UEnhancedProjectileSpawnContextComponent> SpawnContextHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitContextPayloadTagInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Tag")
	FGameplayTag RequiredTag;

	UPROPERTY(EditAnywhere, Category = "Tag")
	bool bExactMatch = true;

	UPROPERTY(EditAnywhere, Category = "Tag")
	bool bInvert = false;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_WaitContextPayloadTag : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_WaitContextPayloadTagInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

protected:
	TStateTreeExternalDataHandle<UEnhancedProjectileSpawnContextComponent> SpawnContextHandle;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_DestroyProjectileInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Destroy")
	float LifeSpanBeforeDestroy = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileTask_DestroyProjectile : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnhancedProjectileTask_DestroyProjectileInstanceData;

	virtual const UScriptStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	TStateTreeExternalDataHandle<AEnhancedProjectileBase> ProjectileHandle;
};
