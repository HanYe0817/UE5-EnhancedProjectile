// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Simulation/EnhancedProjectileSimulationController.h"

#include "AdvancedPreviewScene.h"
#include "Animation/AnimationAsset.h"
#include "Components/ActorComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileMovementComponent.h"
#include "EnhancedProjectileSimulationScenario.h"
#include "EnhancedProjectileStateTreeComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "StateTree.h"
#include "StateTreeModule.h"

namespace
{
constexpr float DefaultTargetRadius = 50.0f;
constexpr int32 MaxPreviewProjectilesPerClass = 30;
const FName PreviewActorTag(TEXT("EnhancedProjectile.PreviewActor"));
const FName PreviewSourceTag(TEXT("EnhancedProjectile.Source"));
const FName PreviewAttachedSourceTag(TEXT("EnhancedProjectile.AttachedSource"));
const FName PreviewTargetTag(TEXT("EnhancedProjectile.Target"));
const FName PreviewObstacleTag(TEXT("EnhancedProjectile.Obstacle"));
const FName PreviewCustomPlacedActorTag(TEXT("EnhancedProjectile.CustomPlacedActor"));
const FName PreviewProjectileTag(TEXT("EnhancedProjectile.Projectile"));

void AddPreviewActorTag(AActor* Actor, const FName RoleTag)
{
	if (!Actor)
	{
		return;
	}

	Actor->Tags.AddUnique(PreviewActorTag);
	Actor->Tags.AddUnique(RoleTag);
}

bool IsPreviewActor(const AActor* Actor)
{
	return Actor && Actor->Tags.Contains(PreviewActorTag);
}

void MarkPreviewActorTransactional(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}

	Actor->SetFlags(RF_Transactional);

	TArray<UActorComponent*> Components;
	Actor->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (Component)
		{
			Component->SetFlags(RF_Transactional);
		}
	}
}

void ModifyPreviewActorForTransaction(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}

	MarkPreviewActorTransactional(Actor);

	if (UWorld* World = Actor->GetWorld())
	{
		World->Modify();
	}
	if (ULevel* Level = Actor->GetLevel())
	{
		Level->Modify();
	}

	Actor->Modify();

	TArray<UActorComponent*> Components;
	Actor->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (Component)
		{
			Component->Modify();
		}
	}
}

void AddUniqueValidActor(TArray<TWeakObjectPtr<AActor>>& Actors, AActor* Actor)
{
	if (Actor && !Actor->IsActorBeingDestroyed())
	{
		Actors.AddUnique(Actor);
	}
}

FString GetPreviewActorLabel(const AActor& Actor)
{
#if WITH_EDITOR
	return Actor.GetActorLabel();
#else
	return Actor.GetName();
#endif
}

void CaptureActorVisuals(const AActor& Actor, FEnhancedProjectileSimulationMeshScenario& OutMeshScenario)
{
	OutMeshScenario.ActorClass = Actor.GetClass();
	if (const USkeletalMeshComponent* SkeletalMeshComponent = Actor.FindComponentByClass<USkeletalMeshComponent>())
	{
		OutMeshScenario.SkeletalMesh = SkeletalMeshComponent->GetSkeletalMeshAsset();
	}
	if (const UStaticMeshComponent* StaticMeshComponent = Actor.FindComponentByClass<UStaticMeshComponent>())
	{
		OutMeshScenario.StaticMesh = StaticMeshComponent->GetStaticMesh();
	}
}

FEnhancedProjectileSimulationPlacedActorScenario MakePlacedActorRecord(
	const AActor& Actor,
	EEnhancedProjectileSimulationPlacedActorRole Role,
	int32 RoleIndex,
	FName StableName)
{
	FEnhancedProjectileSimulationPlacedActorScenario Record;
	Record.Role = Role;
	Record.RoleIndex = RoleIndex;
	Record.StableName = StableName;
	Record.ActorLabel = GetPreviewActorLabel(Actor);
	Record.Transform = Actor.GetActorTransform();
	if (const USceneComponent* RootComponent = Actor.GetRootComponent())
	{
		Record.RelativeTransform = RootComponent->GetRelativeTransform();
		if (const UBoxComponent* BoxComponent = Cast<UBoxComponent>(RootComponent))
		{
			Record.BoxExtent = BoxComponent->GetUnscaledBoxExtent();
			Record.CollisionChannel = BoxComponent->GetCollisionObjectType();
			Record.bCollisionEnabled = BoxComponent->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		}
		else if (const USphereComponent* SphereComponent = Cast<USphereComponent>(RootComponent))
		{
			Record.SphereRadius = SphereComponent->GetUnscaledSphereRadius();
			Record.CollisionChannel = SphereComponent->GetCollisionObjectType();
			Record.bCollisionEnabled = SphereComponent->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		}
		else if (const UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(RootComponent))
		{
			Record.BoxExtent = PrimitiveComponent->Bounds.BoxExtent;
			Record.CollisionChannel = PrimitiveComponent->GetCollisionObjectType();
			Record.bCollisionEnabled = PrimitiveComponent->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		}
	}
	CaptureActorVisuals(Actor, Record.Actor);
	return Record;
}

FVector GetSafeAxis(const FVector& Axis)
{
	return Axis.IsNearlyZero() ? FVector::RightVector : Axis.GetSafeNormal();
}

FQuat MakeAimRotation(const FTransform& SourceTransform, const FVector& TargetLocation)
{
	const FVector AimDirection = (TargetLocation - SourceTransform.GetLocation()).GetSafeNormal();
	return AimDirection.IsNearlyZero() ? SourceTransform.GetRotation() : AimDirection.ToOrientationQuat();
}

bool DidCrossLoopedTime(float PreviousTime, float CurrentTime, float FireTime, float LoopDuration)
{
	if (LoopDuration <= UE_KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float PreviousLoopTime = FMath::Fmod(FMath::Max(PreviousTime, 0.0f), LoopDuration);
	const float CurrentLoopTime = FMath::Fmod(FMath::Max(CurrentTime, 0.0f), LoopDuration);
	const float ClampedFireTime = FMath::Fmod(FMath::Max(FireTime, 0.0f), LoopDuration);

	if (CurrentLoopTime >= PreviousLoopTime)
	{
		return PreviousLoopTime < ClampedFireTime && ClampedFireTime <= CurrentLoopTime;
	}

	return ClampedFireTime > PreviousLoopTime || ClampedFireTime <= CurrentLoopTime;
}

FString GetSourceTypeDisplayName(EEnhancedProjectileSimulationSourceType SourceType)
{
	switch (SourceType)
	{
	case EEnhancedProjectileSimulationSourceType::Character:
		return TEXT("Character");
	case EEnhancedProjectileSimulationSourceType::LauncherActor:
	default:
		return TEXT("Launcher Actor");
	}
}

UStaticMesh* LoadPreviewCubeMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void AddDefaultLauncherBodyVisual(AActor& Actor, USceneComponent& RootComponent)
{
	UStaticMesh* CubeMesh = LoadPreviewCubeMesh();
	if (!CubeMesh)
	{
		return;
	}

	UStaticMeshComponent* BodyVisual = NewObject<UStaticMeshComponent>(&Actor, TEXT("LauncherBodyVisual"));
	BodyVisual->SetupAttachment(&RootComponent);
	BodyVisual->SetStaticMesh(CubeMesh);
	BodyVisual->SetRelativeLocation(FVector(-60.0, 0.0, 0.0));
	BodyVisual->SetRelativeScale3D(FVector(1.2, 0.24, 0.24));
	BodyVisual->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyVisual->SetCollisionObjectType(ECC_WorldDynamic);
	BodyVisual->SetCollisionResponseToAllChannels(ECR_Block);
	BodyVisual->RegisterComponent();
}
}

FEnhancedProjectileSimulationController::FEnhancedProjectileSimulationController()
{
	PreviewScene = MakeUnique<FAdvancedPreviewScene>(FPreviewScene::ConstructionValues());
	LoadPreset(EEnhancedProjectileSimulationPreset::OpenRange);
}

FEnhancedProjectileSimulationController::~FEnhancedProjectileSimulationController()
{
	StopStateTreeTracing();
	DestroyPreviewActors(true);
}

FAdvancedPreviewScene& FEnhancedProjectileSimulationController::GetPreviewScene() const
{
	check(PreviewScene);
	return *PreviewScene;
}

UWorld* FEnhancedProjectileSimulationController::GetPreviewWorld() const
{
	return PreviewScene ? PreviewScene->GetWorld() : nullptr;
}

void FEnhancedProjectileSimulationController::SetDefinition(UEnhancedProjectileDefinition* InDefinition)
{
	CaptureCurrentPreviewLayoutToScenario();
	Definition = InDefinition;
	ValidationText = FText::GetEmpty();
	if (InDefinition && InDefinition->StateTreeAsset)
	{
		StateTree = InDefinition->StateTreeAsset;
	}
	if (UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario())
	{
		ActiveScenario->Modify();
		ActiveScenario->Definition = InDefinition;
		ActiveScenario->StateTreeOverride = StateTree.Get();
		ActiveScenario->MarkPackageDirty();
	}
	ResetProjectileSimulation();
}

void FEnhancedProjectileSimulationController::SetComparisonDefinition(UEnhancedProjectileDefinition* InDefinition)
{
	CaptureCurrentPreviewLayoutToScenario();
	ComparisonDefinition = InDefinition;
	ValidationText = InDefinition
		? FText::FromString(FString::Printf(TEXT("A/B comparison: %s"), *InDefinition->GetName()))
		: FText::GetEmpty();
	ResetProjectileSimulation();
}

void FEnhancedProjectileSimulationController::SetStateTree(UStateTree* InStateTree)
{
	CaptureCurrentPreviewLayoutToScenario();
	StateTree = InStateTree;
	ValidationText = FText::GetEmpty();
	if (UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario())
	{
		ActiveScenario->Modify();
		ActiveScenario->StateTreeOverride = InStateTree;
		ActiveScenario->MarkPackageDirty();
	}
	ResetProjectileSimulation();
}

void FEnhancedProjectileSimulationController::SetProjectileClass(UClass* InProjectileClass)
{
	CaptureCurrentPreviewLayoutToScenario();
	if (InProjectileClass && !InProjectileClass->IsChildOf(AEnhancedProjectileBase::StaticClass()))
	{
		ProjectileClass.Reset();
		ValidationText = FText::FromString(FString::Printf(
			TEXT("Rejected Projectile Blueprint: %s is not derived from AEnhancedProjectileBase."),
			*InProjectileClass->GetName()));
	}
	else
	{
		ProjectileClass = InProjectileClass;
		ValidationText = InProjectileClass
			? FText::FromString(FString::Printf(TEXT("Projectile Blueprint: %s"), *InProjectileClass->GetName()))
			: FText::GetEmpty();
	}
	if (UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario())
	{
		ActiveScenario->Modify();
		ActiveScenario->ProjectileClass = ProjectileClass.IsValid() ? Cast<UClass>(ProjectileClass.Get()) : nullptr;
		ActiveScenario->MarkPackageDirty();
	}
	ResetProjectileSimulation();
}

