// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "GameFramework/MovementComponent.h"
#include "EnhancedProjectileDebugTypes.h"
#include "EnhancedProjectileMovementComponent.generated.h"

struct FHitResult;
class USceneComponent;

/**
 * EnhancedProjectileMovementComponent updates the position of another component during its tick.
 * Custom implementation fully copied and extended from UProjectileMovementComponent.
 */
UCLASS(ClassGroup=Movement, meta=(BlueprintSpawnableComponent), ShowCategories=(Velocity))
class ENHANCEDPROJECTILE_API UEnhancedProjectileMovementComponent : public UMovementComponent
{
	GENERATED_BODY()

public:
	UEnhancedProjectileMovementComponent();

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams( FOnProjectileBounceDelegate, const FHitResult&, ImpactResult, const FVector&, ImpactVelocity );
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam( FOnProjectileStopDelegate, const FHitResult&, ImpactResult );

	/** Initial speed of projectile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile)
	float InitialSpeed;

	/** Limit on speed of projectile (0 means no limit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile)
	float MaxSpeed;

	/** If true, this projectile will have its rotation updated each frame to match the direction of its velocity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile)
	uint8 bRotationFollowsVelocity:1;

	/** If true, this projectile will have its rotation updated each frame to maintain the rotations Yaw only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile, meta = (EditCondition = "bRotationFollowsVelocity"))
	uint8 bRotationRemainsVertical:1;

	/** If true, simple bounces will be simulated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces)
	uint8 bShouldBounce:1;

	/** If true, the initial Velocity is interpreted as being in local space upon startup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile)
	uint8 bInitialVelocityInLocalSpace:1;

	/** If true, forces sub-stepping to break up movement into discrete smaller steps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileSimulation)
	uint8 bForceSubStepping:1;

	/** If true, does normal simulation ticking and update. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileSimulation)
	uint8 bSimulationEnabled:1;

	/** If true, movement uses swept collision checks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileSimulation)
	uint8 bSweepCollision:1;

	/** If true, we will accelerate toward our homing target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Homing)
	uint8 bIsHomingProjectile:1;

	/** Controls the effects of friction on velocity parallel to the impact surface when bouncing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces)
	uint8 bBounceAngleAffectsFriction:1;

	/** If true, projectile is sliding / rolling along a surface. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category=ProjectileBounces)
	uint8 bIsSliding:1;

	/** If true and there is an interpolated component set, location interpolation is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation)
	uint8 bInterpMovement:1;

	/** If true and there is an interpolated component set, rotation interpolation is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation)
	uint8 bInterpRotation:1;

	/** If true, throttle interpolation when not relevant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation)
	uint8 bThrottleInterpolation:1;

protected:
	uint8 bInterpolationComplete:1;
	int32 ThrottleInterpolationFramesSinceInterp;

public:
	/** If true, uses FScopedMovementUpdate to avoid moving the UpdatedComponent more than once during a tick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category=ProjectileInterpolation)
	uint8 bSimulationUseScopedMovement:1;

	/** If true, uses FScopedMovementUpdate to avoid moving attached interpolated object's children more than once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category=ProjectileInterpolation)
	uint8 bInterpolationUseScopedMovement:1;

	/** Saved HitResult Time from previous simulation step. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category=ProjectileBounces)
	float PreviousHitTime;

	/** Saved HitResult Normal from previous simulation step. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category=ProjectileBounces)
	FVector PreviousHitNormal;

	/** Custom gravity scale for this projectile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Projectile)
	float ProjectileGravityScale;

	/** Buoyancy of UpdatedComponent in fluid. */
	UPROPERTY()
	float Buoyancy;

