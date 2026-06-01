// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileMovementComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"

const float UEnhancedProjectileMovementComponent::MIN_TICK_TIME = 1e-6f;

UEnhancedProjectileMovementComponent::UEnhancedProjectileMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bWantsInitializeComponent = true;

	InitialSpeed = 0.0f;
	MaxSpeed = 0.0f;
	bRotationFollowsVelocity = false;
	bRotationRemainsVertical = false;
	bShouldBounce = false;
	bInitialVelocityInLocalSpace = false;
	bForceSubStepping = false;
	bSimulationEnabled = true;
	bSweepCollision = true;
	bIsHomingProjectile = false;
	bBounceAngleAffectsFriction = false;
	bIsSliding = false;
	bInterpMovement = false;
	bInterpRotation = false;
	bThrottleInterpolation = true;

	ProjectileGravityScale = 1.0f;
	Buoyancy = 0.0f;
	Bounciness = 0.6f;
	Friction = 0.2f;
	BounceVelocityStopSimulatingThreshold = 5.0f;
	MinFrictionFraction = 0.0f;
	HomingAccelerationMagnitude = 0.0f;

	MaxSimulationTimeStep = 0.05f;
	MaxSimulationIterations = 8;
	BounceAdditionalIterations = 1;

	InterpLocationTime = 0.1f;
	InterpRotationTime = 0.1f;
	InterpLocationMaxLagDistance = 512.0f;
	InterpLocationSnapToTargetDistance = 1024.0f;
	ThrottleInterpolationThresholdNotRenderedShortTime = 1.0f;
	ThrottleInterpolationThresholdNotRenderedLongTime = 10.0f;
	ThrottleInterpolationSkipFramesRecent = 1;
	ThrottleInterpolationSkipFramesNotRecent = 3;

	bInterpolationComplete = true;
	ThrottleInterpolationFramesSinceInterp = 0;
	PendingForce = FVector::ZeroVector;
	PendingForceThisUpdate = FVector::ZeroVector;
	LastImpactVelocity = FVector::ZeroVector;
}

void UEnhancedProjectileMovementComponent::InitializeComponent()
{
	Super::InitializeComponent();

	if (Velocity.SizeSquared() > 0.0f || InitialSpeed > 0.0f)
	{
		if (InitialSpeed > 0.0f)
		{
			Velocity = Velocity.GetSafeNormal() * InitialSpeed;
		}

		if (bInitialVelocityInLocalSpace)
		{
			SetVelocityInLocalSpace(Velocity);
		}

		UpdateComponentVelocity();
	}
}

void UEnhancedProjectileMovementComponent::UpdateTickRegistration()
{
	if (bAutoUpdateTickRegistration)
	{
		const bool bHasVelocity = Velocity.SizeSquared() > 0.f;
		const bool bCanMove = bHasVelocity || bIsHomingProjectile || (ProjectileGravityScale != 0.f);
		SetComponentTickEnabled(bCanMove && bSimulationEnabled);
	}
}

void UEnhancedProjectileMovementComponent::PostLoad()
{
	Super::PostLoad();
}

void UEnhancedProjectileMovementComponent::SetVelocityInLocalSpace(FVector NewVelocity)
{
	if (UpdatedComponent)
	{
		Velocity = UpdatedComponent->GetComponentQuat().RotateVector(NewVelocity);
	}
}

void UEnhancedProjectileMovementComponent::RequestVelocityOverride(FVector NewVelocity, bool bLocalSpace)
{
	if (bLocalSpace)
	{
		SetVelocityInLocalSpace(NewVelocity);
	}
	else
	{
		Velocity = NewVelocity;
	}
	UpdateTickRegistration();
}

void UEnhancedProjectileMovementComponent::RequestMaxSpeed(float NewMaxSpeed)
{
	MaxSpeed = FMath::Max(0.0f, NewMaxSpeed);
	Velocity = LimitVelocity(Velocity);
	UpdateTickRegistration();
}