void FEnhancedProjectileSimulationController::SetScenario(UEnhancedProjectileSimulationScenario* InScenario)
{
	if (InScenario != TransientPresetScenario.Get())
	{
		TransientPresetScenario.Reset();
	}
	Scenario = InScenario;
	ValidationText = FText::GetEmpty();
	if (InScenario)
	{
		ApplyPlacedActorsToScenario(*InScenario);
		Definition = InScenario->Definition;
		StateTree = InScenario->StateTreeOverride ? InScenario->StateTreeOverride.Get() : (Definition.IsValid() ? Definition->StateTreeAsset.Get() : nullptr);
		ProjectileClass = InScenario->ProjectileClass.Get();
		SpawnTransform = InScenario->Source.Transform.Equals(FTransform::Identity) ? InScenario->SpawnTransform : InScenario->Source.Transform;

		if (InScenario->Targets.Num() > 0)
		{
			TargetTransform = InScenario->Targets[0].Transform;
			TargetCollisionRadius = InScenario->Targets[0].CollisionRadius;
		}
		else
		{
			TargetTransform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 0.0, 100.0));
			TargetCollisionRadius = DefaultTargetRadius;
		}
	}
	ResetSimulation();
}

void FEnhancedProjectileSimulationController::LoadReturnToSourceSample()
{
	UEnhancedProjectileDefinition* SampleDefinition = LoadObject<UEnhancedProjectileDefinition>(
		nullptr,
		TEXT("/EnhancedProjectile/Samples/DA_EP_ReturnToSource.DA_EP_ReturnToSource"));
	SetDefinition(SampleDefinition);
}

void FEnhancedProjectileSimulationController::LoadPreset(EEnhancedProjectileSimulationPreset Preset)
{
	UEnhancedProjectileSimulationScenario* NewScenario = NewObject<UEnhancedProjectileSimulationScenario>(GetTransientPackage(), NAME_None, RF_Transient);
	NewScenario->Definition = Definition.Get();
	NewScenario->StateTreeOverride = StateTree.Get();
	NewScenario->ProjectileClass = ProjectileClass.IsValid() ? ProjectileClass.Get() : nullptr;
	NewScenario->Source.SourceType = EEnhancedProjectileSimulationSourceType::LauncherActor;
	NewScenario->Source.Transform = FTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	NewScenario->Source.bAimAtTarget = false;
	NewScenario->Source.bFireImmediatelyOnReset = true;
	NewScenario->Source.FireIntervalSeconds = 0.0f;

	FEnhancedProjectileSimulationTargetScenario& Target = NewScenario->Targets.AddDefaulted_GetRef();
	Target.Transform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 0.0, 100.0));
	Target.CollisionRadius = 75.0f;

	switch (Preset)
	{
	case EEnhancedProjectileSimulationPreset::WalledArena:
		NewScenario->Source.FireIntervalSeconds = 0.65f;
		Target.Transform.SetLocation(FVector(2100.0, 0.0, 100.0));
		{
			const FVector ArenaCenter(1100.0, 0.0, 120.0);
			const FVector WallExtents[] =
			{
				FVector(60.0, 1500.0, 260.0),
				FVector(60.0, 1500.0, 260.0),
				FVector(1300.0, 60.0, 260.0),
				FVector(1300.0, 60.0, 260.0)
			};
			const FVector WallLocations[] =
			{
				ArenaCenter + FVector(-1250.0, 0.0, 0.0),
				ArenaCenter + FVector(1250.0, 0.0, 0.0),
				ArenaCenter + FVector(0.0, -1450.0, 0.0),
				ArenaCenter + FVector(0.0, 1450.0, 0.0)
			};
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(WallLocations); ++Index)
			{
				FEnhancedProjectileSimulationObstacleScenario& Obstacle = NewScenario->Obstacles.AddDefaulted_GetRef();
				Obstacle.Transform = FTransform(FRotator::ZeroRotator, WallLocations[Index]);
				Obstacle.Extent = WallExtents[Index];
			}
		}
		break;

	case EEnhancedProjectileSimulationPreset::MovingTarget:
		NewScenario->Source.FireIntervalSeconds = 0.5f;
		Target.MovementMode = EEnhancedProjectileSimulationTargetMovementMode::PingPong;
		Target.MovementAxis = FVector::RightVector;
		Target.PingPongDistance = 900.0f;
		Target.MovementPeriodSeconds = 2.25f;
		break;

	case EEnhancedProjectileSimulationPreset::SocketSource:
		NewScenario->Source.SourceType = EEnhancedProjectileSimulationSourceType::Character;
		NewScenario->Source.Actor.ActorClass = ACharacter::StaticClass();
		NewScenario->Source.bAimAtTarget = true;
		NewScenario->Source.ProjectileSourceSocket = TEXT("Muzzle");
		NewScenario->Source.AnimationFireTimesSeconds = { 0.12f, 0.34f };
		NewScenario->Source.FireIntervalSeconds = 0.0f;
		Target.MovementMode = EEnhancedProjectileSimulationTargetMovementMode::Circle;
		Target.PingPongDistance = 500.0f;
		Target.MovementPeriodSeconds = 4.0f;
		break;

	default:
		break;
	}

	TransientPresetScenario.Reset(NewScenario);
	SetScenario(NewScenario);
}

void FEnhancedProjectileSimulationController::ResetSimulation()
{
	bPlaying = false;
	bHasBegunPlay = false;
	ElapsedTime = 0.0f;
	SourceAnimationTime = 0.0f;
	NextIntervalFireTime = 0.0f;
	SpawnedProjectileCount = 0;
	ManualProjectileTickCount = 0;
	WorldTickCount = 0;
	FrameCounter = 0;
	Trajectory.Reset();
	Frames.Reset();
	DestroyPreviewActors(false);
	SpawnPreviewActors();
	RecordFrame();
}

void FEnhancedProjectileSimulationController::ResetProjectileSimulation()
{
	CaptureCurrentPreviewLayoutToScenario();
	bPlaying = false;
	bHasBegunPlay = false;
	ElapsedTime = 0.0f;
	SourceAnimationTime = 0.0f;
	NextIntervalFireTime = 0.0f;
	SpawnedProjectileCount = 0;
	ManualProjectileTickCount = 0;
	WorldTickCount = 0;
	FrameCounter = 0;
	Trajectory.Reset();
	Frames.Reset();

	if (!SourceActor.IsValid())
	{
		ResetSimulation();
		return;
	}

	DeactivateAllProjectilesForPool();
	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	if (!ActiveScenario || ActiveScenario->Source.bFireImmediatelyOnReset)
	{
		FireProjectileNow();
	}
	RecordFrame();
}

void FEnhancedProjectileSimulationController::Play()
{
	if (Projectiles.IsEmpty() && !SourceActor.IsValid())
	{
		ResetSimulation();
	}

	if (SourceActor.IsValid() && GetLiveProjectileCount() == 0)
	{
		FireProjectileNow();
	}

	bPlaying = SourceActor.IsValid() || GetDebugProjectile() != nullptr;
}

void FEnhancedProjectileSimulationController::Pause()
{
	bPlaying = false;
}

void FEnhancedProjectileSimulationController::TogglePlay()
{
	if (bPlaying)
	{
		Pause();
	}
	else
	{
		Play();
	}
}

void FEnhancedProjectileSimulationController::Step()
{
	Tick(FixedTimeStep);
}

void FEnhancedProjectileSimulationController::Tick(float DeltaTime)
{
	const bool bShouldAdvance = bPlaying || FMath::IsNearlyEqual(DeltaTime, FixedTimeStep);
	if (!bShouldAdvance)
	{
		return;
	}

	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	const float StepDelta = bPlaying ? FMath::Min(DeltaTime, 0.05f) : FixedTimeStep;
	const float PreviousElapsedTime = ElapsedTime;
	const float NewElapsedTime = ElapsedTime + StepDelta;

	AdvanceSourceAnimation(StepDelta);
	AdvanceTarget(StepDelta);
	HandleTimedSpawns(PreviousElapsedTime, NewElapsedTime);

	Projectiles.RemoveAll([](const FEnhancedProjectilePreviewProjectile& PreviewProjectile)
	{
		return !PreviewProjectile.Actor.IsValid() || PreviewProjectile.Actor->IsActorBeingDestroyed();
	});

	TArray<TPair<TWeakObjectPtr<AEnhancedProjectileBase>, FVector>> LocationsBeforeTick;
	LocationsBeforeTick.Reserve(Projectiles.Num());
	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (!PreviewProjectile.bPooledInactive && PreviewProjectile.Actor.IsValid())
		{
			LocationsBeforeTick.Emplace(PreviewProjectile.Actor, PreviewProjectile.Actor->GetActorLocation());
		}
	}

	World->Tick(LEVELTICK_All, StepDelta);
	++WorldTickCount;

	int32 ManualTicksThisStep = 0;
	for (const TPair<TWeakObjectPtr<AEnhancedProjectileBase>, FVector>& LocationBeforeTick : LocationsBeforeTick)
	{
		if (!LocationBeforeTick.Key.IsValid())
		{
			continue;
		}

		AEnhancedProjectileBase* ProjectileActor = LocationBeforeTick.Key.Get();
		if (ProjectileActor->GetActorLocation().Equals(LocationBeforeTick.Value))
		{
			AdvanceProjectile(*ProjectileActor, StepDelta);
			++ManualTicksThisStep;
		}
	}
	ManualProjectileTickCount += ManualTicksThisStep;

	Projectiles.RemoveAll([](const FEnhancedProjectilePreviewProjectile& PreviewProjectile)
	{
		return !PreviewProjectile.Actor.IsValid() || PreviewProjectile.Actor->IsActorBeingDestroyed();
	});

	ElapsedTime = NewElapsedTime;

	for (FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (!PreviewProjectile.bPooledInactive && PreviewProjectile.Actor.IsValid())
		{
			AddTrajectoryPoint(PreviewProjectile);
		}
	}

	if (AEnhancedProjectileBase* DebugProjectile = GetDebugProjectile())
	{
		Trajectory.Add(DebugProjectile->GetActorLocation());
		RecordFrame();
	}
}

void FEnhancedProjectileSimulationController::NotifyEditableAssetChanged()
{
	ResetProjectileSimulation();
}

void FEnhancedProjectileSimulationController::FreezeCurrentTrajectories()
{
	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (PreviewProjectile.TrajectoryPoints.Num() < 2)
		{
			continue;
		}

		FEnhancedProjectileFrozenTrajectory& FrozenTrajectory = FrozenTrajectories.AddDefaulted_GetRef();
		FrozenTrajectory.bComparisonTrajectory = PreviewProjectile.bComparisonProjectile;
		FrozenTrajectory.Points = PreviewProjectile.TrajectoryPoints;
		FrozenTrajectory.Label = PreviewProjectile.bComparisonProjectile ? TEXT("Frozen B") : TEXT("Frozen A");
		if (const AEnhancedProjectileBase* ProjectileActor = PreviewProjectile.Actor.Get())
		{
			FrozenTrajectory.Label = FString::Printf(TEXT("%s: %s"), *FrozenTrajectory.Label, *ProjectileActor->GetName());
		}
	}
}

