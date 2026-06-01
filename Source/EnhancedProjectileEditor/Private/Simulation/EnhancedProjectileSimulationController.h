// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileDebugTypes.h"

class AEnhancedProjectileBase;
class AActor;
class FAdvancedPreviewScene;
class UEnhancedProjectileDefinition;
class UEnhancedProjectileSimulationScenario;
class USceneComponent;
class USkeletalMeshComponent;
class UStateTree;
enum class EEnhancedProjectileSimulationSourceType : uint8;

struct FEnhancedProjectileSimulationFrame
{
	int32 FrameIndex = 0;
	float TimeSeconds = 0.0f;
	int32 LiveProjectileCount = 0;
	int32 SpawnedProjectileCount = 0;
	int32 ManualProjectileTickCount = 0;
	int32 WorldTickCount = 0;
	FEnhancedProjectileDebugSnapshot Snapshot;
};

struct FEnhancedProjectileTrajectoryPoint
{
	FVector Location = FVector::ZeroVector;
	float TimeSeconds = 0.0f;
	bool bIsArmed = false;
	bool bHasImpacted = false;
};

struct FEnhancedProjectileFrozenTrajectory
{
	FString Label;
	TArray<FEnhancedProjectileTrajectoryPoint> Points;
	bool bComparisonTrajectory = false;
};

enum class EEnhancedProjectileSimulationPreset : uint8
{
	OpenRange,
	WalledArena,
	MovingTarget,
	SocketSource
};

struct FEnhancedProjectilePreviewProjectile
{
	TWeakObjectPtr<AEnhancedProjectileBase> Actor;
	TArray<FVector> Trajectory;
	TArray<FEnhancedProjectileTrajectoryPoint> TrajectoryPoints;
	bool bComparisonProjectile = false;
	bool bPooledInactive = false;
};

class FEnhancedProjectileSimulationController : public TSharedFromThis<FEnhancedProjectileSimulationController>
{
public:
	FEnhancedProjectileSimulationController();
	~FEnhancedProjectileSimulationController();

	FAdvancedPreviewScene& GetPreviewScene() const;
	UWorld* GetPreviewWorld() const;

	void SetDefinition(UEnhancedProjectileDefinition* InDefinition);
	void SetComparisonDefinition(UEnhancedProjectileDefinition* InDefinition);
	void SetStateTree(UStateTree* InStateTree);
	void SetProjectileClass(UClass* InProjectileClass);
	void SetScenario(UEnhancedProjectileSimulationScenario* InScenario);

	UEnhancedProjectileDefinition* GetDefinition() const { return Definition.Get(); }
	UEnhancedProjectileDefinition* GetComparisonDefinition() const { return ComparisonDefinition.Get(); }
	UStateTree* GetStateTree() const { return StateTree.Get(); }
	UClass* GetProjectileClass() const { return ProjectileClass.Get(); }
	UEnhancedProjectileSimulationScenario* GetScenario() const { return Scenario.Get(); }
	FText GetValidationText() const { return ValidationText; }

	void LoadReturnToSourceSample();
	void LoadPreset(EEnhancedProjectileSimulationPreset Preset);
	void ResetSimulation();
	void ResetProjectileSimulation();
	void Play();
	void Pause();
	void TogglePlay();
	void Step();
	void Tick(float DeltaTime);
	void NotifyEditableAssetChanged();
	void StartStateTreeTracing();
	void StopStateTreeTracing();