	/** Percentage of velocity maintained after the bounce (coefficient of restitution). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces, meta=(ClampMin="0", UIMin="0"))
	float Bounciness;

	/** Coefficient of friction, affecting the resistance to sliding along a surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces, meta=(ClampMin="0", UIMin="0"))
	float Friction;

	/** Threshold for stopping simulation after a bounce. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces)
	float BounceVelocityStopSimulatingThreshold;

	/** Minimum fraction of normal friction to apply. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileBounces, AdvancedDisplay, meta=(ClampMin="0", UIMin="0", ClampMax="1", UIMax="1"))
	float MinFrictionFraction;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	bool IsVelocityUnderSimulationThreshold() const { return Velocity.SizeSquared() < FMath::Square(BounceVelocityStopSimulatingThreshold); }

	UPROPERTY(BlueprintAssignable)
	FOnProjectileBounceDelegate OnProjectileBounce;

	UPROPERTY(BlueprintAssignable)
	FOnProjectileStopDelegate OnProjectileStop;

	/** The magnitude of our acceleration towards the homing target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Homing)
	float HomingAccelerationMagnitude;

	/** The current target we are homing towards. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category=Homing)
	TWeakObjectPtr<USceneComponent> HomingTargetComponent;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	virtual void SetVelocityInLocalSpace(FVector NewVelocity);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestVelocityOverride(FVector NewVelocity, bool bLocalSpace = false);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestMaxSpeed(float NewMaxSpeed);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestGravityScale(float NewGravityScale);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestHomingTarget(USceneComponent* NewTargetComponent, float NewHomingAcceleration);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void ClearHomingTarget();

	UFUNCTION(BlueprintPure, Category="Game|Components|ProjectileMovement")
	FEnhancedProjectileMovementSnapshot GetMovementSnapshot() const;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void SetSimulationEnabled(bool bNewSimulationEnabled);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestSweepCollision(bool bNewSweepCollision);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	void RequestBouncePolicy(bool bNewShouldBounce, float NewBounciness, float NewFriction);

	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;
	virtual void PostLoad() override;

	virtual float GetMaxSpeed() const override { return MaxSpeed; }
	virtual void InitializeComponent() override;
	virtual void UpdateTickRegistration() override;

	virtual bool CheckStillInWorld();

	float GetBuoyancy() const { return Buoyancy; };
	bool ShouldApplyGravity() const { return ProjectileGravityScale != 0.f; }

	virtual FVector ComputeVelocity(FVector InitialVelocity, float DeltaTime) const;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	virtual void StopSimulating(const FHitResult& HitResult);

	bool HasStoppedSimulation() { return (UpdatedComponent == nullptr) || (IsActive() == false); }

	UFUNCTION(BlueprintPure, Category="Game|Components|ProjectileMovement")
	FVector GetLastImpactVelocity() const { return LastImpactVelocity; }

	float GetSimulationTimeStep(float RemainingTime, int32 Iterations) const;

	virtual bool ShouldUseSubStepping() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0166", ClampMax="0.50", UIMin="0.0166", UIMax="0.50"), Category=ProjectileSimulation)
	float MaxSimulationTimeStep;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1", ClampMax="25", UIMin="1", UIMax="25"), Category=ProjectileSimulation)
	int32 MaxSimulationIterations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="4", UIMin="0", UIMax="4"), Category=ProjectileSimulation)
	int32 BounceAdditionalIterations;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement|Interpolation")
	virtual void SetInterpolatedComponent(USceneComponent* Component);

	USceneComponent* GetInterpolatedComponent() const;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement|Interpolation")
	virtual void MoveInterpolationTarget(const FVector& NewLocation, const FRotator& NewRotation);

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement|Interpolation")
	virtual void ResetInterpolation();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, meta=(ClampMin="0"))
	float InterpLocationTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, meta=(ClampMin="0"))
	float InterpRotationTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, meta=(ClampMin="0"))
	float InterpLocationMaxLagDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, meta=(ClampMin="0"))
	float InterpLocationSnapToTargetDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, AdvancedDisplay)
	float ThrottleInterpolationThresholdNotRenderedShortTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, AdvancedDisplay)
	float ThrottleInterpolationThresholdNotRenderedLongTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, AdvancedDisplay, meta=(ClampMin="0", UIMin="0"))
	int32 ThrottleInterpolationSkipFramesRecent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=ProjectileInterpolation, AdvancedDisplay, meta=(ClampMin="0", UIMin="0"))
	int32 ThrottleInterpolationSkipFramesNotRecent;

	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement|Interpolation")
	bool IsInterpolationComplete() const { return bInterpolationComplete || !bInterpMovement; }

protected:
	bool UpdateThrottleInterpolation(float DeltaTime, USceneComponent* InterpComponent);
	virtual int32 ComputeThrottleInterpolationMaxFrames(float DeltaTime, USceneComponent* InterpComponent);
	virtual void ResetThrottleInterpolation(float DeltaTime);

	enum class EHandleBlockingHitResult
	{
		Deflect,
		AdvanceNextSubstep,
		Abort,
	};

	virtual EHandleBlockingHitResult HandleBlockingHit(const FHitResult& Hit, float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining);
	virtual void HandleImpact(const FHitResult& Hit, float TimeSlice=0.f, const FVector& MoveDelta = FVector::ZeroVector) override;
	virtual bool HandleDeflection(FHitResult& Hit, const FVector& OldVelocity, const uint32 NumBounces, float& SubTickTimeRemaining);
	virtual bool HandleSliding(FHitResult& Hit, float& SubTickTimeRemaining);
	virtual FVector ComputeBounceResult(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta);

public:
	UFUNCTION(BlueprintCallable, Category="Game|Components|ProjectileMovement")
	FVector LimitVelocity(FVector NewVelocity) const;

	virtual FVector ComputeMoveDelta(const FVector& InVelocity, float DeltaTime) const;
	virtual FVector ComputeAcceleration(const FVector& InVelocity, float DeltaTime) const;
	virtual FVector ComputeHomingAcceleration(const FVector& InVelocity, float DeltaTime) const;

	void AddForce(FVector Force);
	FVector GetPendingForce() const { return PendingForce; }
	void ClearPendingForce(bool bClearImmediateForce = false);

protected:
	FVector PendingForceThisUpdate;
	FVector LastImpactVelocity;

	virtual void TickInterpolation(float DeltaTime);

	FVector InterpLocationOffset;
	FVector InterpInitialLocationOffset;
	TWeakObjectPtr<USceneComponent> InterpolatedComponentPtr;
	FQuat InterpRotationOffset;
	FQuat InterpInitialRotationOffset;

private:
	FVector PendingForce;

public:
	virtual float GetGravityZ() const override;

protected:
	static const float MIN_TICK_TIME;
};