void FEnhancedProjectileSimulationController::ClearFrozenTrajectories()
{
	FrozenTrajectories.Reset();
}

void FEnhancedProjectileSimulationController::StartStateTreeTracing()
{
#if WITH_STATETREE_TRACE_DEBUGGER
	if (!bOwnsStateTreeTrace)
	{
		IStateTreeModule& StateTreeModule = IStateTreeModule::Get();
		StateTreeModule.StartTraces(StateTreeTraceId);
		bOwnsStateTreeTrace = StateTreeModule.IsTracing();
	}
#endif
}

void FEnhancedProjectileSimulationController::StopStateTreeTracing()
{
#if WITH_STATETREE_TRACE_DEBUGGER
	if (bOwnsStateTreeTrace && IStateTreeModule::IsAvailable())
	{
		IStateTreeModule::Get().StopTraces();
	}
#endif
	bOwnsStateTreeTrace = false;
	StateTreeTraceId = INDEX_NONE;
}

FText FEnhancedProjectileSimulationController::GetStatusText() const
{
	const FString DefinitionName = Definition.IsValid() ? Definition->GetName() : TEXT("None");
	const FString ComparisonDefinitionName = ComparisonDefinition.IsValid() ? ComparisonDefinition->GetName() : TEXT("None");
	const FString StateTreeName = StateTree.IsValid() ? StateTree->GetName() : TEXT("None");
	const FString ProjectileName = GetDebugProjectile() ? GetDebugProjectile()->GetName() : TEXT("None");
	FString Status = FString::Printf(
		TEXT("Definition: %s | Compare: %s | StateTree: %s | Debug Projectile: %s | Live: %d | Spawned: %d | Time: %.2fs | Frames: %d | WorldTicks: %d | ManualTicks: %d"),
		*DefinitionName,
		*ComparisonDefinitionName,
		*StateTreeName,
		*ProjectileName,
		GetLiveProjectileCount(),
		SpawnedProjectileCount,
		ElapsedTime,
		Frames.Num(),
		WorldTickCount,
		ManualProjectileTickCount);
	if (!ValidationText.IsEmpty())
	{
		Status += FString::Printf(TEXT(" | %s"), *ValidationText.ToString());
	}
	return FText::FromString(Status);
}

int32 FEnhancedProjectileSimulationController::GetLiveProjectileCount() const
{
	int32 Count = 0;
	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (!PreviewProjectile.bPooledInactive && PreviewProjectile.Actor.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

void FEnhancedProjectileSimulationController::GetPreviewWorldActors(TArray<TWeakObjectPtr<AActor>>& OutActors) const
{
	OutActors.Reset();

	AddUniqueValidActor(OutActors, SourceActor.Get());
	AddUniqueValidActor(OutActors, AttachedSourceActor.Get());
	AddUniqueValidActor(OutActors, TargetActor.Get());
	for (const TWeakObjectPtr<AActor>& ObstacleActor : ObstacleActors)
	{
		AddUniqueValidActor(OutActors, ObstacleActor.Get());
	}
	for (const TWeakObjectPtr<AActor>& CustomPlacedActor : CustomPlacedActors)
	{
		AddUniqueValidActor(OutActors, CustomPlacedActor.Get());
	}
	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (!PreviewProjectile.bPooledInactive)
		{
			AddUniqueValidActor(OutActors, PreviewProjectile.Actor.Get());
		}
	}

	if (UWorld* World = GetPreviewWorld())
	{
		for (TActorIterator<AEnhancedProjectileBase> ActorIt(World); ActorIt; ++ActorIt)
		{
			if (!IsPooledInactiveProjectileActor(*ActorIt))
			{
				AddUniqueValidActor(OutActors, *ActorIt);
			}
		}
	}
}

AEnhancedProjectileBase* FEnhancedProjectileSimulationController::GetDebugProjectile() const
{
	if (Projectile.IsValid() && !IsPooledInactiveProjectileActor(Projectile.Get()))
	{
		return Projectile.Get();
	}

	for (int32 Index = Projectiles.Num() - 1; Index >= 0; --Index)
	{
		if (!Projectiles[Index].bPooledInactive && Projectiles[Index].Actor.IsValid())
		{
			return Projectiles[Index].Actor.Get();
		}
	}
	return nullptr;
}

FTransform FEnhancedProjectileSimulationController::GetPreviewSourceTransform() const
{
	return ResolveSourceTransform();
}

bool FEnhancedProjectileSimulationController::IsPreviewSourceActor(const AActor* Actor) const
{
	return Actor && SourceActor.IsValid() && Actor == SourceActor.Get();
}

bool FEnhancedProjectileSimulationController::IsPreviewLauncherSourceActor(const AActor* Actor) const
{
	const UEnhancedProjectileSimulationScenario* ActiveScenario = GetScenario();
	return IsPreviewSourceActor(Actor)
		&& ActiveScenario
		&& ActiveScenario->Source.SourceType == EEnhancedProjectileSimulationSourceType::LauncherActor;
}

bool FEnhancedProjectileSimulationController::IsPreviewAttachedSourceActor(const AActor* Actor) const
{
	return Actor && AttachedSourceActor.IsValid() && Actor == AttachedSourceActor.Get();
}

bool FEnhancedProjectileSimulationController::IsPreviewTargetActor(const AActor* Actor) const
{
	return Actor && TargetActor.IsValid() && Actor == TargetActor.Get();
}

bool FEnhancedProjectileSimulationController::IsPreviewObstacleActor(const AActor* Actor) const
{
	return FindObstacleIndexForActor(Actor) != INDEX_NONE;
}

bool FEnhancedProjectileSimulationController::IsPreviewCustomPlacedActor(const AActor* Actor) const
{
	return FindCustomPlacedActorIndexForActor(Actor) != INDEX_NONE;
}

bool FEnhancedProjectileSimulationController::IsPreviewProjectileActor(const AActor* Actor) const
{
	if (!Actor || !Actor->IsA<AEnhancedProjectileBase>())
	{
		return false;
	}
	if (IsPooledInactiveProjectileActor(Actor))
	{
		return false;
	}

	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (!PreviewProjectile.bPooledInactive && PreviewProjectile.Actor.Get() == Actor)
		{
			return true;
		}
	}
	return Actor->Tags.Contains(PreviewProjectileTag);
}

bool FEnhancedProjectileSimulationController::CanEditPreviewActorTransform(const AActor* Actor) const
{
	return IsPreviewSourceActor(Actor)
		|| IsPreviewAttachedSourceActor(Actor)
		|| IsPreviewTargetActor(Actor)
		|| IsPreviewObstacleActor(Actor)
		|| IsPreviewCustomPlacedActor(Actor)
		|| IsPreviewProjectileActor(Actor);
}

bool FEnhancedProjectileSimulationController::CanDeletePreviewActor(const AActor* Actor) const
{
	return Actor
		&& Actor->GetWorld() == GetPreviewWorld()
		&& IsPreviewActor(Actor)
		&& !Actor->IsActorBeingDestroyed()
		&& !IsPooledInactiveProjectileActor(Actor);
}

void FEnhancedProjectileSimulationController::ApplyPreviewActorTransform(AActor* Actor, const FTransform& NewTransform)
{
	if (!Actor || !CanEditPreviewActorTransform(Actor))
	{
		return;
	}

	Actor->SetActorTransform(NewTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (USceneComponent* RootComponent = Actor->GetRootComponent())
	{
		RootComponent->UpdateComponentToWorld();
	}

	if (IsPreviewProjectileActor(Actor))
	{
		return;
	}

	if (UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario())
	{
		ActiveScenario->Modify();
		if (IsPreviewSourceActor(Actor))
		{
			ActiveScenario->Source.Transform = NewTransform;
			ActiveScenario->SpawnTransform = NewTransform;
			SpawnTransform = NewTransform;
		}
		else if (IsPreviewAttachedSourceActor(Actor))
		{
			if (USceneComponent* RootComponent = Actor->GetRootComponent())
			{
				ActiveScenario->Source.AttachedSource.RelativeTransform = RootComponent->GetRelativeTransform();
			}
		}
		else if (IsPreviewTargetActor(Actor))
		{
			if (ActiveScenario->Targets.IsEmpty())
			{
				ActiveScenario->Targets.AddDefaulted();
			}
			ActiveScenario->Targets[0].Transform = NewTransform;
			TargetTransform = NewTransform;
		}
		else if (const int32 ObstacleIndex = FindObstacleIndexForActor(Actor); ObstacleIndex != INDEX_NONE && ActiveScenario->Obstacles.IsValidIndex(ObstacleIndex))
		{
			ActiveScenario->Obstacles[ObstacleIndex].Transform = NewTransform;
		}
		CapturePlacedActorsToScenario(*ActiveScenario);
		ActiveScenario->MarkPackageDirty();
	}
}

bool FEnhancedProjectileSimulationController::DeletePreviewActor(AActor* Actor)
{
	UWorld* World = GetPreviewWorld();
	if (!World || !CanDeletePreviewActor(Actor))
	{
		return false;
	}

	bPlaying = false;
	const FString ActorLabel = GetPreviewActorLabel(*Actor);
	AEnhancedProjectileBase* ProjectileActor = Cast<AEnhancedProjectileBase>(Actor);

	ModifyPreviewActorForTransaction(Actor);
	if (ProjectileActor)
	{
		ProjectileActor->OnDestroyRequestOverride.Unbind();
	}
	const bool bDestroyed = World->DestroyActor(Actor, /*bNetForce=*/ false, /*bShouldModifyLevel=*/ true);
	if (!bDestroyed)
	{
		if (ProjectileActor)
		{
			ProjectileActor->OnDestroyRequestOverride.BindRaw(this, &FEnhancedProjectileSimulationController::HandlePreviewProjectileDestroyRequested);
		}
		return false;
	}

	if (Projectile.Get() == Actor)
	{
		Projectile.Reset();
	}

	SynchronizePreviewWorldActorTracking();
	ValidationText = FText::FromString(FString::Printf(TEXT("Deleted preview actor: %s. Press Ctrl+Z to undo."), *ActorLabel));
	return true;
}

void FEnhancedProjectileSimulationController::SynchronizePreviewWorldActorTracking()
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	TArray<FEnhancedProjectilePreviewProjectile> ExistingProjectiles = MoveTemp(Projectiles);

	SourceActor.Reset();
	AttachedSourceActor.Reset();
	TargetActor.Reset();
	SourceComponent.Reset();
	TargetComponent.Reset();
	TargetSocketProxyComponent.Reset();
	ObstacleActors.Reset();
	CustomPlacedActors.Reset();
	Projectiles.Reset();
	Projectile.Reset();

	TSet<AActor*> PreservedPooledProjectileActors;
	for (FEnhancedProjectilePreviewProjectile& ExistingProjectile : ExistingProjectiles)
	{
		if (ExistingProjectile.bPooledInactive && ExistingProjectile.Actor.IsValid() && !ExistingProjectile.Actor->IsActorBeingDestroyed())
		{
			PreservedPooledProjectileActors.Add(ExistingProjectile.Actor.Get());
			Projectiles.Add(MoveTemp(ExistingProjectile));
		}
	}

	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* Actor = *ActorIt;
		if (!IsPreviewActor(Actor) || Actor->IsActorBeingDestroyed())
		{
			continue;
		}

		MarkPreviewActorTransactional(Actor);

		if (Actor->Tags.Contains(PreviewSourceTag))
		{
			SourceActor = Actor;
		}
		else if (Actor->Tags.Contains(PreviewAttachedSourceTag))
		{
			AttachedSourceActor = Actor;
		}
		else if (Actor->Tags.Contains(PreviewTargetTag))
		{
			TargetActor = Actor;
		}
		else if (Actor->Tags.Contains(PreviewObstacleTag))
		{
			ObstacleActors.AddUnique(Actor);
		}
		else if (Actor->Tags.Contains(PreviewCustomPlacedActorTag))
		{
			CustomPlacedActors.AddUnique(Actor);
		}

		if (AEnhancedProjectileBase* ProjectileActor = Cast<AEnhancedProjectileBase>(Actor))
		{
			if (PreservedPooledProjectileActors.Contains(ProjectileActor))
			{
				continue;
			}

			const FEnhancedProjectilePreviewProjectile* ExistingProjectile = ExistingProjectiles.FindByPredicate(
				[ProjectileActor](const FEnhancedProjectilePreviewProjectile& Candidate)
				{
					return Candidate.Actor.Get() == ProjectileActor;
				});
			const bool bExistingPooledInactive = ExistingProjectile && ExistingProjectile->bPooledInactive;
			const bool bPooledInactive = bExistingPooledInactive || ProjectileActor->IsPooledInactive();
			if (bPooledInactive)
			{
				continue;
			}

			FEnhancedProjectilePreviewProjectile& PreviewProjectile = Projectiles.AddDefaulted_GetRef();
			if (ExistingProjectile)
			{
				PreviewProjectile = *ExistingProjectile;
			}
			PreviewProjectile.Actor = ProjectileActor;
			PreviewProjectile.bPooledInactive = false;
			ProjectileActor->OnDestroyRequestOverride.BindRaw(this, &FEnhancedProjectileSimulationController::HandlePreviewProjectileDestroyRequested);
			if (!PreviewProjectile.bComparisonProjectile && !Projectile.IsValid())
			{
				Projectile = ProjectileActor;
			}
		}
	}

	if (SourceActor.IsValid())
	{
		SourceComponent = SourceActor->GetRootComponent();
	}
	if (AttachedSourceActor.IsValid() && Scenario.IsValid() && Scenario->Source.AttachedSource.bUseAsProjectileSource)
	{
		SourceComponent = AttachedSourceActor->GetRootComponent();
	}
	if (TargetActor.IsValid())
	{
		TargetComponent = TargetActor->GetRootComponent();
		ResolveTargetComponentForHoming();
	}
}