void UEnhancedProjectileMovementComponent::RequestGravityScale(float NewGravityScale)
{
	ProjectileGravityScale = NewGravityScale;
	UpdateTickRegistration();
}

void UEnhancedProjectileMovementComponent::RequestHomingTarget(USceneComponent* NewTargetComponent, float NewHomingAcceleration)
{
	HomingTargetComponent = NewTargetComponent;
	HomingAccelerationMagnitude = FMath::Max(0.0f, NewHomingAcceleration);
	bIsHomingProjectile = NewTargetComponent != nullptr;
	UpdateTickRegistration();
}

void UEnhancedProjectileMovementComponent::ClearHomingTarget()
{
	HomingTargetComponent.Reset();
	bIsHomingProjectile = false;
	UpdateTickRegistration();
}

FEnhancedProjectileMovementSnapshot UEnhancedProjectileMovementComponent::GetMovementSnapshot() const
{
	FEnhancedProjectileMovementSnapshot Snapshot;
	Snapshot.Velocity = Velocity;
	Snapshot.InitialSpeed = InitialSpeed;
	Snapshot.MaxSpeed = MaxSpeed;
	Snapshot.GravityScale = ProjectileGravityScale;
	Snapshot.bSimulationEnabled = bSimulationEnabled;
	Snapshot.bSweepCollision = bSweepCollision;
	Snapshot.bShouldBounce = bShouldBounce;
	Snapshot.bIsHomingProjectile = bIsHomingProjectile;
	Snapshot.HomingAcceleration = HomingAccelerationMagnitude;
	return Snapshot;
}

void UEnhancedProjectileMovementComponent::SetSimulationEnabled(bool bNewSimulationEnabled)
{
	bSimulationEnabled = bNewSimulationEnabled;
	UpdateTickRegistration();
}

void UEnhancedProjectileMovementComponent::RequestSweepCollision(bool bNewSweepCollision)
{
	bSweepCollision = bNewSweepCollision;
}

void UEnhancedProjectileMovementComponent::RequestBouncePolicy(bool bNewShouldBounce, float NewBounciness, float NewFriction)
{
	bShouldBounce = bNewShouldBounce;
	Bounciness = FMath::Max(0.0f, NewBounciness);
	Friction = FMath::Max(0.0f, NewFriction);
}

void UEnhancedProjectileMovementComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction)
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_EnhancedProjectileMovementComponent_TickComponent);

	if (ShouldSkipUpdate(DeltaTime))
	{
		return;
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!UpdatedComponent || !bSimulationEnabled)
	{
		return;
	}

	AActor* ActorOwner = UpdatedComponent->GetOwner();
	if (!ActorOwner || !CheckStillInWorld())
	{
		return;
	}

	if (UpdatedComponent->IsSimulatingPhysics())
	{
		return;
	}

	float RemainingTime = DeltaTime;
	int32 Iterations = 0;
	PendingForceThisUpdate = PendingForce;
	PendingForce = FVector::ZeroVector;

	while (RemainingTime > MIN_TICK_TIME && Iterations < MaxSimulationIterations && bSimulationEnabled)
	{
		Iterations++;
		const float TimeTick = GetSimulationTimeStep(RemainingTime, Iterations);
		RemainingTime -= TimeTick;

		// Update Velocity
		Velocity = ComputeVelocity(Velocity, TimeTick);

		// Compute Move Delta
		const FVector MoveDelta = ComputeMoveDelta(Velocity, TimeTick);
		FRotator NewRotation = UpdatedComponent->GetComponentRotation();
		if (bRotationFollowsVelocity && !Velocity.IsNearlyZero())
		{
			NewRotation = Velocity.Rotation();
			if (bRotationRemainsVertical)
			{
				NewRotation.Pitch = 0.0f;
				NewRotation.Roll = 0.0f;
			}
		}

		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(MoveDelta, NewRotation, bSweepCollision, Hit);

		if (Hit.IsValidBlockingHit())
		{
			HandleImpact(Hit, TimeTick, MoveDelta);

			if (!bSimulationEnabled || HasStoppedSimulation())
			{
				break;
			}

			// Reflection/Bounce/Slide logic would go here in a more complete implementation
			// For now, let's just assume we stop or deflect simply.
		}
	}

	PendingForceThisUpdate = FVector::ZeroVector;
	UpdateComponentVelocity();
}

