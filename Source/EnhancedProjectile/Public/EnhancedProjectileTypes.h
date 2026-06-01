// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "Chaos/ChaosEngineInterface.h"
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "GameplayTagContainer.h"
#include "EnhancedProjectileTypes.generated.h"

class AEnhancedProjectileBase;
class AActor;
class UStateTree;
class UEnhancedProjectileDefinition;
class UDamageType;
class UNiagaraSystem;
class UPrimitiveComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EEnhancedProjectileNetworkPolicy : uint8
{
	ServerAuthority UMETA(DisplayName = "Server Authority"),
	ReplicatedActor UMETA(DisplayName = "Replicated Actor"),
	ClientPredicted UMETA(DisplayName = "Client Predicted"),
	LocalOnly UMETA(DisplayName = "Local Only")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileContextReplicationMode : uint8
{
	None UMETA(DisplayName = "None"),
	Minimal UMETA(DisplayName = "Minimal"),
	TagsAndParameters UMETA(DisplayName = "Tags And Parameters"),
	Full UMETA(DisplayName = "Full Object References")
};

UENUM(BlueprintType)
enum class EEnhancedProjectilePredictionValidationStatus : uint8
{
	Accepted UMETA(DisplayName = "Accepted"),
	Rejected UMETA(DisplayName = "Rejected"),
	InvalidOwner UMETA(DisplayName = "Invalid Owner"),
	InvalidDefinition UMETA(DisplayName = "Invalid Definition"),
	Duplicate UMETA(DisplayName = "Duplicate"),
	RateLimited UMETA(DisplayName = "Rate Limited"),
	OutOfRange UMETA(DisplayName = "Out Of Range"),
	SourceMismatch UMETA(DisplayName = "Source Mismatch"),
	AimMismatch UMETA(DisplayName = "Aim Mismatch"),
	TraceMissed UMETA(DisplayName = "Trace Missed"),
	ImpactMismatch UMETA(DisplayName = "Impact Mismatch"),
	TargetMismatch UMETA(DisplayName = "Target Mismatch"),
	ServerError UMETA(DisplayName = "Server Error")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileImpactPolicy : uint8
{
	Stop UMETA(DisplayName = "Stop"),
	Bounce UMETA(DisplayName = "Bounce"),
	Pierce UMETA(DisplayName = "Pierce"),
	Detonate UMETA(DisplayName = "Detonate"),
	Ignore UMETA(DisplayName = "Ignore")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileVelocitySpace : uint8
{
	World UMETA(DisplayName = "World"),
	Local UMETA(DisplayName = "Local"),
	ActorForward UMETA(DisplayName = "Actor Forward"),
	TargetDirection UMETA(DisplayName = "Target Direction")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileFXTransformSource : uint8
{
	Projectile UMETA(DisplayName = "Projectile"),
	ImpactPoint UMETA(DisplayName = "Impact Point")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileDestroyReason : uint8
{
	Unknown UMETA(DisplayName = "Unknown"),
	Impact UMETA(DisplayName = "Impact"),
	DistanceLimit UMETA(DisplayName = "Distance Limit"),
	TimeLimit UMETA(DisplayName = "Time Limit"),
	ReturnCompleted UMETA(DisplayName = "Return Completed"),
	Detonate UMETA(DisplayName = "Detonate"),
	Manual UMETA(DisplayName = "Manual")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileFXSelectionMode : uint8
{
	ExplicitFXName UMETA(DisplayName = "Explicit FX Name"),
	DestroyReason UMETA(DisplayName = "Destroy Reason")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileHealthDepletedPolicy : uint8
{
	Destroy UMETA(DisplayName = "Destroy"),
	Detonate UMETA(DisplayName = "Detonate"),
	Deflect UMETA(DisplayName = "Deflect"),
	Split UMETA(DisplayName = "Split"),
	Disable UMETA(DisplayName = "Disable"),
	CustomDelegate UMETA(DisplayName = "Custom Delegate")
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileHealthConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	bool bEnableHealth = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0"))
	float MaxHealth = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0"))
	float Armor = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0"))
	int32 MaxExternalHitCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	EEnhancedProjectileHealthDepletedPolicy DepletedPolicy = EEnhancedProjectileHealthDepletedPolicy::Destroy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	FName SplitSpawnProfileName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0"))
	float DeflectSpeedScale = 1.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileFXInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "VFX")
	TSoftObjectPtr<UNiagaraSystem> VFX;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SFX")
	TSoftObjectPtr<USoundBase> SFX;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	EEnhancedProjectileFXTransformSource TransformSource = EEnhancedProjectileFXTransformSource::ImpactPoint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	FRotator RotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	FVector Scale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SFX", meta = (ClampMin = "0"))
	float VolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SFX", meta = (ClampMin = "0"))
	float PitchMultiplier = 1.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileSpawnInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSubclassOf<AEnhancedProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TObjectPtr<const UEnhancedProjectileDefinition> ProjectileDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	bool bOverrideInitialSpeed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0", EditCondition = "bOverrideInitialSpeed"))
	float InitialSpeed = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ownership")
	bool bInheritSource = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision")
	ESpawnActorCollisionHandlingMethod CollisionHandling = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileMovementConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0"))
	float InitialSpeed = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0"))
	float MaxSpeed = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float GravityScale = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bRotationFollowsVelocity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bSweepCollision = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bShouldBounce = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "bShouldBounce", ClampMin = "0"))
	float Bounciness = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "bShouldBounce", ClampMin = "0"))
	float Friction = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing", meta = (ClampMin = "0"))
	float HomingAcceleration = 8000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simulation", meta = (ClampMin = "0.0166", ClampMax = "0.50"))
	float MaxSimulationTimeStep = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simulation", meta = (ClampMin = "1", ClampMax = "25"))
	int32 MaxSimulationIterations = 8;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileImpactResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FHitResult Hit;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FVector ImpactVelocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	int32 PierceCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	float ServerTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FGameplayTagContainer SurfaceTags;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	FGameplayTagContainer TargetTags;

	UPROPERTY(BlueprintReadOnly, Category = "Impact")
	TEnumAsByte<EPhysicalSurface> PhysicalSurface = SurfaceType_Default;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePredictionValidationConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation")
	bool bEnableServerValidation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation")
	bool bRequireClientPredictedPolicy = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation")
	bool bRequireServerTraceHit = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation")
	bool bRequireHitActorMatch = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0"))
	float SourceLocationTolerance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0"))
	float ImpactLocationTolerance = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0", ClampMax = "180"))
	float AimToleranceDegrees = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0"))
	float MaxDistancePadding = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0"))
	float LifetimeGraceSeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "1", ClampMax = "240"))
	int32 MaxReportsPerSecond = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Validation", meta = (ClampMin = "0.1"))
	float DuplicateMemorySeconds = 3.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileReplicationConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bReplicateMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bDisableReplicatedMovementForClientPredicted = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bReplicateImpactState = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bReplicateHealthState = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bReplicateDamageEvents = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bReplicateRuntimeCounters = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	bool bUseDormancyWhenPooledInactive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication", meta = (ClampMin = "1"))
	float NetUpdateFrequency = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication", meta = (ClampMin = "1"))
	float MinNetUpdateFrequency = 10.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePredictionValidationResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 PredictionId = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 ImpactSequence = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	bool bAccepted = false;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	EEnhancedProjectilePredictionValidationStatus Status = EEnhancedProjectilePredictionValidationStatus::Rejected;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FString Message;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FHitResult ServerHit;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	float ServerReceiveTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	float SourceLocationError = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	float ImpactLocationError = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	float AimErrorDegrees = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePhysicalSurfaceTagMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surface")
	TEnumAsByte<EPhysicalSurface> SurfaceType = SurfaceType_Default;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surface")
	FGameplayTagContainer SurfaceTags;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileResponseRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FName RuleName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FGameplayTagQuery TagQuery;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bMatchIfQueryEmpty = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bUsePolicyOverride = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact", meta = (EditCondition = "bUsePolicyOverride"))
	EEnhancedProjectileImpactPolicy PolicyOverride = EEnhancedProjectileImpactPolicy::Stop;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bConsumeImpact = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float BounceMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	bool bSpawnChildren = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (EditCondition = "bSpawnChildren"))
	FName SpawnProfileName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "1", ClampMax = "128", EditCondition = "bSpawnChildren"))
	int32 SpawnCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "180", EditCondition = "bSpawnChildren"))
	float SpawnSpreadAngleDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	bool bPlayFX = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX", meta = (EditCondition = "bPlayFX"))
	FName FXProfileName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tags")
	FGameplayTagContainer ResponseTags;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileDamageEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "0"))
	float DamageAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "0"))
	float ArmorPierce = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	FVector DamageDirection = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AActor> DamageInstigator = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AActor> DamageCauser = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TSubclassOf<UDamageType> DamageType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	FGameplayTagContainer DamageTags;

	UPROPERTY(BlueprintReadOnly, Category = "Damage")
	float ServerTime = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectilePostHitDecision
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	EEnhancedProjectileImpactPolicy OverrideImpactPolicy = EEnhancedProjectileImpactPolicy::Stop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ScriptName = "ShouldOverrideImpactPolicy"))
	bool bOverrideImpactPolicy = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	bool bConsumeImpact = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	bool bSpawnChildren = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FName SpawnProfileName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "1", ClampMax = "128"))
	int32 SpawnCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0", ClampMax = "180"))
	float SpawnSpreadAngleDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0"))
	float BounceMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	bool bPlayFX = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FName FXProfileName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FGameplayTagContainer ResponseTags;
};