void FEnhancedProjectileSimulationController::CaptureCurrentPreviewLayoutToScenario()
{
	if (!Scenario.IsValid())
	{
		return;
	}

	UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	ActiveScenario->Modify();

	if (SourceActor.IsValid())
	{
		ActiveScenario->Source.Transform = SourceActor->GetActorTransform();
		ActiveScenario->SpawnTransform = ActiveScenario->Source.Transform;
		SpawnTransform = ActiveScenario->Source.Transform;
	}

	if (AttachedSourceActor.IsValid())
	{
		if (const USceneComponent* RootComponent = AttachedSourceActor->GetRootComponent())
		{
			ActiveScenario->Source.AttachedSource.RelativeTransform = RootComponent->GetRelativeTransform();
		}
	}

	if (TargetActor.IsValid())
	{
		if (ActiveScenario->Targets.IsEmpty())
		{
			ActiveScenario->Targets.AddDefaulted();
		}
		ActiveScenario->Targets[0].Transform = TargetActor->GetActorTransform();
		TargetTransform = ActiveScenario->Targets[0].Transform;
	}

	for (int32 ActorIndex = 0; ActorIndex < ObstacleActors.Num(); ++ActorIndex)
	{
		const AActor* ObstacleActor = ObstacleActors[ActorIndex].Get();
		if (!ObstacleActor)
		{
			continue;
		}

		const int32 ScenarioIndex = FindObstacleIndexForActor(ObstacleActor);
		if (ActiveScenario->Obstacles.IsValidIndex(ScenarioIndex))
		{
			ActiveScenario->Obstacles[ScenarioIndex].Transform = ObstacleActor->GetActorTransform();
		}
	}

	ActiveScenario->Definition = Definition.Get();
	ActiveScenario->StateTreeOverride = StateTree.Get();
	ActiveScenario->ProjectileClass = ProjectileClass.IsValid() ? ProjectileClass.Get() : nullptr;
	CapturePlacedActorsToScenario(*ActiveScenario);
	ActiveScenario->MarkPackageDirty();
}

UEnhancedProjectileSimulationScenario* FEnhancedProjectileSimulationController::GetOrCreateEditableScenario()
{
	return EnsureEditableScenario();
}

AActor* FEnhancedProjectileSimulationController::AddWallObstacle()
{
	CaptureCurrentPreviewLayoutToScenario();
	UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario();
	if (!ActiveScenario)
	{
		return nullptr;
	}

	const FTransform SourceTransform = SourceActor.IsValid() ? SourceActor->GetActorTransform() : ActiveScenario->Source.Transform;
	FEnhancedProjectileSimulationObstacleScenario& Obstacle = ActiveScenario->Obstacles.AddDefaulted_GetRef();
	Obstacle.Transform = FTransform(
		SourceTransform.GetRotation(),
		SourceTransform.GetLocation() + SourceTransform.GetUnitAxis(EAxis::X) * 1000.0 + FVector(0.0, 0.0, 120.0),
		FVector::OneVector);
	Obstacle.Extent = FVector(60.0, 450.0, 180.0);
	Obstacle.CollisionChannel = ECC_WorldStatic;
	ActiveScenario->MarkPackageDirty();

	ResetSimulation();
	CaptureCurrentPreviewLayoutToScenario();
	return ObstacleActors.Num() > 0 ? ObstacleActors.Last().Get() : nullptr;
}

void FEnhancedProjectileSimulationController::SetSourceType(EEnhancedProjectileSimulationSourceType NewType)
{
	CaptureCurrentPreviewLayoutToScenario();
	UEnhancedProjectileSimulationScenario* ActiveScenario = EnsureEditableScenario();
	if (!ActiveScenario)
	{
		return;
	}

	ActiveScenario->Modify();
	if (ActiveScenario->Source.Transform.Equals(FTransform::Identity) && !ActiveScenario->SpawnTransform.Equals(FTransform::Identity))
	{
		ActiveScenario->Source.Transform = ActiveScenario->SpawnTransform;
	}
	ActiveScenario->Source.SourceType = NewType;

	if (NewType == EEnhancedProjectileSimulationSourceType::LauncherActor)
	{
		UClass* ExistingSourceClass = ActiveScenario->Source.Actor.ActorClass.Get();
		if (!ExistingSourceClass || ExistingSourceClass->IsChildOf(ACharacter::StaticClass()))
		{
			ActiveScenario->Source.Actor.ActorClass = AActor::StaticClass();
		}
		ActiveScenario->Source.bAimAtTarget = false;
		ActiveScenario->Source.ProjectileSourceSocket = NAME_None;
		ActiveScenario->Source.AttachedSource.bUseAsProjectileSource = false;
		ActiveScenario->Source.LauncherBarrelLength = FMath::Max(ActiveScenario->Source.LauncherBarrelLength, 120.0f);
		ActiveScenario->Source.LauncherMuzzleRadius = FMath::Max(ActiveScenario->Source.LauncherMuzzleRadius, 22.0f);
		ActiveScenario->Source.LauncherDirectionPreviewLength = FMath::Max(ActiveScenario->Source.LauncherDirectionPreviewLength, 900.0f);
	}
	else
	{
		UClass* ExistingSourceClass = ActiveScenario->Source.Actor.ActorClass.Get();
		if (!ExistingSourceClass || !ExistingSourceClass->IsChildOf(ACharacter::StaticClass()))
		{
			ActiveScenario->Source.Actor.ActorClass = ACharacter::StaticClass();
		}
		ActiveScenario->Source.bAimAtTarget = false;
		if (ActiveScenario->Source.ProjectileSourceSocket == NAME_None)
		{
			ActiveScenario->Source.ProjectileSourceSocket = TEXT("Muzzle");
		}
	}

	ActiveScenario->SpawnTransform = ActiveScenario->Source.Transform;
	ActiveScenario->MarkPackageDirty();
	ValidationText = FText::FromString(FString::Printf(TEXT("Source type: %s"), *GetSourceTypeDisplayName(NewType)));
	ResetSimulation();
	CaptureCurrentPreviewLayoutToScenario();
}

FText FEnhancedProjectileSimulationController::GetSourceSummaryText() const
{
	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	if (!ActiveScenario)
	{
		return FText::FromString(TEXT("Source: default Launcher Actor. Select a source type to create an editable scenario."));
	}

	const FEnhancedProjectileSimulationSourceScenario& Source = ActiveScenario->Source;
	const FString AimMode = Source.bAimAtTarget ? TEXT("aim at target") : TEXT("use viewport rotation");
	const FString SocketName = Source.ProjectileSourceSocket != NAME_None ? Source.ProjectileSourceSocket.ToString() : TEXT("no socket");
	const FString Attached = Source.AttachedSource.bUseAsProjectileSource ? TEXT(", attached weapon source enabled") : TEXT("");
	return FText::FromString(FString::Printf(
		TEXT("Source: %s, %s, %s%s."),
		*GetSourceTypeDisplayName(Source.SourceType),
		*AimMode,
		*SocketName,
		*Attached));
}

void FEnhancedProjectileSimulationController::DestroyAllProjectilesInPreviewWorld()
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	TSet<AActor*> DestroyedActors;
	for (FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (AEnhancedProjectileBase* ProjectileActor = PreviewProjectile.Actor.Get())
		{
			DestroyedActors.Add(ProjectileActor);
			ProjectileActor->OnDestroyRequestOverride.Unbind();
			World->DestroyActor(ProjectileActor);
		}
	}

	for (TActorIterator<AEnhancedProjectileBase> ActorIt(World); ActorIt; ++ActorIt)
	{
		AEnhancedProjectileBase* ProjectileActor = *ActorIt;
		if (ProjectileActor && !DestroyedActors.Contains(ProjectileActor))
		{
			ProjectileActor->OnDestroyRequestOverride.Unbind();
			World->DestroyActor(ProjectileActor);
		}
	}

	Projectiles.Reset();
	Projectile.Reset();
	Trajectory.Reset();
	bPlaying = false;
	ValidationText = FText::FromString(TEXT("Cleared all EnhancedProjectile actors in the preview world."));
}