FVector UEnhancedProjectileMovementComponent::ComputeVelocity(FVector InitialVelocity, float DeltaTime) const
{
	FVector NewVelocity = InitialVelocity;

	// Apply Acceleration
	NewVelocity += ComputeAcceleration(InitialVelocity, DeltaTime) * DeltaTime;

	// Limit Speed
	return LimitVelocity(NewVelocity);
}

FVector UEnhancedProjectileMovementComponent::ComputeAcceleration(const FVector& InVelocity, float DeltaTime) const
{
	FVector Acceleration(0.f);

	// Gravity
	if (ShouldApplyGravity())
	{
		Acceleration.Z += GetGravityZ();
	}

	// Homing
	if (bIsHomingProjectile && HomingTargetComponent.IsValid())
	{
		Acceleration += ComputeHomingAcceleration(InVelocity, DeltaTime);
	}

	// Pending Forces
	Acceleration += PendingForceThisUpdate;

	return Acceleration;
}

FVector UEnhancedProjectileMovementComponent::ComputeHomingAcceleration(const FVector& InVelocity, float DeltaTime) const
{
	FVector HomingAcceleration(0.f);
	if (HomingTargetComponent.IsValid())
	{
		const FVector TargetLocation = HomingTargetComponent->GetComponentLocation();
		const FVector ToTarget = (TargetLocation - UpdatedComponent->GetComponentLocation()).GetSafeNormal();
		HomingAcceleration = ToTarget * HomingAccelerationMagnitude;
	}
	return HomingAcceleration;
}

FVector UEnhancedProjectileMovementComponent::LimitVelocity(FVector NewVelocity) const
{
	const float CurrentMaxSpeed = GetMaxSpeed();
	if (CurrentMaxSpeed > 0.f)
	{
		return NewVelocity.GetClampedToMaxSize(CurrentMaxSpeed);
	}
	return NewVelocity;
}

FVector UEnhancedProjectileMovementComponent::ComputeMoveDelta(const FVector& InVelocity, float DeltaTime) const
{
	return InVelocity * DeltaTime;
}

float UEnhancedProjectileMovementComponent::GetSimulationTimeStep(float RemainingTime, int32 Iterations) const
{
	if (RemainingTime > MaxSimulationTimeStep && ShouldUseSubStepping())
	{
		return MaxSimulationTimeStep;
	}
	return RemainingTime;
}

bool UEnhancedProjectileMovementComponent::ShouldUseSubStepping() const
{
	return bForceSubStepping || bIsHomingProjectile || ShouldApplyGravity();
}