	bool IsPlaying() const { return bPlaying; }
	float GetElapsedTime() const { return ElapsedTime; }
	const TArray<FVector>& GetTrajectory() const { return Trajectory; }
	const TArray<FEnhancedProjectileSimulationFrame>& GetFrames() const { return Frames; }
	const TArray<FEnhancedProjectilePreviewProjectile>& GetPreviewProjectiles() const { return Projectiles; }
	const TArray<FEnhancedProjectileFrozenTrajectory>& GetFrozenTrajectories() const { return FrozenTrajectories; }
	void FreezeCurrentTrajectories();
	void ClearFrozenTrajectories();
	void GetPreviewWorldActors(TArray<TWeakObjectPtr<AActor>>& OutActors) const;
	AActor* GetSourceActor() const { return SourceActor.Get(); }
	AActor* GetAttachedSourceActor() const { return AttachedSourceActor.Get(); }
	FTransform GetPreviewSourceTransform() const;
	bool IsPreviewSourceActor(const AActor* Actor) const;
	bool IsPreviewLauncherSourceActor(const AActor* Actor) const;
	bool IsPreviewAttachedSourceActor(const AActor* Actor) const;
	bool IsPreviewTargetActor(const AActor* Actor) const;
	bool IsPreviewObstacleActor(const AActor* Actor) const;
	bool IsPreviewCustomPlacedActor(const AActor* Actor) const;
	bool IsPreviewProjectileActor(const AActor* Actor) const;
	bool CanEditPreviewActorTransform(const AActor* Actor) const;
	bool CanDeletePreviewActor(const AActor* Actor) const;
	void ApplyPreviewActorTransform(AActor* Actor, const FTransform& NewTransform);
	bool DeletePreviewActor(AActor* Actor);
	void SynchronizePreviewWorldActorTracking();
	void SetSourceType(EEnhancedProjectileSimulationSourceType NewType);
	void CaptureCurrentPreviewLayoutToScenario();
	UEnhancedProjectileSimulationScenario* GetOrCreateEditableScenario();
	AActor* AddWallObstacle();
	FText GetSourceSummaryText() const;
	void DestroyAllProjectilesInPreviewWorld();
	FText GetStatusText() const;
	int32 GetSpawnedProjectileCount() const { return SpawnedProjectileCount; }
	int32 GetLiveProjectileCount() const;
	int32 GetManualProjectileTickCount() const { return ManualProjectileTickCount; }
	int32 GetWorldTickCount() const { return WorldTickCount; }
	AEnhancedProjectileBase* GetDebugProjectile() const;

private:
	void SpawnPreviewActors();
	void SpawnSourceActor();
	void SpawnTargetActor();
	void SpawnObstacles();
	void SpawnCustomPlacedActors();
	UEnhancedProjectileSimulationScenario* EnsureEditableScenario();
	int32 FindObstacleIndexForActor(const AActor* Actor) const;
	int32 FindCustomPlacedActorIndexForActor(const AActor* Actor) const;
	void CapturePlacedActorsToScenario(UEnhancedProjectileSimulationScenario& ActiveScenario) const;
	void ApplyPlacedActorsToScenario(UEnhancedProjectileSimulationScenario& ActiveScenario);
	AEnhancedProjectileBase* SpawnProjectileFromSource(const UEnhancedProjectileDefinition* DefinitionToUse, UStateTree* StateTreeToUse, bool bComparisonProjectile);
	void AddTrajectoryPoint(FEnhancedProjectilePreviewProjectile& PreviewProjectile) const;
	void IgnoreProjectileCollisionPairs(AEnhancedProjectileBase& NewProjectile);
	void DestroyPreviewActors(bool bDestroyProjectiles);
	void DeactivateAllProjectilesForPool();
	void DeactivateProjectileForPool(AEnhancedProjectileBase& ProjectileActor);
	bool HandlePreviewProjectileDestroyRequested(AEnhancedProjectileBase& ProjectileActor);
	bool IsPooledInactiveProjectileActor(const AActor* Actor) const;
	void AdvanceSourceAnimation(float StepDelta);
	void AdvanceTarget(float StepDelta);
	void AdvanceProjectile(AEnhancedProjectileBase& InProjectile, float StepDelta);
	void HandleTimedSpawns(float PreviousElapsedTime, float NewElapsedTime);
	void FireProjectileNow();
	FTransform ResolveSourceTransform() const;
	FVector ResolveTargetLocation() const;
	USceneComponent* ResolveTargetComponentForHoming();
	USceneComponent* ConfigurePreviewActorVisuals(AActor& Actor, const struct FEnhancedProjectileSimulationMeshScenario& MeshScenario, FName ComponentName) const;
	USkeletalMeshComponent* FindSourceSkeletalMesh() const;
	void RecordFrame();

	TUniquePtr<FAdvancedPreviewScene> PreviewScene;
	TStrongObjectPtr<UEnhancedProjectileSimulationScenario> TransientPresetScenario;
	TWeakObjectPtr<UEnhancedProjectileSimulationScenario> Scenario;
	TWeakObjectPtr<UEnhancedProjectileDefinition> Definition;
	TWeakObjectPtr<UEnhancedProjectileDefinition> ComparisonDefinition;
	TWeakObjectPtr<UStateTree> StateTree;
	TWeakObjectPtr<UClass> ProjectileClass;
	TWeakObjectPtr<AEnhancedProjectileBase> Projectile;
	TArray<FEnhancedProjectilePreviewProjectile> Projectiles;
	TWeakObjectPtr<AActor> SourceActor;
	TWeakObjectPtr<AActor> AttachedSourceActor;
	TWeakObjectPtr<AActor> TargetActor;
	TWeakObjectPtr<USceneComponent> SourceComponent;
	TWeakObjectPtr<USceneComponent> TargetComponent;
	TWeakObjectPtr<USceneComponent> TargetSocketProxyComponent;
	TArray<TWeakObjectPtr<AActor>> ObstacleActors;
	TArray<TWeakObjectPtr<AActor>> CustomPlacedActors;

	TArray<FVector> Trajectory;
	TArray<FEnhancedProjectileSimulationFrame> Frames;
	TArray<FEnhancedProjectileFrozenTrajectory> FrozenTrajectories;

	FTransform SpawnTransform = FTransform::Identity;
	FTransform TargetTransform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 0.0, 100.0));
	float TargetCollisionRadius = 50.0f;
	float SourceAnimationTime = 0.0f;
	float NextIntervalFireTime = 0.0f;
	int32 SpawnedProjectileCount = 0;
	int32 ManualProjectileTickCount = 0;
	int32 WorldTickCount = 0;
	int32 StateTreeTraceId = INDEX_NONE;
	FText ValidationText;

	bool bPlaying = false;
	bool bHasBegunPlay = false;
	bool bOwnsStateTreeTrace = false;
	float ElapsedTime = 0.0f;
	int32 FrameCounter = 0;
	float FixedTimeStep = 1.0f / 60.0f;
};