UEnhancedProjectileSimulationScenario* FEnhancedProjectileSimulationController::EnsureEditableScenario()
{
	if (Scenario.IsValid())
	{
		return Scenario.Get();
	}

	UEnhancedProjectileSimulationScenario* NewScenario = NewObject<UEnhancedProjectileSimulationScenario>(GetTransientPackage(), NAME_None, RF_Transient);
	NewScenario->Definition = Definition.Get();
	NewScenario->StateTreeOverride = StateTree.Get();
	NewScenario->ProjectileClass = ProjectileClass.IsValid() ? ProjectileClass.Get() : nullptr;
	NewScenario->Source.Transform = SpawnTransform;
	NewScenario->Source.bFireImmediatelyOnReset = true;

	FEnhancedProjectileSimulationTargetScenario& Target = NewScenario->Targets.AddDefaulted_GetRef();
	Target.Transform = TargetTransform;
	Target.CollisionRadius = TargetCollisionRadius;

	TransientPresetScenario.Reset(NewScenario);
	Scenario = NewScenario;
	return NewScenario;
}

int32 FEnhancedProjectileSimulationController::FindObstacleIndexForActor(const AActor* Actor) const
{
	if (!Actor)
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < ObstacleActors.Num(); ++Index)
	{
		if (ObstacleActors[Index].Get() == Actor)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

int32 FEnhancedProjectileSimulationController::FindCustomPlacedActorIndexForActor(const AActor* Actor) const
{
	if (!Actor)
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < CustomPlacedActors.Num(); ++Index)
	{
		if (CustomPlacedActors[Index].Get() == Actor)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void FEnhancedProjectileSimulationController::ApplyPlacedActorsToScenario(UEnhancedProjectileSimulationScenario& ActiveScenario)
{
	if (ActiveScenario.PlacedActors.IsEmpty())
	{
		return;
	}

	for (const FEnhancedProjectileSimulationPlacedActorScenario& PlacedActor : ActiveScenario.PlacedActors)
	{
		switch (PlacedActor.Role)
		{
		case EEnhancedProjectileSimulationPlacedActorRole::Source:
			ActiveScenario.Source.Transform = PlacedActor.Transform;
			ActiveScenario.SpawnTransform = PlacedActor.Transform;
			if (PlacedActor.Actor.ActorClass || PlacedActor.Actor.StaticMesh || PlacedActor.Actor.SkeletalMesh)
			{
				ActiveScenario.Source.Actor = PlacedActor.Actor;
			}
			break;

		case EEnhancedProjectileSimulationPlacedActorRole::AttachedSource:
			ActiveScenario.Source.AttachedSource.RelativeTransform = PlacedActor.RelativeTransform;
			if (PlacedActor.Actor.ActorClass || PlacedActor.Actor.StaticMesh || PlacedActor.Actor.SkeletalMesh)
			{
				ActiveScenario.Source.AttachedSource.Actor = PlacedActor.Actor;
			}
			break;

		case EEnhancedProjectileSimulationPlacedActorRole::Target:
			{
				const int32 TargetIndex = FMath::Max(PlacedActor.RoleIndex, 0);
				while (ActiveScenario.Targets.Num() <= TargetIndex)
				{
					ActiveScenario.Targets.AddDefaulted();
				}
				FEnhancedProjectileSimulationTargetScenario& Target = ActiveScenario.Targets[TargetIndex];
				Target.Transform = PlacedActor.Transform;
				Target.CollisionRadius = PlacedActor.SphereRadius;
				if (PlacedActor.Actor.ActorClass || PlacedActor.Actor.StaticMesh || PlacedActor.Actor.SkeletalMesh)
				{
					Target.Actor = PlacedActor.Actor;
				}
			}
			break;

		case EEnhancedProjectileSimulationPlacedActorRole::Obstacle:
			{
				const int32 ObstacleIndex = FMath::Max(PlacedActor.RoleIndex, 0);
				while (ActiveScenario.Obstacles.Num() <= ObstacleIndex)
				{
					ActiveScenario.Obstacles.AddDefaulted();
				}
				FEnhancedProjectileSimulationObstacleScenario& Obstacle = ActiveScenario.Obstacles[ObstacleIndex];
				Obstacle.Transform = PlacedActor.Transform;
				Obstacle.Extent = PlacedActor.BoxExtent;
				Obstacle.CollisionChannel = PlacedActor.CollisionChannel;
			}
			break;

		case EEnhancedProjectileSimulationPlacedActorRole::Custom:
		default:
			break;
		}
	}
}

void FEnhancedProjectileSimulationController::CapturePlacedActorsToScenario(UEnhancedProjectileSimulationScenario& ActiveScenario) const
{
	ActiveScenario.PlacedActors.Reset();

	TSet<const AActor*> KnownActors;
	if (const AActor* Source = SourceActor.Get())
	{
		FEnhancedProjectileSimulationPlacedActorScenario Record = MakePlacedActorRecord(
			*Source,
			EEnhancedProjectileSimulationPlacedActorRole::Source,
			0,
			TEXT("Source"));
		Record.Actor = ActiveScenario.Source.Actor;
		if (!Record.Actor.ActorClass)
		{
			Record.Actor.ActorClass = Source->GetClass();
		}
		ActiveScenario.PlacedActors.Add(Record);
		KnownActors.Add(Source);
	}

	if (const AActor* AttachedSource = AttachedSourceActor.Get())
	{
		FEnhancedProjectileSimulationPlacedActorScenario Record = MakePlacedActorRecord(
			*AttachedSource,
			EEnhancedProjectileSimulationPlacedActorRole::AttachedSource,
			0,
			TEXT("AttachedSource"));
		Record.Actor = ActiveScenario.Source.AttachedSource.Actor;
		if (!Record.Actor.ActorClass)
		{
			Record.Actor.ActorClass = AttachedSource->GetClass();
		}
		if (const USceneComponent* RootComponent = AttachedSource->GetRootComponent())
		{
			Record.RelativeTransform = RootComponent->GetRelativeTransform();
		}
		ActiveScenario.PlacedActors.Add(Record);
		KnownActors.Add(AttachedSource);
	}

	if (const AActor* Target = TargetActor.Get())
	{
		FEnhancedProjectileSimulationPlacedActorScenario Record = MakePlacedActorRecord(
			*Target,
			EEnhancedProjectileSimulationPlacedActorRole::Target,
			0,
			TEXT("Target"));
		if (ActiveScenario.Targets.Num() > 0)
		{
			Record.Actor = ActiveScenario.Targets[0].Actor;
			Record.SphereRadius = ActiveScenario.Targets[0].CollisionRadius;
		}
		if (!Record.Actor.ActorClass)
		{
			Record.Actor.ActorClass = Target->GetClass();
		}
		ActiveScenario.PlacedActors.Add(Record);
		KnownActors.Add(Target);
	}

	for (int32 Index = 0; Index < ObstacleActors.Num(); ++Index)
	{
		const AActor* ObstacleActor = ObstacleActors[Index].Get();
		if (!ObstacleActor)
		{
			continue;
		}

		const int32 ScenarioIndex = FindObstacleIndexForActor(ObstacleActor);
		FEnhancedProjectileSimulationPlacedActorScenario Record = MakePlacedActorRecord(
			*ObstacleActor,
			EEnhancedProjectileSimulationPlacedActorRole::Obstacle,
			ScenarioIndex,
			*FString::Printf(TEXT("Obstacle_%d"), ScenarioIndex));
		if (ActiveScenario.Obstacles.IsValidIndex(ScenarioIndex))
		{
			Record.BoxExtent = ActiveScenario.Obstacles[ScenarioIndex].Extent;
			Record.CollisionChannel = ActiveScenario.Obstacles[ScenarioIndex].CollisionChannel;
		}
		ActiveScenario.PlacedActors.Add(Record);
		KnownActors.Add(ObstacleActor);
	}

	if (UWorld* World = GetPreviewWorld())
	{
		for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
		{
			AActor* Actor = *ActorIt;
			if (!Actor || Actor->IsActorBeingDestroyed() || KnownActors.Contains(Actor) || Actor->IsA<AEnhancedProjectileBase>())
			{
				continue;
			}
			if (!Actor->Tags.Contains(PreviewActorTag))
			{
				continue;
			}

			FEnhancedProjectileSimulationPlacedActorScenario Record = MakePlacedActorRecord(
				*Actor,
				EEnhancedProjectileSimulationPlacedActorRole::Custom,
				ActiveScenario.PlacedActors.Num(),
				*Actor->GetFName().ToString());
			ActiveScenario.PlacedActors.Add(Record);
		}
	}
}

void FEnhancedProjectileSimulationController::SpawnPreviewActors()
{
	SpawnSourceActor();
	SpawnTargetActor();
	SpawnObstacles();
	SpawnCustomPlacedActors();

	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	if (!ActiveScenario || ActiveScenario->Source.bFireImmediatelyOnReset)
	{
		FireProjectileNow();
	}
}

void FEnhancedProjectileSimulationController::SpawnSourceActor()
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	const FEnhancedProjectileSimulationSourceScenario* SourceScenario = ActiveScenario ? &ActiveScenario->Source : nullptr;
	const FEnhancedProjectileSimulationMeshScenario* MeshScenario = SourceScenario ? &SourceScenario->Actor : nullptr;
	const bool bCharacterSource = SourceScenario && SourceScenario->SourceType == EEnhancedProjectileSimulationSourceType::Character;

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	UClass* SourceClass = MeshScenario && MeshScenario->ActorClass ? MeshScenario->ActorClass.Get() : (bCharacterSource ? ACharacter::StaticClass() : AActor::StaticClass());
	const FTransform SourceTransform = SourceScenario ? SourceScenario->Transform : SpawnTransform;
	SourceActor = World->SpawnActor<AActor>(SourceClass, SourceTransform, SpawnParams);
	if (!SourceActor.IsValid())
	{
		return;
	}
	AddPreviewActorTag(SourceActor.Get(), PreviewSourceTag);
#if WITH_EDITOR
	SourceActor->SetActorLabel(bCharacterSource ? TEXT("Projectile Source Character") : TEXT("Projectile Launcher Actor"));
#endif

	SourceComponent = ConfigurePreviewActorVisuals(*SourceActor.Get(), MeshScenario ? *MeshScenario : FEnhancedProjectileSimulationMeshScenario(), TEXT("SourceVisual"));
	if (!SourceComponent.IsValid())
	{
		SourceComponent = SourceActor->GetRootComponent();
	}
	const bool bDefaultLauncherVisual =
		!bCharacterSource &&
		SourceScenario &&
		SourceScenario->SourceType == EEnhancedProjectileSimulationSourceType::LauncherActor &&
		SourceClass == AActor::StaticClass() &&
		(!MeshScenario || (!MeshScenario->StaticMesh && !MeshScenario->SkeletalMesh));
	if (bDefaultLauncherVisual)
	{
		if (USceneComponent* SourceRoot = SourceActor->GetRootComponent())
		{
			AddDefaultLauncherBodyVisual(*SourceActor.Get(), *SourceRoot);
		}
	}

	if (USkeletalMeshComponent* SkeletalMeshComponent = FindSourceSkeletalMesh())
	{
		if (SourceScenario && SourceScenario->Animation)
		{
			SkeletalMeshComponent->PlayAnimation(SourceScenario->Animation, SourceScenario->bLoopAnimation);
		}
	}

	if (SourceScenario && SourceScenario->AttachedSource.bUseAsProjectileSource)
	{
		const FEnhancedProjectileSimulationAttachedSourceScenario& AttachedScenario = SourceScenario->AttachedSource;
		if (AttachedScenario.Actor.ActorClass || AttachedScenario.Actor.StaticMesh || AttachedScenario.Actor.SkeletalMesh)
		{
			UClass* AttachedClass = AttachedScenario.Actor.ActorClass ? AttachedScenario.Actor.ActorClass.Get() : AActor::StaticClass();
			AttachedSourceActor = World->SpawnActor<AActor>(AttachedClass, SourceTransform, SpawnParams);
			if (AttachedSourceActor.IsValid())
			{
				AddPreviewActorTag(AttachedSourceActor.Get(), PreviewAttachedSourceTag);
#if WITH_EDITOR
				AttachedSourceActor->SetActorLabel(TEXT("Projectile Attached Weapon Source"));
#endif
				USceneComponent* AttachedRoot = ConfigurePreviewActorVisuals(*AttachedSourceActor.Get(), AttachedScenario.Actor, TEXT("AttachedSourceVisual"));
				USceneComponent* AttachParent = SourceComponent.Get();
				if (AttachParent && AttachedRoot)
				{
					AttachedRoot->AttachToComponent(AttachParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, AttachedScenario.AttachToSourceSocket);
					AttachedRoot->SetRelativeTransform(AttachedScenario.RelativeTransform);
					AttachedRoot->UpdateComponentToWorld();
					SourceComponent = AttachedRoot;
				}
			}
		}
	}

	MarkPreviewActorTransactional(SourceActor.Get());
	MarkPreviewActorTransactional(AttachedSourceActor.Get());
}

void FEnhancedProjectileSimulationController::SpawnTargetActor()
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	const FEnhancedProjectileSimulationTargetScenario* TargetScenario = ActiveScenario && ActiveScenario->Targets.Num() > 0 ? &ActiveScenario->Targets[0] : nullptr;

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	UClass* TargetClass = TargetScenario && TargetScenario->Actor.ActorClass ? TargetScenario->Actor.ActorClass.Get() : AActor::StaticClass();
	TargetActor = World->SpawnActor<AActor>(TargetClass, TargetScenario ? TargetScenario->Transform : TargetTransform, SpawnParams);
	if (!TargetActor.IsValid())
	{
		return;
	}
	AddPreviewActorTag(TargetActor.Get(), PreviewTargetTag);

	TargetComponent = TargetScenario ? ConfigurePreviewActorVisuals(*TargetActor.Get(), TargetScenario->Actor, TEXT("TargetVisual")) : nullptr;
	if (!TargetComponent.IsValid())
	{
		USphereComponent* TargetCollision = NewObject<USphereComponent>(TargetActor.Get(), TEXT("TargetCollision"));
		TargetActor->SetRootComponent(TargetCollision);
		TargetCollision->SetSphereRadius(TargetScenario ? TargetScenario->CollisionRadius : TargetCollisionRadius);
		TargetCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		TargetCollision->SetCollisionObjectType(ECC_WorldDynamic);
		TargetCollision->SetCollisionResponseToAllChannels(ECR_Block);
		TargetCollision->RegisterComponent();
		TargetComponent = TargetCollision;
	}

	ResolveTargetComponentForHoming();
	MarkPreviewActorTransactional(TargetActor.Get());
}