void UEnhancedProjectileMovementComponent::HandleImpact(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{
	LastImpactVelocity = Velocity;

	if (bShouldBounce)
	{
		Velocity = ComputeBounceResult(Hit, TimeSlice, MoveDelta);
		OnProjectileBounce.Broadcast(Hit, Velocity);
		if (IsVelocityUnderSimulationThreshold())
		{
			StopSimulating(Hit);
		}
	}
	else
	{
		StopSimulating(Hit);
	}
}

FVector UEnhancedProjectileMovementComponent::ComputeBounceResult(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{
	const FVector Normal = Hit.Normal.GetSafeNormal();
	if (Normal.IsNearlyZero())
	{
		return Velocity;
	}

	const FVector NormalVelocity = FVector::DotProduct(Velocity, Normal) * Normal;
	const FVector TangentialVelocity = Velocity - NormalVelocity;

	float EffectiveFriction = FMath::Max(0.0f, Friction);
	if (bBounceAngleAffectsFriction && !Velocity.IsNearlyZero())
	{
		const float NormalImpactAmount = FMath::Abs(FVector::DotProduct(Velocity.GetSafeNormal(), Normal));
		EffectiveFriction *= FMath::Lerp(MinFrictionFraction, 1.0f, NormalImpactAmount);
	}

	const float TangentialRetain = FMath::Clamp(1.0f - EffectiveFriction, MinFrictionFraction, 1.0f);
	return LimitVelocity((-NormalVelocity * Bounciness) + (TangentialVelocity * TangentialRetain));
}

void UEnhancedProjectileMovementComponent::StopSimulating(const FHitResult& HitResult)
{
	LastImpactVelocity = Velocity;
	bSimulationEnabled = false;
	OnProjectileStop.Broadcast(HitResult);
	if (!bSimulationEnabled)
	{
		Velocity = FVector::ZeroVector;
	}
	UpdateTickRegistration();
}

bool UEnhancedProjectileMovementComponent::CheckStillInWorld()
{
	if (!UpdatedComponent)
	{
		return false;
	}

	const AActor* ActorOwner = UpdatedComponent->GetOwner();
	if (!ActorOwner)
	{
		return false;
	}

	// Basic KillZ check
	if (const UWorld* World = GetWorld())
	{
		if (const AWorldSettings* WorldSettings = World->GetWorldSettings(false, false))
		{
			if (ActorOwner->GetActorLocation().Z < WorldSettings->KillZ)
			{
				ActorOwner->GetWorld()->DestroyActor(const_cast<AActor*>(ActorOwner));
				return false;
			}
		}
	}

	return true;
}

float UEnhancedProjectileMovementComponent::GetGravityZ() const
{
	return GetWorld()->GetGravityZ() * ProjectileGravityScale;
}

// Implementation stubs for missing functions to ensure compilation
void UEnhancedProjectileMovementComponent::SetInterpolatedComponent(USceneComponent* Component) { InterpolatedComponentPtr = Component; }
USceneComponent* UEnhancedProjectileMovementComponent::GetInterpolatedComponent() const { return InterpolatedComponentPtr.Get(); }
void UEnhancedProjectileMovementComponent::MoveInterpolationTarget(const FVector& NewLocation, const FRotator& NewRotation) {}
void UEnhancedProjectileMovementComponent::ResetInterpolation() {}
void UEnhancedProjectileMovementComponent::TickInterpolation(float DeltaTime) {}
bool UEnhancedProjectileMovementComponent::UpdateThrottleInterpolation(float DeltaTime, USceneComponent* InterpComponent) { return false; }
int32 UEnhancedProjectileMovementComponent::ComputeThrottleInterpolationMaxFrames(float DeltaTime, USceneComponent* InterpComponent) { return 0; }
void UEnhancedProjectileMovementComponent::ResetThrottleInterpolation(float DeltaTime) {}
UEnhancedProjectileMovementComponent::EHandleBlockingHitResult UEnhancedProjectileMovementComponent::HandleBlockingHit(const FHitResult& Hit, float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining) { return EHandleBlockingHitResult::Deflect; }
bool UEnhancedProjectileMovementComponent::HandleDeflection(FHitResult& Hit, const FVector& OldVelocity, const uint32 NumBounces, float& SubTickTimeRemaining) { return true; }
bool UEnhancedProjectileMovementComponent::HandleSliding(FHitResult& Hit, float& SubTickTimeRemaining) { return false; }
void UEnhancedProjectileMovementComponent::AddForce(FVector Force) { PendingForce += Force; }
void UEnhancedProjectileMovementComponent::ClearPendingForce(bool bClearImmediateForce) { PendingForce = FVector::ZeroVector; if(bClearImmediateForce) PendingForceThisUpdate = FVector::ZeroVector; }
