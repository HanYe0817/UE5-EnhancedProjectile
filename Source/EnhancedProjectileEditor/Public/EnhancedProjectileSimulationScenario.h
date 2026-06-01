// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EnhancedProjectileSimulationScenario.generated.h"

class AEnhancedProjectileBase;
class AActor;
class UAnimationAsset;
class UEnhancedProjectileDefinition;
class USkeletalMesh;
class UStaticMesh;
class UStateTree;

UENUM(BlueprintType)
enum class EEnhancedProjectileSimulationTargetMovementMode : uint8
{
	Stationary UMETA(DisplayName = "Stationary"),
	Linear UMETA(DisplayName = "Linear"),
	PingPong UMETA(DisplayName = "Ping Pong"),
	Circle UMETA(DisplayName = "Circle"),
	SineWave UMETA(DisplayName = "Sine Wave")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileSimulationSourceType : uint8
{
	LauncherActor UMETA(DisplayName = "Launcher Actor"),
	Character UMETA(DisplayName = "Character")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileSimulationPlacedActorRole : uint8
{
	Source UMETA(DisplayName = "Source"),
	AttachedSource UMETA(DisplayName = "Attached Source"),
	Target UMETA(DisplayName = "Target"),
	Obstacle UMETA(DisplayName = "Obstacle"),
	Custom UMETA(DisplayName = "Custom")
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationMeshScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	TSubclassOf<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mesh")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mesh")
	TObjectPtr<UStaticMesh> StaticMesh;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationAttachedSourceScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FEnhancedProjectileSimulationMeshScenario Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attach")
	FName AttachToSourceSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attach")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FName ProjectileSourceSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bUseAsProjectileSource = true;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationSourceScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	EEnhancedProjectileSimulationSourceType SourceType = EEnhancedProjectileSimulationSourceType::LauncherActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FEnhancedProjectileSimulationMeshScenario Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FTransform Transform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UAnimationAsset> Animation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	bool bLoopAnimation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FName ProjectileSourceSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bAimAtTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bFireImmediatelyOnReset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0"))
	float FireIntervalSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0"))
	TArray<float> AnimationFireTimesSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launcher Visualization", meta = (ClampMin = "0"))
	float LauncherBarrelLength = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launcher Visualization", meta = (ClampMin = "0"))
	float LauncherMuzzleRadius = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launcher Visualization", meta = (ClampMin = "0"))
	float LauncherDirectionPreviewLength = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launcher Visualization", meta = (ClampMin = "0", ClampMax = "120"))
	float LauncherConeAngleDegrees = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached Source")
	FEnhancedProjectileSimulationAttachedSourceScenario AttachedSource;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationTargetScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FEnhancedProjectileSimulationMeshScenario Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	FTransform Transform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 0.0, 100.0));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target", meta = (ClampMin = "0"))
	float CollisionRadius = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	FName TargetSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	EEnhancedProjectileSimulationTargetMovementMode MovementMode = EEnhancedProjectileSimulationTargetMovementMode::Stationary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector LinearVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0"))
	float PingPongDistance = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0"))
	float MovementPeriodSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector MovementAxis = FVector::RightVector;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationObstacleScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	FTransform Transform = FTransform(FRotator::ZeroRotator, FVector(1400.0, 0.0, 100.0));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	FVector Extent = FVector(50.0, 300.0, 150.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	TEnumAsByte<ECollisionChannel> CollisionChannel = ECC_WorldStatic;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileSimulationPlacedActorScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	EEnhancedProjectileSimulationPlacedActorRole Role = EEnhancedProjectileSimulationPlacedActorRole::Custom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	int32 RoleIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FName StableName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FString ActorLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor")
	FEnhancedProjectileSimulationMeshScenario Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transform")
	FTransform Transform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transform")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	FVector BoxExtent = FVector(50.0, 50.0, 50.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (ClampMin = "0"))
	float SphereRadius = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	TEnumAsByte<ECollisionChannel> CollisionChannel = ECC_WorldStatic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	bool bCollisionEnabled = true;
};

USTRUCT(BlueprintType)
struct FEnhancedProjectileNetworkSimulationOptions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network")
	bool bEnableClientGhost = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network", meta = (ClampMin = "0"))
	float FakeLatencyMs = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network", meta = (ClampMin = "0"))
	float CorrectionIntervalSeconds = 0.1f;
};

UCLASS(BlueprintType)
class ENHANCEDPROJECTILEEDITOR_API UEnhancedProjectileSimulationScenario : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UEnhancedProjectileDefinition> Definition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<AEnhancedProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStateTree> StateTreeOverride;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
	FEnhancedProjectileSimulationSourceScenario Source;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	FTransform SpawnTransform = FTransform(FRotator::ZeroRotator, FVector::ZeroVector);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	FName SourceSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targets")
	TArray<FEnhancedProjectileSimulationTargetScenario> Targets;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacles")
	TArray<FEnhancedProjectileSimulationObstacleScenario> Obstacles;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Actors")
	TArray<FEnhancedProjectileSimulationPlacedActorScenario> PlacedActors;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Network")
	FEnhancedProjectileNetworkSimulationOptions NetworkOptions;
};