void FEnhancedProjectileSimulationController::SpawnObstacles()
{
	UWorld* World = GetPreviewWorld();
	if (!World || !Scenario.IsValid())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;

	for (int32 ObstacleIndex = 0; ObstacleIndex < Scenario->Obstacles.Num(); ++ObstacleIndex)
	{
		const FEnhancedProjectileSimulationObstacleScenario& ObstacleScenario = Scenario->Obstacles[ObstacleIndex];
		AActor* ObstacleActor = World->SpawnActor<AActor>(AActor::StaticClass(), ObstacleScenario.Transform, SpawnParams);
		if (!ObstacleActor)
		{
			continue;
		}
		AddPreviewActorTag(ObstacleActor, PreviewObstacleTag);
#if WITH_EDITOR
		ObstacleActor->SetActorLabel(TEXT("Projectile Preview Wall"));
#endif

		if (UStaticMesh* CubeMesh = LoadPreviewCubeMesh())
		{
			UStaticMeshComponent* WallVisual = NewObject<UStaticMeshComponent>(ObstacleActor, TEXT("ObstacleWallVisual"));
			ObstacleActor->SetRootComponent(WallVisual);
			WallVisual->SetStaticMesh(CubeMesh);
			WallVisual->SetRelativeScale3D(FVector(
				FMath::Max(ObstacleScenario.Extent.X / 50.0, 0.01),
				FMath::Max(ObstacleScenario.Extent.Y / 50.0, 0.01),
				FMath::Max(ObstacleScenario.Extent.Z / 50.0, 0.01)));
			WallVisual->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			WallVisual->SetCollisionObjectType(ObstacleScenario.CollisionChannel);
			WallVisual->SetCollisionResponseToAllChannels(ECR_Block);
			WallVisual->RegisterComponent();
		}
		else
		{
			UBoxComponent* ObstacleCollision = NewObject<UBoxComponent>(ObstacleActor, TEXT("ObstacleCollision"));
			ObstacleActor->SetRootComponent(ObstacleCollision);
			ObstacleCollision->SetBoxExtent(ObstacleScenario.Extent);
			ObstacleCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			ObstacleCollision->SetCollisionObjectType(ObstacleScenario.CollisionChannel);
			ObstacleCollision->SetCollisionResponseToAllChannels(ECR_Block);
			ObstacleCollision->RegisterComponent();
		}
		ObstacleActors.Add(ObstacleActor);
		MarkPreviewActorTransactional(ObstacleActor);
	}
}

void FEnhancedProjectileSimulationController::SpawnCustomPlacedActors()
{
	UWorld* World = GetPreviewWorld();
	if (!World || !Scenario.IsValid())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;

	for (const FEnhancedProjectileSimulationPlacedActorScenario& PlacedActor : Scenario->PlacedActors)
	{
		if (PlacedActor.Role != EEnhancedProjectileSimulationPlacedActorRole::Custom)
		{
			continue;
		}

		UClass* ActorClass = PlacedActor.Actor.ActorClass ? PlacedActor.Actor.ActorClass.Get() : AActor::StaticClass();
		AActor* CustomActor = World->SpawnActor<AActor>(ActorClass, PlacedActor.Transform, SpawnParams);
		if (!CustomActor)
		{
			continue;
		}
		AddPreviewActorTag(CustomActor, PreviewCustomPlacedActorTag);
#if WITH_EDITOR
		if (!PlacedActor.ActorLabel.IsEmpty())
		{
			CustomActor->SetActorLabel(PlacedActor.ActorLabel);
		}
#endif

		USceneComponent* VisualRoot = ConfigurePreviewActorVisuals(*CustomActor, PlacedActor.Actor, TEXT("PlacedActorVisual"));
		if (!VisualRoot)
		{
			if (PlacedActor.bCollisionEnabled)
			{
				UBoxComponent* BoxComponent = NewObject<UBoxComponent>(CustomActor, TEXT("PlacedActorCollision"));
				CustomActor->SetRootComponent(BoxComponent);
				BoxComponent->SetBoxExtent(PlacedActor.BoxExtent);
				BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				BoxComponent->SetCollisionObjectType(PlacedActor.CollisionChannel);
				BoxComponent->SetCollisionResponseToAllChannels(ECR_Block);
				BoxComponent->RegisterComponent();
			}
			else
			{
				USceneComponent* SceneRoot = NewObject<USceneComponent>(CustomActor, TEXT("PlacedActorRoot"));
				CustomActor->SetRootComponent(SceneRoot);
				SceneRoot->RegisterComponent();
			}
		}
		CustomActor->SetActorTransform(PlacedActor.Transform, false, nullptr, ETeleportType::TeleportPhysics);
		CustomPlacedActors.Add(CustomActor);
		MarkPreviewActorTransactional(CustomActor);
	}
}

AEnhancedProjectileBase* FEnhancedProjectileSimulationController::SpawnProjectileFromSource(const UEnhancedProjectileDefinition* DefinitionToUse, UStateTree* StateTreeToUse, bool bComparisonProjectile)
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return nullptr;
	}

	UClass* ClassToSpawn = ProjectileClass.IsValid() ? ProjectileClass.Get() : AEnhancedProjectileBase::StaticClass();
	if (!ClassToSpawn->IsChildOf(AEnhancedProjectileBase::StaticClass()))
	{
		ClassToSpawn = AEnhancedProjectileBase::StaticClass();
	}

	FTransform ProjectileTransform = ResolveSourceTransform();
	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	if (ActiveScenario && ActiveScenario->Source.bAimAtTarget)
	{
		ProjectileTransform.SetRotation(MakeAimRotation(ProjectileTransform, ResolveTargetLocation()));
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	SpawnParams.Owner = SourceActor.Get();
	SpawnParams.Instigator = SourceActor.IsValid() ? Cast<APawn>(SourceActor.Get()) : nullptr;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Projectiles.RemoveAll([](const FEnhancedProjectilePreviewProjectile& PreviewProjectile)
	{
		return !PreviewProjectile.Actor.IsValid() || PreviewProjectile.Actor->IsActorBeingDestroyed();
	});

	int32 SameClassCount = 0;
	int32 InactiveReusableProjectileIndex = INDEX_NONE;
	int32 OldestReusableProjectileIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Projectiles.Num(); ++Index)
	{
		AEnhancedProjectileBase* ExistingProjectile = Projectiles[Index].Actor.Get();
		if (ExistingProjectile && ExistingProjectile->GetClass() == ClassToSpawn)
		{
			if (OldestReusableProjectileIndex == INDEX_NONE)
			{
				OldestReusableProjectileIndex = Index;
			}
			if (Projectiles[Index].bPooledInactive && InactiveReusableProjectileIndex == INDEX_NONE)
			{
				InactiveReusableProjectileIndex = Index;
			}

			++SameClassCount;
		}
	}

	FEnhancedProjectilePreviewProjectile* PreviewProjectile = nullptr;
	AEnhancedProjectileBase* SpawnedProjectile = nullptr;
	const int32 ReusableProjectileIndex = InactiveReusableProjectileIndex != INDEX_NONE
		? InactiveReusableProjectileIndex
		: (SameClassCount >= MaxPreviewProjectilesPerClass ? OldestReusableProjectileIndex : INDEX_NONE);
	const bool bReuseProjectile = Projectiles.IsValidIndex(ReusableProjectileIndex);
	if (bReuseProjectile)
	{
		PreviewProjectile = &Projectiles[ReusableProjectileIndex];
		SpawnedProjectile = PreviewProjectile->Actor.Get();
		if (SpawnedProjectile)
		{
			SpawnedProjectile->SetActorTransform(ProjectileTransform, false, nullptr, ETeleportType::TeleportPhysics);
			if (USceneComponent* RootComponent = SpawnedProjectile->GetRootComponent())
			{
				RootComponent->UpdateComponentToWorld();
			}
			SpawnedProjectile->ResetForReuse();
			SpawnedProjectile->SetActorHiddenInGame(false);
			SpawnedProjectile->SetActorEnableCollision(true);
			SpawnedProjectile->SetActorTickEnabled(true);
			PreviewProjectile->Trajectory.Reset();
			PreviewProjectile->TrajectoryPoints.Reset();
			PreviewProjectile->bPooledInactive = false;
		}
	}

	if (!SpawnedProjectile)
	{
		SpawnedProjectile = World->SpawnActorDeferred<AEnhancedProjectileBase>(
			ClassToSpawn,
			ProjectileTransform,
			SpawnParams.Owner,
			SpawnParams.Instigator,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	}
	if (!SpawnedProjectile)
	{
		ValidationText = FText::FromString(TEXT("Projectile spawn failed."));
		return nullptr;
	}
	AddPreviewActorTag(SpawnedProjectile, PreviewProjectileTag);
	SpawnedProjectile->OnDestroyRequestOverride.BindRaw(this, &FEnhancedProjectileSimulationController::HandlePreviewProjectileDestroyRequested);

	if (DefinitionToUse)
	{
		SpawnedProjectile->ProjectileDefinition = DefinitionToUse;
	}
	SpawnedProjectile->StateTreeAsset = StateTreeToUse ? StateTreeToUse : (DefinitionToUse ? DefinitionToUse->StateTreeAsset.Get() : nullptr);

	const FName SourceSocketName = ActiveScenario
		? (ActiveScenario->Source.AttachedSource.bUseAsProjectileSource && ActiveScenario->Source.AttachedSource.ProjectileSourceSocket != NAME_None
			? ActiveScenario->Source.AttachedSource.ProjectileSourceSocket
			: ActiveScenario->Source.ProjectileSourceSocket)
		: NAME_None;
	SpawnedProjectile->SetProjectileSource(SourceActor.Get(), SourceComponent.Get(), SourceSocketName);

	USceneComponent* HomingComponent = ResolveTargetComponentForHoming();
	if (TargetActor.IsValid())
	{
		SpawnedProjectile->SetCurrentTarget(TargetActor.Get(), HomingComponent ? HomingComponent : TargetActor->GetRootComponent());
	}

	if (!bReuseProjectile)
	{
		SpawnedProjectile->FinishSpawning(ProjectileTransform);
	}

	if (!SpawnedProjectile->HasActorBegunPlay())
	{
		SpawnedProjectile->DispatchBeginPlay();
	}

	if (DefinitionToUse)
	{
		SpawnedProjectile->ApplyDefinition(DefinitionToUse);
	}
	SpawnedProjectile->StateTreeAsset = StateTreeToUse ? StateTreeToUse : (DefinitionToUse ? DefinitionToUse->StateTreeAsset.Get() : nullptr);
	if (UEnhancedProjectileStateTreeComponent* StateTreeComponent = SpawnedProjectile->GetStateTreeComponent())
	{
		StateTreeComponent->SetProjectileStateTree(SpawnedProjectile->StateTreeAsset);
	}

	if (UEnhancedProjectileMovementComponent* MovementComponent = SpawnedProjectile->GetProjectileMovementComponent())
	{
		MovementComponent->Activate(true);
		if (MovementComponent->UpdatedComponent == nullptr)
		{
			MovementComponent->SetUpdatedComponent(SpawnedProjectile->GetRootComponent());
		}
		if (MovementComponent->Velocity.IsNearlyZero() && MovementComponent->InitialSpeed > UE_KINDA_SMALL_NUMBER)
		{
			MovementComponent->RequestVelocityOverride(SpawnedProjectile->GetActorForwardVector() * MovementComponent->InitialSpeed);
		}
		MovementComponent->SetSimulationEnabled(true);
		MovementComponent->SetComponentTickEnabled(true);
	}

	if (!PreviewProjectile)
	{
		PreviewProjectile = &Projectiles.AddDefaulted_GetRef();
	}
	PreviewProjectile->Actor = SpawnedProjectile;
	PreviewProjectile->bComparisonProjectile = bComparisonProjectile;
	PreviewProjectile->bPooledInactive = false;
	AddTrajectoryPoint(*PreviewProjectile);
	IgnoreProjectileCollisionPairs(*SpawnedProjectile);
	if (!bComparisonProjectile)
	{
		Projectile = SpawnedProjectile;
		Trajectory.Add(SpawnedProjectile->GetActorLocation());
	}
	MarkPreviewActorTransactional(SpawnedProjectile);
	++SpawnedProjectileCount;
	return SpawnedProjectile;
}

void FEnhancedProjectileSimulationController::AddTrajectoryPoint(FEnhancedProjectilePreviewProjectile& PreviewProjectile) const
{
	AEnhancedProjectileBase* ProjectileActor = PreviewProjectile.Actor.Get();
	if (!ProjectileActor)
	{
		return;
	}

	const FEnhancedProjectileDebugSnapshot Snapshot = ProjectileActor->GetDebugSnapshot();
	PreviewProjectile.Trajectory.Add(Snapshot.Transform.GetLocation());

	FEnhancedProjectileTrajectoryPoint& Point = PreviewProjectile.TrajectoryPoints.AddDefaulted_GetRef();
	Point.Location = Snapshot.Transform.GetLocation();
	Point.TimeSeconds = ElapsedTime;
	Point.bIsArmed = Snapshot.bIsArmed;
	Point.bHasImpacted = Snapshot.bHasImpacted;
}

void FEnhancedProjectileSimulationController::IgnoreProjectileCollisionPairs(AEnhancedProjectileBase& NewProjectile)
{
	UPrimitiveComponent* NewPrimitive = Cast<UPrimitiveComponent>(NewProjectile.GetRootComponent());
	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		AEnhancedProjectileBase* OtherProjectile = PreviewProjectile.Actor.Get();
		if (!OtherProjectile || OtherProjectile == &NewProjectile)
		{
			continue;
		}

		if (NewPrimitive)
		{
			NewPrimitive->IgnoreActorWhenMoving(OtherProjectile, true);
		}
		if (UPrimitiveComponent* OtherPrimitive = Cast<UPrimitiveComponent>(OtherProjectile->GetRootComponent()))
		{
			OtherPrimitive->IgnoreActorWhenMoving(&NewProjectile, true);
		}
	}
}

void FEnhancedProjectileSimulationController::DestroyPreviewActors(bool bDestroyProjectiles)
{
	UWorld* World = GetPreviewWorld();
	if (!World)
	{
		return;
	}

	for (FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (AEnhancedProjectileBase* ProjectileActor = PreviewProjectile.Actor.Get())
		{
			if (bDestroyProjectiles)
			{
				ProjectileActor->OnDestroyRequestOverride.Unbind();
				World->DestroyActor(ProjectileActor);
			}
			else
			{
				PreviewProjectile.bPooledInactive = true;
				PreviewProjectile.Trajectory.Reset();
				PreviewProjectile.TrajectoryPoints.Reset();
				DeactivateProjectileForPool(*ProjectileActor);
			}
		}
	}
	if (bDestroyProjectiles)
	{
		Projectiles.Reset();
	}
	Projectile.Reset();

	if (AttachedSourceActor.IsValid())
	{
		World->DestroyActor(AttachedSourceActor.Get());
		AttachedSourceActor.Reset();
	}

	if (SourceActor.IsValid())
	{
		World->DestroyActor(SourceActor.Get());
		SourceActor.Reset();
	}

	if (TargetActor.IsValid())
	{
		World->DestroyActor(TargetActor.Get());
		TargetActor.Reset();
	}

	SourceComponent.Reset();
	TargetComponent.Reset();
	TargetSocketProxyComponent.Reset();

	for (TWeakObjectPtr<AActor>& ObstacleActor : ObstacleActors)
	{
		if (ObstacleActor.IsValid())
		{
			World->DestroyActor(ObstacleActor.Get());
		}
	}
	ObstacleActors.Reset();

	for (TWeakObjectPtr<AActor>& CustomPlacedActor : CustomPlacedActors)
	{
		if (CustomPlacedActor.IsValid())
		{
			World->DestroyActor(CustomPlacedActor.Get());
		}
	}
	CustomPlacedActors.Reset();
}

void FEnhancedProjectileSimulationController::DeactivateAllProjectilesForPool()
{
	for (FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (AEnhancedProjectileBase* ProjectileActor = PreviewProjectile.Actor.Get())
		{
			PreviewProjectile.bPooledInactive = true;
			PreviewProjectile.Trajectory.Reset();
			PreviewProjectile.TrajectoryPoints.Reset();
			DeactivateProjectileForPool(*ProjectileActor);
		}
	}
	Projectile.Reset();
}

void FEnhancedProjectileSimulationController::DeactivateProjectileForPool(AEnhancedProjectileBase& ProjectileActor)
{
	ProjectileActor.ResetForReuse();
	ProjectileActor.SetActorHiddenInGame(true);
	ProjectileActor.SetActorEnableCollision(false);
	ProjectileActor.SetActorTickEnabled(false);

	if (UEnhancedProjectileMovementComponent* MovementComponent = ProjectileActor.GetProjectileMovementComponent())
	{
		MovementComponent->SetSimulationEnabled(false);
		MovementComponent->SetComponentTickEnabled(false);
	}

	if (UEnhancedProjectileStateTreeComponent* StateTreeComponent = ProjectileActor.GetStateTreeComponent())
	{
		if (StateTreeComponent->IsRunning())
		{
			StateTreeComponent->StopLogic(TEXT("EnhancedProjectile simulator pooling"));
		}
	}
}

bool FEnhancedProjectileSimulationController::HandlePreviewProjectileDestroyRequested(AEnhancedProjectileBase& ProjectileActor)
{
	for (FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (PreviewProjectile.Actor.Get() == &ProjectileActor)
		{
			PreviewProjectile.bPooledInactive = true;
			DeactivateProjectileForPool(ProjectileActor);
			if (Projectile.Get() == &ProjectileActor)
			{
				Projectile.Reset();
			}
			return true;
		}
	}

	return false;
}

bool FEnhancedProjectileSimulationController::IsPooledInactiveProjectileActor(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}

	for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Projectiles)
	{
		if (PreviewProjectile.bPooledInactive && PreviewProjectile.Actor.Get() == Actor)
		{
			return true;
		}
	}
	return false;
}

void FEnhancedProjectileSimulationController::AdvanceSourceAnimation(float StepDelta)
{
	SourceAnimationTime += StepDelta;

	if (USkeletalMeshComponent* SkeletalMeshComponent = FindSourceSkeletalMesh())
	{
		if (const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get())
		{
			if (ActiveScenario->Source.Animation)
			{
				const float AnimationLength = FMath::Max(ActiveScenario->Source.Animation->GetPlayLength(), UE_KINDA_SMALL_NUMBER);
				const float NewPosition = ActiveScenario->Source.bLoopAnimation ? FMath::Fmod(SourceAnimationTime, AnimationLength) : FMath::Min(SourceAnimationTime, AnimationLength);
				SkeletalMeshComponent->SetPosition(NewPosition, false);
			}
		}
	}
}

void FEnhancedProjectileSimulationController::AdvanceTarget(float StepDelta)
{
	if (!TargetActor.IsValid() || !Scenario.IsValid() || Scenario->Targets.IsEmpty())
	{
		return;
	}

	const FEnhancedProjectileSimulationTargetScenario& TargetScenario = Scenario->Targets[0];
	FTransform NewTransform = TargetScenario.Transform;
	const FVector BaseLocation = TargetScenario.Transform.GetLocation();
	const FVector Axis = GetSafeAxis(TargetScenario.MovementAxis);
	const float Period = FMath::Max(TargetScenario.MovementPeriodSeconds, 0.01f);
	const float NormalizedTime = ElapsedTime / Period;

	switch (TargetScenario.MovementMode)
	{
	case EEnhancedProjectileSimulationTargetMovementMode::Linear:
		NewTransform.SetLocation(BaseLocation + TargetScenario.LinearVelocity * ElapsedTime);
		break;

	case EEnhancedProjectileSimulationTargetMovementMode::PingPong:
		NewTransform.SetLocation(BaseLocation + Axis * FMath::Sin(NormalizedTime * UE_TWO_PI) * TargetScenario.PingPongDistance);
		break;

	case EEnhancedProjectileSimulationTargetMovementMode::Circle:
		{
			const FVector SideAxis = FVector::CrossProduct(Axis, FVector::UpVector).IsNearlyZero()
				? FVector::ForwardVector
				: FVector::CrossProduct(Axis, FVector::UpVector).GetSafeNormal();
			NewTransform.SetLocation(BaseLocation + Axis * FMath::Cos(NormalizedTime * UE_TWO_PI) * TargetScenario.PingPongDistance + SideAxis * FMath::Sin(NormalizedTime * UE_TWO_PI) * TargetScenario.PingPongDistance);
		}
		break;

	case EEnhancedProjectileSimulationTargetMovementMode::SineWave:
		NewTransform.SetLocation(BaseLocation + TargetScenario.LinearVelocity * ElapsedTime + Axis * FMath::Sin(NormalizedTime * UE_TWO_PI) * TargetScenario.PingPongDistance);
		break;

	default:
		break;
	}

	TargetActor->SetActorTransform(NewTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (TargetSocketProxyComponent.IsValid())
	{
		TargetSocketProxyComponent->UpdateComponentToWorld();
	}
}

void FEnhancedProjectileSimulationController::AdvanceProjectile(AEnhancedProjectileBase& InProjectile, float StepDelta)
{
	if (UEnhancedProjectileMovementComponent* MovementComponent = InProjectile.GetProjectileMovementComponent())
	{
		const bool bProjectileCanMove = MovementComponent->Velocity.SizeSquared() > UE_KINDA_SMALL_NUMBER && MovementComponent->IsActive();
		if (bProjectileCanMove)
		{
			MovementComponent->TickComponent(StepDelta, LEVELTICK_All, nullptr);
		}
	}
	InProjectile.Tick(StepDelta);
}

void FEnhancedProjectileSimulationController::HandleTimedSpawns(float PreviousElapsedTime, float NewElapsedTime)
{
	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	if (!ActiveScenario)
	{
		return;
	}

	for (const float FireTime : ActiveScenario->Source.AnimationFireTimesSeconds)
	{
		const float AnimationLength = ActiveScenario->Source.Animation ? ActiveScenario->Source.Animation->GetPlayLength() : 0.0f;
		const bool bCrossed = AnimationLength > UE_KINDA_SMALL_NUMBER
			? DidCrossLoopedTime(PreviousElapsedTime, NewElapsedTime, FireTime, AnimationLength)
			: PreviousElapsedTime < FireTime && FireTime <= NewElapsedTime;
		if (bCrossed)
		{
			FireProjectileNow();
		}
	}

	if (ActiveScenario->Source.FireIntervalSeconds > UE_KINDA_SMALL_NUMBER)
	{
		while (NextIntervalFireTime <= NewElapsedTime + UE_KINDA_SMALL_NUMBER)
		{
			if (NextIntervalFireTime > PreviousElapsedTime + UE_KINDA_SMALL_NUMBER)
			{
				FireProjectileNow();
			}
			NextIntervalFireTime += ActiveScenario->Source.FireIntervalSeconds;
		}
	}
}

void FEnhancedProjectileSimulationController::FireProjectileNow()
{
	SpawnProjectileFromSource(Definition.Get(), StateTree.Get(), false);
	if (ComparisonDefinition.IsValid())
	{
		UStateTree* ComparisonStateTree = ComparisonDefinition->StateTreeAsset ? ComparisonDefinition->StateTreeAsset.Get() : StateTree.Get();
		SpawnProjectileFromSource(ComparisonDefinition.Get(), ComparisonStateTree, true);
	}
}

FTransform FEnhancedProjectileSimulationController::ResolveSourceTransform() const
{
	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	const FName SourceSocketName = ActiveScenario
		? (ActiveScenario->Source.AttachedSource.bUseAsProjectileSource && ActiveScenario->Source.AttachedSource.ProjectileSourceSocket != NAME_None
			? ActiveScenario->Source.AttachedSource.ProjectileSourceSocket
			: ActiveScenario->Source.ProjectileSourceSocket)
		: NAME_None;

	if (const USceneComponent* Component = SourceComponent.Get())
	{
		if (SourceSocketName != NAME_None && Component->DoesSocketExist(SourceSocketName))
		{
			return Component->GetSocketTransform(SourceSocketName, RTS_World);
		}
		const bool bUseCharacterActorTransform =
			ActiveScenario &&
			ActiveScenario->Source.SourceType == EEnhancedProjectileSimulationSourceType::Character &&
			!ActiveScenario->Source.AttachedSource.bUseAsProjectileSource &&
			SourceSocketName == NAME_None &&
			SourceActor.IsValid();
		if (bUseCharacterActorTransform)
		{
			return SourceActor->GetActorTransform();
		}
		return Component->GetComponentTransform();
	}

	if (SourceActor.IsValid())
	{
		return SourceActor->GetActorTransform();
	}

	return SpawnTransform;
}

FVector FEnhancedProjectileSimulationController::ResolveTargetLocation() const
{
	if (const USceneComponent* Component = TargetSocketProxyComponent.Get())
	{
		return Component->GetComponentLocation();
	}

	if (const USceneComponent* Component = TargetComponent.Get())
	{
		const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
		const FName TargetSocket = ActiveScenario && ActiveScenario->Targets.Num() > 0 ? ActiveScenario->Targets[0].TargetSocket : NAME_None;
		if (TargetSocket != NAME_None && Component->DoesSocketExist(TargetSocket))
		{
			return Component->GetSocketLocation(TargetSocket);
		}
		return Component->GetComponentLocation();
	}

	return TargetActor.IsValid() ? TargetActor->GetActorLocation() : TargetTransform.GetLocation();
}

USceneComponent* FEnhancedProjectileSimulationController::ResolveTargetComponentForHoming()
{
	if (!TargetActor.IsValid())
	{
		return nullptr;
	}

	const UEnhancedProjectileSimulationScenario* ActiveScenario = Scenario.Get();
	const FName TargetSocket = ActiveScenario && ActiveScenario->Targets.Num() > 0 ? ActiveScenario->Targets[0].TargetSocket : NAME_None;
	USceneComponent* Component = TargetComponent.IsValid() ? TargetComponent.Get() : TargetActor->GetRootComponent();

	if (TargetSocket == NAME_None || !Component || !Component->DoesSocketExist(TargetSocket))
	{
		return Component;
	}

	if (!TargetSocketProxyComponent.IsValid())
	{
		USceneComponent* ProxyComponent = NewObject<USceneComponent>(TargetActor.Get(), TEXT("TargetSocketProxy"));
		ProxyComponent->SetupAttachment(Component, TargetSocket);
		ProxyComponent->RegisterComponent();
		TargetSocketProxyComponent = ProxyComponent;
	}
	return TargetSocketProxyComponent.Get();
}

USceneComponent* FEnhancedProjectileSimulationController::ConfigurePreviewActorVisuals(AActor& Actor, const FEnhancedProjectileSimulationMeshScenario& MeshScenario, FName ComponentName) const
{
	if (ACharacter* Character = Cast<ACharacter>(&Actor))
	{
		if (USkeletalMeshComponent* MeshComponent = Character->GetMesh())
		{
			if (MeshScenario.SkeletalMesh)
			{
				MeshComponent->SetSkeletalMesh(MeshScenario.SkeletalMesh);
			}
			return MeshComponent;
		}
	}

	if (MeshScenario.SkeletalMesh)
	{
		USkeletalMeshComponent* MeshComponent = NewObject<USkeletalMeshComponent>(&Actor, ComponentName);
		MeshComponent->SetSkeletalMesh(MeshScenario.SkeletalMesh);
		Actor.SetRootComponent(MeshComponent);
		MeshComponent->RegisterComponent();
		return MeshComponent;
	}

	if (MeshScenario.StaticMesh)
	{
		UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(&Actor, ComponentName);
		MeshComponent->SetStaticMesh(MeshScenario.StaticMesh);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
		Actor.SetRootComponent(MeshComponent);
		MeshComponent->RegisterComponent();
		return MeshComponent;
	}

	if (!Actor.GetRootComponent())
	{
		USceneComponent* SceneComponent = NewObject<USceneComponent>(&Actor, ComponentName);
		Actor.SetRootComponent(SceneComponent);
		SceneComponent->RegisterComponent();
		return SceneComponent;
	}

	return Actor.GetRootComponent();
}

USkeletalMeshComponent* FEnhancedProjectileSimulationController::FindSourceSkeletalMesh() const
{
	if (!SourceActor.IsValid())
	{
		return nullptr;
	}

	if (const ACharacter* Character = Cast<ACharacter>(SourceActor.Get()))
	{
		return Character->GetMesh();
	}

	return Cast<USkeletalMeshComponent>(SourceComponent.Get());
}

void FEnhancedProjectileSimulationController::RecordFrame()
{
	AEnhancedProjectileBase* DebugProjectile = GetDebugProjectile();
	if (!DebugProjectile)
	{
		return;
	}

	FEnhancedProjectileSimulationFrame& Frame = Frames.AddDefaulted_GetRef();
	Frame.FrameIndex = FrameCounter++;
	Frame.TimeSeconds = ElapsedTime;
	Frame.LiveProjectileCount = GetLiveProjectileCount();
	Frame.SpawnedProjectileCount = SpawnedProjectileCount;
	Frame.ManualProjectileTickCount = ManualProjectileTickCount;
	Frame.WorldTickCount = WorldTickCount;
	Frame.Snapshot = DebugProjectile->GetDebugSnapshot();
}
