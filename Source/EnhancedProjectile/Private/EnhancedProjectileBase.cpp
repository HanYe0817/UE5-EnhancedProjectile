// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileBase.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "EnhancedProjectileAdapters.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileLibrary.h"
#include "EnhancedProjectileMovementComponent.h"
#include "EnhancedProjectilePoolSubsystem.h"
#include "EnhancedProjectilePredictionComponent.h"
#include "EnhancedProjectileStateTreeComponent.h"
#include "Engine/World.h"
#include "GameplayTagAssetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"

namespace
{
void AppendRegisteredGameplayTags(const TArray<FName>& RawTags, FGameplayTagContainer& OutTags)
{
	for (const FName RawTag : RawTags)
	{
		if (RawTag.IsNone())
		{
			continue;
		}

		const FGameplayTag GameplayTag = FGameplayTag::RequestGameplayTag(RawTag, false);
		if (GameplayTag.IsValid())
		{
			OutTags.AddTag(GameplayTag);
		}
	}
}

void AppendObjectGameplayTags(const UObject* Object, FGameplayTagContainer& OutTags)
{
	if (!Object)
	{
		return;
	}

	if (const IGameplayTagAssetInterface* TagAssetInterface = Cast<IGameplayTagAssetInterface>(Object))
	{
		FGameplayTagContainer OwnedTags;
		TagAssetInterface->GetOwnedGameplayTags(OwnedTags);
		OutTags.AppendTags(OwnedTags);
	}

	if (const AActor* Actor = Cast<AActor>(Object))
	{
		AppendRegisteredGameplayTags(Actor->Tags, OutTags);
	}
	else if (const UActorComponent* Component = Cast<UActorComponent>(Object))
	{
		AppendRegisteredGameplayTags(Component->ComponentTags, OutTags);
	}
}

bool DoesResponseRuleMatch(const FEnhancedProjectileResponseRule& Rule, const FGameplayTagContainer& Tags)
{
	if (Rule.TagQuery.IsEmpty())
	{
		return Rule.bMatchIfQueryEmpty;
	}
	return Rule.TagQuery.Matches(Tags);
}

void ApplyResponseRule(const FEnhancedProjectileResponseRule& Rule, FEnhancedProjectilePostHitDecision& Decision)
{
	if (Rule.bUsePolicyOverride)
	{
		Decision.bOverrideImpactPolicy = true;
		Decision.OverrideImpactPolicy = Rule.PolicyOverride;
	}

	if (Rule.bConsumeImpact)
	{
		Decision.bConsumeImpact = true;
	}

	Decision.DamageMultiplier *= FMath::Max(0.0f, Rule.DamageMultiplier);
	Decision.BounceMultiplier *= FMath::Max(0.0f, Rule.BounceMultiplier);

	if (Rule.bSpawnChildren)
	{
		Decision.bSpawnChildren = true;
		Decision.SpawnCount = FMath::Max(1, Rule.SpawnCount);
		Decision.SpawnSpreadAngleDegrees = FMath::Clamp(Rule.SpawnSpreadAngleDegrees, 0.0f, 180.0f);
		if (Rule.SpawnProfileName != NAME_None)
		{
			Decision.SpawnProfileName = Rule.SpawnProfileName;
		}
	}

	if (Rule.bPlayFX)
	{
		Decision.bPlayFX = true;
		if (Rule.FXProfileName != NAME_None)
		{
			Decision.FXProfileName = Rule.FXProfileName;
		}
	}

	Decision.ResponseTags.AppendTags(Rule.ResponseTags);
}

UObject* CreateAdapterObject(UObject* Outer, const TSubclassOf<UObject> AdapterClass, const UClass* InterfaceClass)
{
	if (!Outer || !AdapterClass || !InterfaceClass || !AdapterClass->ImplementsInterface(InterfaceClass))
	{
		return nullptr;
	}
	return NewObject<UObject>(Outer, AdapterClass);
}

void FillReplicatedContextFromSpawnContext(
	const FEnhancedProjectileSpawnContext& Context,
	EEnhancedProjectileContextReplicationMode ReplicationMode,
	FEnhancedProjectileReplicatedSpawnContext& OutContext)
{
	OutContext = FEnhancedProjectileReplicatedSpawnContext();
	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::None)
	{
		return;
	}

	OutContext.OwnerActor = Context.OwnerActor;
	OutContext.OwnerCharacter = Context.OwnerCharacter;
	OutContext.InstigatorPawn = Context.InstigatorPawn;
	OutContext.WeaponActor = Context.WeaponActor;
	OutContext.SourceComponent = Context.SourceComponent;
	OutContext.SourceSocketName = Context.SourceSocketName;
	OutContext.bUseSourceTransformOverride = Context.bUseSourceTransformOverride;
	OutContext.SourceTransformOverride = Context.SourceTransformOverride;
	OutContext.TargetActor = Context.TargetActor;
	OutContext.TargetComponent = Context.TargetComponent;
	OutContext.bUseTargetLocationOverride = Context.bUseTargetLocationOverride;
	OutContext.TargetLocationOverride = Context.TargetLocationOverride;

	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::TagsAndParameters || ReplicationMode == EEnhancedProjectileContextReplicationMode::Full)
	{
		OutContext.SourceTags = Context.SourceTags;
		OutContext.PayloadTags = Context.PayloadTags;

		for (const TPair<FName, float>& Pair : Context.FloatParameters)
		{
			FEnhancedProjectileFloatParameter Parameter;
			Parameter.Key = Pair.Key;
			Parameter.Value = Pair.Value;
			OutContext.FloatParameters.Add(Parameter);
		}
		for (const TPair<FName, int32>& Pair : Context.IntParameters)
		{
			FEnhancedProjectileIntParameter Parameter;
			Parameter.Key = Pair.Key;
			Parameter.Value = Pair.Value;
			OutContext.IntParameters.Add(Parameter);
		}
		for (const TPair<FName, FVector>& Pair : Context.VectorParameters)
		{
			FEnhancedProjectileVectorParameter Parameter;
			Parameter.Key = Pair.Key;
			Parameter.Value = Pair.Value;
			OutContext.VectorParameters.Add(Parameter);
		}
		for (const TPair<FName, FName>& Pair : Context.NameParameters)
		{
			FEnhancedProjectileNameParameter Parameter;
			Parameter.Key = Pair.Key;
			Parameter.Value = Pair.Value;
			OutContext.NameParameters.Add(Parameter);
		}
	}

	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::Full)
	{
		for (const TPair<FName, TObjectPtr<UObject>>& Pair : Context.ObjectParameters)
		{
			FEnhancedProjectileObjectParameter Parameter;
			Parameter.Key = Pair.Key;
			Parameter.Value = Pair.Value;
			OutContext.ObjectParameters.Add(Parameter);
		}
	}
}
}

AEnhancedProjectileBase::AEnhancedProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->InitSphereRadius(5.0f);
	CollisionComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionComponent->SetNotifyRigidBodyCollision(true);
	RootComponent = CollisionComponent;

	StateTreeComponent = CreateDefaultSubobject<UEnhancedProjectileStateTreeComponent>(TEXT("StateTreeComponent"));
	SpawnContextComponent = CreateDefaultSubobject<UEnhancedProjectileSpawnContextComponent>(TEXT("SpawnContextComponent"));

	ProjectileMovementComponent = CreateDefaultSubobject<UEnhancedProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
}

void AEnhancedProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();
	SpawnWorldTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (!bHasSourceTransform)
	{
		CaptureCurrentTransformAsSource();
	}

	if (ProjectileDefinition)
	{
		ApplyDefinition(ProjectileDefinition);
	}

	if (ProjectileMovementComponent && !ProjectileMovementComponent->UpdatedComponent)
	{
		ProjectileMovementComponent->SetUpdatedComponent(GetRootComponent());
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->OnProjectileStop.AddDynamic(this, &ThisClass::HandleMovementStopped);
		ProjectileMovementComponent->OnProjectileBounce.AddDynamic(this, &ThisClass::HandleMovementBounced);
	}

	if (StateTreeAsset && StateTreeComponent)
	{
		if (ShouldRunProjectileLogic())
		{
			StateTreeComponent->SetProjectileStateTree(StateTreeAsset);
		}
	}

	if (!RuntimePoolKey.IsNone())
	{
		if (UWorld* World = GetWorld())
		{
			if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
			{
				PoolSubsystem->RegisterProjectile(this);
			}
		}
	}
}

void AEnhancedProjectileBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (!RuntimePoolKey.IsNone())
	{
		if (UWorld* World = GetWorld())
		{
			if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
			{
				PoolSubsystem->UnregisterProjectile(this);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AEnhancedProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	DistanceTraveled = FVector::Distance(SpawnLocation, GetActorLocation());
}

void AEnhancedProjectileBase::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

	const FEnhancedProjectileReplicationConfig ReplicationConfig = ProjectileDefinition
		? ProjectileDefinition->Replication
		: FEnhancedProjectileReplicationConfig();

	const bool bReplicateImpactState = ReplicationConfig.bReplicateImpactState;
	const bool bReplicateHealthState = ReplicationConfig.bReplicateHealthState;
	const bool bReplicateDamageEvents = bReplicateHealthState && ReplicationConfig.bReplicateDamageEvents;
	const bool bReplicateRuntimeCounters = ReplicationConfig.bReplicateRuntimeCounters;

	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, LastImpactResult, bReplicateImpactState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, bProjectileHealthEnabled, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, CurrentHealth, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, MaxHealth, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, ExternalHitCount, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, bProjectileDisabledByHealth, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, bProjectileHealthDepleted, bReplicateHealthState);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, LastDamageEvent, bReplicateDamageEvents);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, PierceCount, bReplicateRuntimeCounters);
	DOREPLIFETIME_ACTIVE_OVERRIDE(AEnhancedProjectileBase, BounceCount, bReplicateRuntimeCounters);
}

void AEnhancedProjectileBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, StateTreeAsset);
	DOREPLIFETIME(ThisClass, ProjectileDefinition);
	DOREPLIFETIME(ThisClass, bIsArmed);
	DOREPLIFETIME(ThisClass, bHasImpacted);
	DOREPLIFETIME(ThisClass, LastImpactResult);
	DOREPLIFETIME(ThisClass, bProjectileHealthEnabled);
	DOREPLIFETIME(ThisClass, CurrentHealth);
	DOREPLIFETIME(ThisClass, MaxHealth);
	DOREPLIFETIME(ThisClass, ExternalHitCount);
	DOREPLIFETIME(ThisClass, bProjectileDisabledByHealth);
	DOREPLIFETIME(ThisClass, bProjectileHealthDepleted);
	DOREPLIFETIME(ThisClass, LastDamageEvent);
	DOREPLIFETIME(ThisClass, DestroyReason);
	DOREPLIFETIME(ThisClass, PierceCount);
	DOREPLIFETIME(ThisClass, BounceCount);
	DOREPLIFETIME(ThisClass, bPooledInactive);
	DOREPLIFETIME(ThisClass, RuntimePoolKey);
}

void AEnhancedProjectileBase::ApplyDefinition(const UEnhancedProjectileDefinition* NewDefinition)
{
	if (!NewDefinition)
	{
		return;
	}

	ProjectileDefinition = NewDefinition;
	ApplyNetworkPolicy(NewDefinition->NetworkPolicy);
	InitializeHealthFromDefinition();
	InitializeAdaptersFromDefinition();

	const float ResolvedNetUpdateFrequency = FMath::Max(1.0f, NewDefinition->Replication.NetUpdateFrequency);
	SetNetUpdateFrequency(ResolvedNetUpdateFrequency);
	SetMinNetUpdateFrequency(FMath::Clamp(NewDefinition->Replication.MinNetUpdateFrequency, 1.0f, ResolvedNetUpdateFrequency));

	if (SpawnContextComponent)
	{
		SpawnContextComponent->SetContextReplicationMode(NewDefinition->ContextReplicationMode);
	}

	if (NewDefinition->StateTreeAsset)
	{
		StateTreeAsset = NewDefinition->StateTreeAsset;
	}

	if (CollisionComponent)
	{
		CollisionComponent->SetSphereRadius(NewDefinition->CollisionRadius, true);
	}

	if (ProjectileMovementComponent)
	{
		const FEnhancedProjectileMovementConfig& MovementConfig = NewDefinition->Movement;
		ProjectileMovementComponent->InitialSpeed = MovementConfig.InitialSpeed;
		ProjectileMovementComponent->MaxSpeed = MovementConfig.MaxSpeed;
		ProjectileMovementComponent->ProjectileGravityScale = MovementConfig.GravityScale;
		ProjectileMovementComponent->bRotationFollowsVelocity = MovementConfig.bRotationFollowsVelocity;
		ProjectileMovementComponent->bSweepCollision = MovementConfig.bSweepCollision;
		ProjectileMovementComponent->bShouldBounce = NewDefinition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Bounce;
		ProjectileMovementComponent->Bounciness = MovementConfig.Bounciness;
		ProjectileMovementComponent->Friction = MovementConfig.Friction;
		ProjectileMovementComponent->HomingAccelerationMagnitude = MovementConfig.HomingAcceleration;
		ProjectileMovementComponent->MaxSimulationTimeStep = MovementConfig.MaxSimulationTimeStep;
		ProjectileMovementComponent->MaxSimulationIterations = MovementConfig.MaxSimulationIterations;
		ProjectileMovementComponent->bSweepCollision = NewDefinition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Ignore ? false : MovementConfig.bSweepCollision;
		ProjectileMovementComponent->RequestVelocityOverride(GetActorForwardVector() * MovementConfig.InitialSpeed);
		ProjectileMovementComponent->SetSimulationEnabled(ShouldRunProjectileLogic());
	}

	if (NewDefinition->LifeSeconds > 0.0f)
	{
		SetLifeSpan(NewDefinition->LifeSeconds);
	}

	if (NewDefinition->bAutoArmOnBeginPlay && ShouldRunProjectileLogic())
	{
		ArmProjectile();
	}
}

void AEnhancedProjectileBase::InitializeHealthFromDefinition()
{
	const FEnhancedProjectileHealthConfig& HealthConfig = ProjectileDefinition ? ProjectileDefinition->Health : FEnhancedProjectileHealthConfig();
	bProjectileHealthEnabled = HealthConfig.bEnableHealth || HealthConfig.MaxExternalHitCount > 0;
	MaxHealth = HealthConfig.bEnableHealth ? FMath::Max(0.0f, HealthConfig.MaxHealth) : 0.0f;
	CurrentHealth = MaxHealth;
	ExternalHitCount = 0;
	bProjectileDisabledByHealth = false;
	bProjectileHealthDepleted = false;
	LastDamageEvent = FEnhancedProjectileDamageEvent();
}

void AEnhancedProjectileBase::InitializeAdaptersFromDefinition()
{
	if (!ProjectileDefinition)
	{
		return;
	}

	DamageAdapterObject = CreateAdapterObject(this, ProjectileDefinition->DamageAdapterClass, UEnhancedProjectileDamageAdapter::StaticClass());
	EffectAdapterObject = CreateAdapterObject(this, ProjectileDefinition->EffectAdapterClass, UEnhancedProjectileEffectAdapter::StaticClass());
	SurfaceAdapterObject = CreateAdapterObject(this, ProjectileDefinition->SurfaceAdapterClass, UEnhancedProjectileSurfaceAdapter::StaticClass());
}

void AEnhancedProjectileBase::ArmProjectile()
{
	if (!bIsArmed)
	{
		bIsArmed = true;
		OnProjectileArmed.Broadcast();
	}
}

void AEnhancedProjectileBase::DetonateProjectile()
{
	SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::Detonate);
	OnProjectileDetonated.Broadcast();
	RequestDeferredDestroy();
}

void AEnhancedProjectileBase::DetonateProjectileDeferred()
{
	SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::Detonate);
	OnProjectileDetonated.Broadcast();
	RequestDeferredDestroy();
}

void AEnhancedProjectileBase::ExpireProjectile()
{
	SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::TimeLimit);
	OnProjectileExpired.Broadcast();
	RequestDeferredDestroy();
}

void AEnhancedProjectileBase::SetCurrentTarget(AActor* NewTargetActor, USceneComponent* NewTargetComponent)
{
	CurrentTargetActor = NewTargetActor;
	CurrentTargetComponent = NewTargetComponent;
}

void AEnhancedProjectileBase::SetProjectileSource(AActor* NewSourceActor, USceneComponent* NewSourceComponent, FName NewSourceSocketName)
{
	SourceActor = NewSourceActor ? NewSourceActor : (NewSourceComponent ? NewSourceComponent->GetOwner() : nullptr);
	SourceComponent = NewSourceComponent;
	SourceSocketName = NewSourceSocketName;

	FTransform SourceTransform;
	if (GetSourceTransform(SourceTransform, true))
	{
		CachedSourceTransform = SourceTransform;
		bHasSourceTransform = true;
	}
}

void AEnhancedProjectileBase::CaptureCurrentTransformAsSource()
{
	CachedSourceTransform = GetActorTransform();
	bHasSourceTransform = true;
}

bool AEnhancedProjectileBase::GetSourceTransform(FTransform& OutTransform, bool bUseLiveSource) const
{
	if (bUseLiveSource)
	{
		if (const USceneComponent* Component = SourceComponent.Get())
		{
			if (SourceSocketName != NAME_None && Component->DoesSocketExist(SourceSocketName))
			{
				OutTransform = Component->GetSocketTransform(SourceSocketName, RTS_World);
			}
			else
			{
				OutTransform = Component->GetComponentTransform();
			}
			return true;
		}

		if (const AActor* Actor = SourceActor.Get())
		{
			OutTransform = Actor->GetActorTransform();
			return true;
		}
	}

	if (bHasSourceTransform)
	{
		OutTransform = CachedSourceTransform;
		return true;
	}

	return false;
}

void AEnhancedProjectileBase::ResetImpactState()
{
	bHasImpacted = false;
	PierceCount = 0;
	BounceCount = 0;
	LastImpactResult = FEnhancedProjectileImpactResult();
	LastPostHitDecision = FEnhancedProjectilePostHitDecision();
}

void AEnhancedProjectileBase::ResetForReuse()
{
	SetLifeSpan(0.0f);
	bDeferredDestroyRequested = false;
	DestroyReason = EEnhancedProjectileDestroyReason::Unknown;
	SpawnLocation = GetActorLocation();
	SpawnWorldTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	DistanceTraveled = 0.0f;
	bIsArmed = false;
	ResetImpactState();
	CurrentTargetActor.Reset();
	CurrentTargetComponent.Reset();
	LastDamageEvent = FEnhancedProjectileDamageEvent();
	InitializeHealthFromDefinition();

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->SetUpdatedComponent(GetRootComponent());
		ProjectileMovementComponent->Velocity = FVector::ZeroVector;
		ProjectileMovementComponent->ClearHomingTarget();
		ProjectileMovementComponent->SetSimulationEnabled(false);
		ProjectileMovementComponent->SetComponentTickEnabled(false);
	}

	if (StateTreeComponent && StateTreeComponent->IsRunning())
	{
		StateTreeComponent->StopLogic(TEXT("Resetting enhanced projectile for reuse"));
	}
}

void AEnhancedProjectileBase::ActivateFromPool(const FTransform& NewTransform, AActor* NewOwner, APawn* NewInstigator)
{
	if (HasAuthority() && GetIsReplicated())
	{
		SetNetDormancy(DORM_Awake);
		FlushNetDormancy();
	}

	SetOwner(NewOwner);
	SetInstigator(NewInstigator);
	SetActorTransform(NewTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
	bPooledInactive = false;
	bDeferredDestroyRequested = false;
	SpawnLocation = NewTransform.GetLocation();
	SpawnWorldTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	DistanceTraveled = 0.0f;
	ResetImpactState();
	ApplyPooledInactiveState();
	ForceNetUpdate();
	OnProjectilePooledActivated.Broadcast();
}

void AEnhancedProjectileBase::DeactivateForPool()
{
	SetLifeSpan(0.0f);
	bDeferredDestroyRequested = false;
	bPooledInactive = true;
	ResetForReuse();
	ApplyPooledInactiveState();
	if (HasAuthority() && GetIsReplicated())
	{
		ForceNetUpdate();
		if (!ProjectileDefinition || ProjectileDefinition->Replication.bUseDormancyWhenPooledInactive)
		{
			SetNetDormancy(DORM_DormantAll);
		}
	}
	OnProjectilePooledDeactivated.Broadcast();
}

void AEnhancedProjectileBase::ApplyProjectileDamage(const FEnhancedProjectileDamageEvent& DamageEvent)
{
	FEnhancedProjectileDamageEvent RuntimeDamageEvent = DamageEvent;
	RuntimeDamageEvent.ServerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	LastDamageEvent = RuntimeDamageEvent;
	OnProjectileDamaged.Broadcast(LastDamageEvent);
	if (DamageAdapterObject && DamageAdapterObject->GetClass()->ImplementsInterface(UEnhancedProjectileDamageAdapter::StaticClass()))
	{
		IEnhancedProjectileDamageAdapter::Execute_ApplyProjectileSelfDamage(DamageAdapterObject, this, LastDamageEvent);
	}

	if (!bProjectileHealthEnabled || bProjectileHealthDepleted)
	{
		return;
	}

	const FEnhancedProjectileHealthConfig& HealthConfig = ProjectileDefinition ? ProjectileDefinition->Health : FEnhancedProjectileHealthConfig();
	const bool bWasDepleted = bProjectileHealthDepleted;
	const float OldHealth = CurrentHealth;

	++ExternalHitCount;

	const bool bUsesHealthPool = HealthConfig.bEnableHealth || MaxHealth > UE_KINDA_SMALL_NUMBER;
	if (bUsesHealthPool)
	{
		const float EffectiveArmor = FMath::Max(0.0f, HealthConfig.Armor - RuntimeDamageEvent.ArmorPierce);
		const float EffectiveDamage = FMath::Max(0.0f, RuntimeDamageEvent.DamageAmount - EffectiveArmor);
		CurrentHealth = FMath::Clamp(CurrentHealth - EffectiveDamage, 0.0f, MaxHealth);
	}

	if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
	{
		OnProjectileHealthChanged.Broadcast(OldHealth, CurrentHealth);
	}

	const bool bHitCountDepleted = HealthConfig.MaxExternalHitCount > 0 && ExternalHitCount >= HealthConfig.MaxExternalHitCount;
	bProjectileHealthDepleted = (bUsesHealthPool && CurrentHealth <= UE_KINDA_SMALL_NUMBER) || bHitCountDepleted;
	if (bProjectileHealthDepleted && !bWasDepleted)
	{
		OnProjectileHealthDepleted.Broadcast(LastDamageEvent);
		HandleHealthDepleted(LastDamageEvent);
	}
}

void AEnhancedProjectileBase::SetProjectileHealth(float NewHealth)
{
	if (!bProjectileHealthEnabled)
	{
		bProjectileHealthEnabled = true;
		MaxHealth = FMath::Max(0.0f, NewHealth);
	}

	const float OldHealth = CurrentHealth;
	const float UpperBound = MaxHealth > 0.0f ? MaxHealth : FMath::Max(0.0f, NewHealth);
	CurrentHealth = FMath::Clamp(NewHealth, 0.0f, UpperBound);
	bProjectileHealthDepleted = CurrentHealth <= UE_KINDA_SMALL_NUMBER;

	if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
	{
		OnProjectileHealthChanged.Broadcast(OldHealth, CurrentHealth);
	}
}

void AEnhancedProjectileBase::RepairProjectile(float RepairAmount)
{
	if (!bProjectileHealthEnabled || RepairAmount <= 0.0f)
	{
		return;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + RepairAmount, 0.0f, MaxHealth);
	if (CurrentHealth > UE_KINDA_SMALL_NUMBER)
	{
		bProjectileHealthDepleted = false;
		bProjectileDisabledByHealth = false;
	}

	if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
	{
		OnProjectileHealthChanged.Broadcast(OldHealth, CurrentHealth);
	}
}

bool AEnhancedProjectileBase::DeflectProjectile(const FVector& Direction, float SpeedScale)
{
	if (!ProjectileMovementComponent)
	{
		return false;
	}

	FVector DeflectDirection = Direction.GetSafeNormal();
	if (DeflectDirection.IsNearlyZero())
	{
		DeflectDirection = !LastImpactResult.ImpactVelocity.IsNearlyZero()
			? LastImpactResult.ImpactVelocity.GetSafeNormal()
			: GetActorForwardVector();
	}

	const float CurrentSpeed = ProjectileMovementComponent->Velocity.Size();
	const float FallbackSpeed = ProjectileDefinition ? ProjectileDefinition->Movement.InitialSpeed : ProjectileMovementComponent->InitialSpeed;
	const float DeflectSpeed = FMath::Max(CurrentSpeed, FallbackSpeed) * FMath::Max(0.0f, SpeedScale);
	if (DeflectSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		return false;
	}

	ProjectileMovementComponent->RequestVelocityOverride(DeflectDirection * DeflectSpeed);
	ProjectileMovementComponent->SetSimulationEnabled(true);
	ProjectileMovementComponent->Activate(true);
	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	bProjectileDisabledByHealth = false;
	return true;
}

void AEnhancedProjectileBase::ModifyPostHitDecision_Implementation(const FEnhancedProjectileImpactResult& Impact, FEnhancedProjectilePostHitDecision& Decision)
{
}

int32 AEnhancedProjectileBase::SpawnConfiguredProjectiles(FName SpawnProfileName, const FVector& DirectionOverride)
{
	if (!ProjectileDefinition || SpawnProfileName == NAME_None)
	{
		return 0;
	}

	const FEnhancedProjectileSpawnInfo* SpawnInfo = ProjectileDefinition->SpawnProjectiles.Find(SpawnProfileName);
	if (!SpawnInfo || !SpawnInfo->ProjectileClass)
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	FVector SpawnDirection = DirectionOverride.GetSafeNormal();
	if (SpawnDirection.IsNearlyZero())
	{
		SpawnDirection = !LastImpactResult.ImpactVelocity.IsNearlyZero()
			? LastImpactResult.ImpactVelocity.GetSafeNormal()
			: GetActorForwardVector();
	}
	if (SpawnDirection.IsNearlyZero())
	{
		return 0;
	}

	AActor* SpawnOwner = GetOwner() ? GetOwner() : GetSourceActor();
	if (!SpawnOwner)
	{
		SpawnOwner = this;
	}

	APawn* SpawnInstigator = GetInstigator();
	if (!SpawnInstigator)
	{
		SpawnInstigator = Cast<APawn>(SpawnOwner);
	}

	const FTransform SpawnTransform(SpawnDirection.Rotation(), GetActorLocation());
	AEnhancedProjectileBase* SpawnedProjectile = World->SpawnActorDeferred<AEnhancedProjectileBase>(
		SpawnInfo->ProjectileClass,
		SpawnTransform,
		SpawnOwner,
		SpawnInstigator,
		SpawnInfo->CollisionHandling);
	if (!SpawnedProjectile)
	{
		return 0;
	}

	SpawnedProjectile->SetOwner(SpawnOwner);
	if (SpawnInfo->ProjectileDefinition)
	{
		SpawnedProjectile->ProjectileDefinition = SpawnInfo->ProjectileDefinition;
	}
	if (SpawnInfo->bInheritSource)
	{
		if (GetSourceComponent() || GetSourceActor())
		{
			SpawnedProjectile->SetProjectileSource(GetSourceActor(), GetSourceComponent(), GetSourceSocketName());
		}
		else
		{
			SpawnedProjectile->SetProjectileSource(SpawnOwner, SpawnOwner->GetRootComponent());
		}
	}
	if (GetCurrentTargetActor() || GetCurrentTargetComponent())
	{
		SpawnedProjectile->SetCurrentTarget(GetCurrentTargetActor(), GetCurrentTargetComponent());
	}
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = FindComponentByClass<UEnhancedProjectileSpawnContextComponent>())
	{
		UEnhancedProjectileLibrary::ApplyProjectileSpawnContext(SpawnedProjectile, ContextComponent->Context, false, false);
	}

	SpawnedProjectile->FinishSpawning(SpawnTransform);

	if (SpawnInfo->bOverrideInitialSpeed && SpawnInfo->InitialSpeed > 0.0f)
	{
		if (UEnhancedProjectileMovementComponent* MovementComponent = SpawnedProjectile->GetProjectileMovementComponent())
		{
			MovementComponent->InitialSpeed = SpawnInfo->InitialSpeed;
			if (MovementComponent->MaxSpeed > 0.0f && MovementComponent->MaxSpeed < SpawnInfo->InitialSpeed)
			{
				MovementComponent->RequestMaxSpeed(SpawnInfo->InitialSpeed);
			}
			MovementComponent->RequestVelocityOverride(SpawnDirection * SpawnInfo->InitialSpeed);
			MovementComponent->UpdateTickRegistration();
		}
	}

	return 1;
}

bool AEnhancedProjectileBase::SetDamageAdapter(UObject* NewAdapter)
{
	if (NewAdapter && !NewAdapter->GetClass()->ImplementsInterface(UEnhancedProjectileDamageAdapter::StaticClass()))
	{
		return false;
	}
	DamageAdapterObject = NewAdapter;
	return true;
}

bool AEnhancedProjectileBase::SetEffectAdapter(UObject* NewAdapter)
{
	if (NewAdapter && !NewAdapter->GetClass()->ImplementsInterface(UEnhancedProjectileEffectAdapter::StaticClass()))
	{
		return false;
	}
	EffectAdapterObject = NewAdapter;
	return true;
}

bool AEnhancedProjectileBase::SetSurfaceAdapter(UObject* NewAdapter)
{
	if (NewAdapter && !NewAdapter->GetClass()->ImplementsInterface(UEnhancedProjectileSurfaceAdapter::StaticClass()))
	{
		return false;
	}
	SurfaceAdapterObject = NewAdapter;
	return true;
}

void AEnhancedProjectileBase::SetDestroyReason(EEnhancedProjectileDestroyReason NewReason)
{
	DestroyReason = NewReason;
}

void AEnhancedProjectileBase::SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason NewReason)
{
	if (DestroyReason == EEnhancedProjectileDestroyReason::Unknown)
	{
		DestroyReason = NewReason;
	}
}

void AEnhancedProjectileBase::RequestDeferredDestroy()
{
	if (bDeferredDestroyRequested || IsActorBeingDestroyed())
	{
		return;
	}

	bDeferredDestroyRequested = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::ExecuteDeferredDestroy);
	}
	else
	{
		ExecuteDeferredDestroy();
	}
}

void AEnhancedProjectileBase::ExecuteDeferredDestroy()
{
	if (!IsActorBeingDestroyed())
	{
		if (OnDestroyRequestOverride.IsBound() && OnDestroyRequestOverride.Execute(*this))
		{
			bDeferredDestroyRequested = false;
			return;
		}

		if (!RuntimePoolKey.IsNone())
		{
			if (UWorld* World = GetWorld())
			{
				if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
				{
					if (PoolSubsystem->HandleProjectileDestroyRequest(*this))
					{
						bDeferredDestroyRequested = false;
						return;
					}
				}
			}
		}

		Destroy();
	}
}

bool AEnhancedProjectileBase::PlayFX(FName FXName) const
{
	if (FXName == NAME_None || !ProjectileDefinition)
	{
		return false;
	}

	const FEnhancedProjectileFXInfo* FXInfo = ProjectileDefinition->FX.Find(FXName);
	if (!FXInfo)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FVector FXLocation = GetActorLocation();
	FRotator FXRotation = GetActorRotation();
	if (FXInfo->TransformSource == EEnhancedProjectileFXTransformSource::ImpactPoint && LastImpactResult.Hit.bBlockingHit)
	{
		FXLocation = LastImpactResult.Hit.ImpactPoint;
		FXRotation = LastImpactResult.Hit.ImpactNormal.Rotation();
	}

	const FTransform FXTransform(FXRotation, FXLocation);
	FXLocation = FXTransform.TransformPosition(FXInfo->LocationOffset);
	FXRotation = (FXRotation.Quaternion() * FXInfo->RotationOffset.Quaternion()).Rotator();

	bool bPlayed = false;
	if (UNiagaraSystem* VFX = FXInfo->VFX.LoadSynchronous())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			VFX,
			FXLocation,
			FXRotation,
			FXInfo->Scale);
		bPlayed = true;
	}

	if (USoundBase* SFX = FXInfo->SFX.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			SFX,
			FXLocation,
			FXInfo->VolumeMultiplier,
			FXInfo->PitchMultiplier);
		bPlayed = true;
	}

	return bPlayed;
}

FEnhancedProjectileDebugSnapshot AEnhancedProjectileBase::GetDebugSnapshot() const
{
	FEnhancedProjectileDebugSnapshot Snapshot;
	Snapshot.Transform = GetActorTransform();
	Snapshot.DistanceTraveled = DistanceTraveled;
	Snapshot.bIsArmed = bIsArmed;
	Snapshot.bHasImpacted = bHasImpacted;
	Snapshot.bHasSourceTransform = bHasSourceTransform;
	Snapshot.bHealthEnabled = bProjectileHealthEnabled;
	Snapshot.CurrentHealth = CurrentHealth;
	Snapshot.MaxHealth = MaxHealth;
	Snapshot.ExternalHitCount = ExternalHitCount;
	Snapshot.bHealthDepleted = bProjectileHealthDepleted;
	Snapshot.BounceCount = BounceCount;
	Snapshot.SurfaceTags = LastImpactResult.SurfaceTags;
	Snapshot.TargetTags = LastImpactResult.TargetTags;
	Snapshot.ResponseTags = LastPostHitDecision.ResponseTags;
	GetSourceTransform(Snapshot.SourceTransform, true);
	if (ProjectileMovementComponent)
	{
		Snapshot.Movement = ProjectileMovementComponent->GetMovementSnapshot();
	}
	return Snapshot;
}

FEnhancedProjectilePredictedImpactReport AEnhancedProjectileBase::BuildPredictedImpactReport() const
{
	FEnhancedProjectilePredictedImpactReport Report;
	Report.PredictionId = static_cast<int32>(GetUniqueID());
	Report.ImpactSequence = FMath::Max(0, BounceCount + PierceCount);
	Report.ClientFireTime = SpawnWorldTimeSeconds;
	Report.ClientImpactTime = LastImpactResult.ServerTime;
	Report.Definition = ProjectileDefinition;
	Report.ProjectileClass = GetClass();
	Report.ClientSpawnTransform = FTransform(GetActorRotation(), SpawnLocation);
	Report.ClientInitialVelocity = ProjectileMovementComponent ? ProjectileMovementComponent->Velocity : FVector::ZeroVector;
	Report.ClientImpactLocation = LastImpactResult.Hit.bBlockingHit ? FVector(LastImpactResult.Hit.ImpactPoint) : GetActorLocation();
	Report.ClientImpactNormal = LastImpactResult.Hit.bBlockingHit ? FVector(LastImpactResult.Hit.ImpactNormal) : FVector::UpVector;
	Report.ClientImpactVelocity = LastImpactResult.ImpactVelocity;
	Report.ClientDistanceTraveled = DistanceTraveled;
	Report.PredictedHitActor = LastImpactResult.Hit.GetActor();
	Report.PredictedHitComponent = Cast<UPrimitiveComponent>(LastImpactResult.Hit.GetComponent());
	Report.HitBoneName = LastImpactResult.Hit.BoneName;
	Report.PierceCount = PierceCount;
	Report.BounceCount = BounceCount;
	Report.PredictionTags.AppendTags(LastImpactResult.SurfaceTags);
	Report.PredictionTags.AppendTags(LastImpactResult.TargetTags);

	if (SpawnContextComponent)
	{
		const EEnhancedProjectileContextReplicationMode ReportContextMode =
			ProjectileDefinition && ProjectileDefinition->ContextReplicationMode != EEnhancedProjectileContextReplicationMode::None
				? ProjectileDefinition->ContextReplicationMode
				: EEnhancedProjectileContextReplicationMode::Minimal;
		FillReplicatedContextFromSpawnContext(SpawnContextComponent->GetContext(), ReportContextMode, Report.Context);
	}
	else
	{
		Report.Context.OwnerActor = GetOwner();
		Report.Context.InstigatorPawn = GetInstigator();
		Report.Context.SourceComponent = SourceComponent.Get();
		Report.Context.SourceSocketName = SourceSocketName;
	}

	return Report;
}

bool AEnhancedProjectileBase::ShouldSubmitPredictedImpactForValidation() const
{
	return ShouldSkipClientPredictedDamageAdapter();
}

bool AEnhancedProjectileBase::SubmitLastImpactForServerValidation()
{
	if (!ShouldSubmitPredictedImpactForValidation())
	{
		return false;
	}

	const FEnhancedProjectilePredictedImpactReport Report = BuildPredictedImpactReport();
	TArray<AActor*> CandidateActors;
	CandidateActors.Add(GetOwner());
	CandidateActors.Add(SourceActor.Get());
	CandidateActors.Add(GetInstigator());
	if (SpawnContextComponent)
	{
		const FEnhancedProjectileSpawnContext Context = SpawnContextComponent->GetContext();
		CandidateActors.Add(Context.OwnerActor.Get());
		CandidateActors.Add(Context.OwnerCharacter.Get());
	}

	for (AActor* CandidateActor : CandidateActors)
	{
		if (!CandidateActor)
		{
			continue;
		}

		if (UEnhancedProjectilePredictionComponent* PredictionComponent = CandidateActor->FindComponentByClass<UEnhancedProjectilePredictionComponent>())
		{
			if (PredictionComponent->SubmitPredictedImpact(Report))
			{
				OnPredictedImpactSubmitted.Broadcast(this, Report);
				return true;
			}
		}
	}

	return false;
}

void AEnhancedProjectileBase::HandleMovementStopped(const FHitResult& ImpactResult)
{
	LastImpactResult.Hit = ImpactResult;
	LastImpactResult.ImpactVelocity = ProjectileMovementComponent ? ProjectileMovementComponent->GetLastImpactVelocity() : FVector::ZeroVector;
	LastImpactResult.PierceCount = PierceCount;
	LastImpactResult.ServerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PopulateImpactContext(LastImpactResult);
	bHasImpacted = true;

	OnProjectileImpact.Broadcast(LastImpactResult);
	SubmitPredictedImpactIfNeeded();
	HandleImpactPolicy();
}

void AEnhancedProjectileBase::HandleMovementBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	LastImpactResult.Hit = ImpactResult;
	LastImpactResult.ImpactVelocity = ImpactVelocity;
	LastImpactResult.PierceCount = PierceCount;
	LastImpactResult.ServerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PopulateImpactContext(LastImpactResult);
	bHasImpacted = true;
	++BounceCount;

	OnProjectileImpact.Broadcast(LastImpactResult);
	SubmitPredictedImpactIfNeeded();

	FEnhancedProjectilePostHitDecision Decision = BuildDefaultPostHitDecision();
	ResolvePostHitDecision(Decision);
	LastPostHitDecision = Decision;

	if (!FMath::IsNearlyEqual(Decision.BounceMultiplier, 1.0f) && ProjectileMovementComponent)
	{
		ProjectileMovementComponent->RequestVelocityOverride(ProjectileMovementComponent->Velocity * FMath::Max(0.0f, Decision.BounceMultiplier));
		LastImpactResult.ImpactVelocity = ProjectileMovementComponent->Velocity;
	}

	if (Decision.bConsumeImpact)
	{
		OnAfterImpactPolicy.Broadcast(Decision);
		return;
	}

	ApplyAdaptersForImpact(Decision);
	ApplyPostHitSideEffects(Decision);

	const EEnhancedProjectileImpactPolicy EffectiveImpactPolicy = Decision.bOverrideImpactPolicy
		? Decision.OverrideImpactPolicy
		: (ProjectileDefinition ? ProjectileDefinition->ImpactPolicy : EEnhancedProjectileImpactPolicy::Bounce);
	if (EffectiveImpactPolicy != EEnhancedProjectileImpactPolicy::Bounce)
	{
		HandleImpactPolicy(Decision);
	}
	OnAfterImpactPolicy.Broadcast(Decision);
}

void AEnhancedProjectileBase::OnRep_ProjectileDefinition()
{
	if (ProjectileDefinition)
	{
		ApplyDefinition(ProjectileDefinition);
	}
}

void AEnhancedProjectileBase::OnRep_StateTreeAsset()
{
	if (StateTreeAsset && StateTreeComponent && ShouldRunProjectileLogic())
	{
		StateTreeComponent->SetProjectileStateTree(StateTreeAsset);
	}
}

void AEnhancedProjectileBase::OnRep_PooledInactive()
{
	ApplyPooledInactiveState();
	if (UWorld* World = GetWorld())
	{
		if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
		{
			PoolSubsystem->NotifyProjectilePooledStateChanged(*this, bPooledInactive);
		}
	}
}

void AEnhancedProjectileBase::OnRep_RuntimePoolKey()
{
	if (RuntimePoolKey.IsNone())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
		{
			PoolSubsystem->RegisterProjectile(this);
		}
	}
}

bool AEnhancedProjectileBase::ShouldRunProjectileLogic() const
{
	const EEnhancedProjectileNetworkPolicy NetworkPolicy = ProjectileDefinition
		? ProjectileDefinition->NetworkPolicy
		: EEnhancedProjectileNetworkPolicy::ServerAuthority;

	switch (NetworkPolicy)
	{
	case EEnhancedProjectileNetworkPolicy::ClientPredicted:
	case EEnhancedProjectileNetworkPolicy::LocalOnly:
		return true;

	case EEnhancedProjectileNetworkPolicy::ServerAuthority:
	case EEnhancedProjectileNetworkPolicy::ReplicatedActor:
	default:
		return HasAuthority() || GetNetMode() == NM_Standalone;
	}
}

void AEnhancedProjectileBase::PopulateImpactContext(FEnhancedProjectileImpactResult& Impact) const
{
	Impact.PhysicalSurface = UGameplayStatics::GetSurfaceType(Impact.Hit);
	Impact.SurfaceTags.Reset();
	Impact.TargetTags.Reset();

	if (ProjectileDefinition)
	{
		for (const FEnhancedProjectilePhysicalSurfaceTagMapping& Mapping : ProjectileDefinition->PhysicalSurfaceTags)
		{
			if (Mapping.SurfaceType == Impact.PhysicalSurface)
			{
				Impact.SurfaceTags.AppendTags(Mapping.SurfaceTags);
			}
		}
	}

	AppendObjectGameplayTags(Impact.Hit.GetComponent(), Impact.TargetTags);
	AppendObjectGameplayTags(Impact.Hit.GetActor(), Impact.TargetTags);

	if (SurfaceAdapterObject && SurfaceAdapterObject->GetClass()->ImplementsInterface(UEnhancedProjectileSurfaceAdapter::StaticClass()))
	{
		Impact.SurfaceTags.AppendTags(IEnhancedProjectileSurfaceAdapter::Execute_ResolveSurfaceTags(SurfaceAdapterObject, const_cast<AEnhancedProjectileBase*>(this), Impact.Hit));
		Impact.TargetTags.AppendTags(IEnhancedProjectileSurfaceAdapter::Execute_ResolveTargetTags(SurfaceAdapterObject, const_cast<AEnhancedProjectileBase*>(this), Impact.Hit));
	}
}

FEnhancedProjectilePostHitDecision AEnhancedProjectileBase::BuildDefaultPostHitDecision() const
{
	FEnhancedProjectilePostHitDecision Decision;
	if (ProjectileDefinition)
	{
		Decision.OverrideImpactPolicy = ProjectileDefinition->ImpactPolicy;
		Decision.bOverrideImpactPolicy = false;
	}
	return Decision;
}

void AEnhancedProjectileBase::ResolvePostHitDecision(FEnhancedProjectilePostHitDecision& Decision)
{
	ApplyResponseRulesToDecision(Decision);
	OnBeforeImpactPolicy.Broadcast(Decision);
	ModifyPostHitDecision(LastImpactResult, Decision);
	OnResolvePostHitDecisionNative.Broadcast(*this, Decision);
	Decision.DamageMultiplier = FMath::Max(0.0f, Decision.DamageMultiplier);
	Decision.BounceMultiplier = FMath::Max(0.0f, Decision.BounceMultiplier);
}

void AEnhancedProjectileBase::ApplyResponseRulesToDecision(FEnhancedProjectilePostHitDecision& Decision) const
{
	if (!ProjectileDefinition)
	{
		return;
	}

	for (const FEnhancedProjectileResponseRule& Rule : ProjectileDefinition->SurfaceResponses)
	{
		if (DoesResponseRuleMatch(Rule, LastImpactResult.SurfaceTags))
		{
			ApplyResponseRule(Rule, Decision);
		}
	}

	for (const FEnhancedProjectileResponseRule& Rule : ProjectileDefinition->TargetResponses)
	{
		if (DoesResponseRuleMatch(Rule, LastImpactResult.TargetTags))
		{
			ApplyResponseRule(Rule, Decision);
		}
	}
}

void AEnhancedProjectileBase::ApplyPostHitSideEffects(const FEnhancedProjectilePostHitDecision& Decision)
{
	if (Decision.bPlayFX)
	{
		PlayFX(Decision.FXProfileName);
	}

	if (Decision.bSpawnChildren)
	{
		const int32 SpawnCount = FMath::Clamp(Decision.SpawnCount, 1, 128);
		const float SpreadAngleDegrees = FMath::Clamp(Decision.SpawnSpreadAngleDegrees, 0.0f, 180.0f);
		FVector BaseDirection = !LastImpactResult.ImpactVelocity.IsNearlyZero()
			? LastImpactResult.ImpactVelocity.GetSafeNormal()
			: GetActorForwardVector();
		if (BaseDirection.IsNearlyZero())
		{
			BaseDirection = FVector::ForwardVector;
		}

		for (int32 Index = 0; Index < SpawnCount; ++Index)
		{
			const float Alpha = SpawnCount > 1 ? static_cast<float>(Index) / static_cast<float>(SpawnCount - 1) : 0.5f;
			const float AngleDegrees = (Alpha - 0.5f) * SpreadAngleDegrees;
			const FVector SpawnDirection = FQuat(FVector::UpVector, FMath::DegreesToRadians(AngleDegrees)).RotateVector(BaseDirection).GetSafeNormal();
			SpawnConfiguredProjectiles(Decision.SpawnProfileName, SpawnDirection);
		}
	}
}

void AEnhancedProjectileBase::ApplyAdaptersForImpact(const FEnhancedProjectilePostHitDecision& Decision)
{
	if (!ShouldSkipClientPredictedDamageAdapter() && DamageAdapterObject && DamageAdapterObject->GetClass()->ImplementsInterface(UEnhancedProjectileDamageAdapter::StaticClass()))
	{
		IEnhancedProjectileDamageAdapter::Execute_ApplyImpactDamage(DamageAdapterObject, this, LastImpactResult, Decision.DamageMultiplier, Decision.ResponseTags);
	}

	if (EffectAdapterObject && EffectAdapterObject->GetClass()->ImplementsInterface(UEnhancedProjectileEffectAdapter::StaticClass()))
	{
		IEnhancedProjectileEffectAdapter::Execute_ApplyImpactEffects(EffectAdapterObject, this, LastImpactResult, Decision);
	}
}

bool AEnhancedProjectileBase::ShouldSkipClientPredictedDamageAdapter() const
{
	if (!ProjectileDefinition || !ProjectileDefinition->bSkipClientPredictedDamageAdapterUntilServerValidation)
	{
		return false;
	}

	if (ProjectileDefinition->NetworkPolicy != EEnhancedProjectileNetworkPolicy::ClientPredicted || !ProjectileDefinition->PredictionValidation.bEnableServerValidation)
	{
		return false;
	}

	return !HasAuthority() && GetNetMode() != NM_Standalone;
}

void AEnhancedProjectileBase::SubmitPredictedImpactIfNeeded()
{
	if (ShouldSubmitPredictedImpactForValidation())
	{
		SubmitLastImpactForServerValidation();
	}
}

void AEnhancedProjectileBase::ApplyNetworkPolicy(EEnhancedProjectileNetworkPolicy NetworkPolicy)
{
	const bool bShouldReplicate = NetworkPolicy != EEnhancedProjectileNetworkPolicy::LocalOnly;
	const FEnhancedProjectileReplicationConfig ReplicationConfig = ProjectileDefinition
		? ProjectileDefinition->Replication
		: FEnhancedProjectileReplicationConfig();
	bool bShouldReplicateMovement = bShouldReplicate && ReplicationConfig.bReplicateMovement;
	if (NetworkPolicy == EEnhancedProjectileNetworkPolicy::ClientPredicted && ReplicationConfig.bDisableReplicatedMovementForClientPredicted)
	{
		bShouldReplicateMovement = false;
	}

	SetReplicates(bShouldReplicate);
	SetReplicateMovement(bShouldReplicateMovement);
}

void AEnhancedProjectileBase::HandleImpactPolicy()
{
	FEnhancedProjectilePostHitDecision Decision = BuildDefaultPostHitDecision();
	ResolvePostHitDecision(Decision);
	LastPostHitDecision = Decision;
	if (Decision.bConsumeImpact)
	{
		OnAfterImpactPolicy.Broadcast(Decision);
		return;
	}

	ApplyAdaptersForImpact(Decision);
	ApplyPostHitSideEffects(Decision);
	HandleImpactPolicy(Decision);
	OnAfterImpactPolicy.Broadcast(Decision);
}

void AEnhancedProjectileBase::HandleImpactPolicy(const FEnhancedProjectilePostHitDecision& Decision)
{
	if (!ProjectileDefinition)
	{
		return;
	}

	const EEnhancedProjectileImpactPolicy EffectiveImpactPolicy = Decision.bOverrideImpactPolicy
		? Decision.OverrideImpactPolicy
		: ProjectileDefinition->ImpactPolicy;

	switch (EffectiveImpactPolicy)
	{
	case EEnhancedProjectileImpactPolicy::Detonate:
		SetDestroyReason(EEnhancedProjectileDestroyReason::Impact);
		DetonateProjectileDeferred();
		break;

	case EEnhancedProjectileImpactPolicy::Pierce:
		ContinueAfterPierce();
		break;

	case EEnhancedProjectileImpactPolicy::Ignore:
		if (ProjectileMovementComponent && !LastImpactResult.ImpactVelocity.IsNearlyZero())
		{
			ProjectileMovementComponent->RequestVelocityOverride(LastImpactResult.ImpactVelocity);
			ProjectileMovementComponent->SetSimulationEnabled(true);
		}
		break;

	case EEnhancedProjectileImpactPolicy::Stop:
		if (ProjectileMovementComponent)
		{
			ProjectileMovementComponent->RequestVelocityOverride(FVector::ZeroVector);
			ProjectileMovementComponent->SetSimulationEnabled(false);
			ProjectileMovementComponent->UpdateTickRegistration();
		}
		break;

	case EEnhancedProjectileImpactPolicy::Bounce:
	default:
		break;
	}
}

void AEnhancedProjectileBase::HandleHealthDepleted(const FEnhancedProjectileDamageEvent& DamageEvent)
{
	if (!ProjectileDefinition)
	{
		RequestDeferredDestroy();
		return;
	}

	const FEnhancedProjectileHealthConfig& HealthConfig = ProjectileDefinition->Health;
	switch (HealthConfig.DepletedPolicy)
	{
	case EEnhancedProjectileHealthDepletedPolicy::Detonate:
		SetDestroyReason(EEnhancedProjectileDestroyReason::Detonate);
		DetonateProjectileDeferred();
		break;

	case EEnhancedProjectileHealthDepletedPolicy::Deflect:
		if (!DeflectProjectile(-DamageEvent.DamageDirection, HealthConfig.DeflectSpeedScale))
		{
			RequestDeferredDestroy();
		}
		break;

	case EEnhancedProjectileHealthDepletedPolicy::Split:
		SpawnConfiguredProjectiles(HealthConfig.SplitSpawnProfileName, -DamageEvent.DamageDirection);
		SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::Manual);
		RequestDeferredDestroy();
		break;

	case EEnhancedProjectileHealthDepletedPolicy::Disable:
		DisableProjectileFromHealth();
		break;

	case EEnhancedProjectileHealthDepletedPolicy::CustomDelegate:
		break;

	case EEnhancedProjectileHealthDepletedPolicy::Destroy:
	default:
		SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason::Manual);
		RequestDeferredDestroy();
		break;
	}
}

void AEnhancedProjectileBase::DisableProjectileFromHealth()
{
	bProjectileDisabledByHealth = true;
	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->RequestVelocityOverride(FVector::ZeroVector);
		ProjectileMovementComponent->SetSimulationEnabled(false);
		ProjectileMovementComponent->UpdateTickRegistration();
	}
	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

bool AEnhancedProjectileBase::ContinueAfterPierce()
{
	if (!ProjectileMovementComponent || LastImpactResult.ImpactVelocity.IsNearlyZero())
	{
		return false;
	}

	if (ProjectileDefinition && ProjectileDefinition->MaxPierceCount > 0 && PierceCount >= ProjectileDefinition->MaxPierceCount)
	{
		return false;
	}

	++PierceCount;
	LastImpactResult.PierceCount = PierceCount;

	if (AActor* HitActor = LastImpactResult.Hit.GetActor())
	{
		if (HitActor != this)
		{
			if (CollisionComponent)
			{
				CollisionComponent->IgnoreActorWhenMoving(HitActor, true);
			}
			if (UPrimitiveComponent* UpdatedPrimitive = Cast<UPrimitiveComponent>(ProjectileMovementComponent->UpdatedComponent))
			{
				UpdatedPrimitive->IgnoreActorWhenMoving(HitActor, true);
			}
		}
	}

	ProjectileMovementComponent->RequestVelocityOverride(LastImpactResult.ImpactVelocity);
	ProjectileMovementComponent->SetSimulationEnabled(true);
	ProjectileMovementComponent->Activate(true);
	return true;
}

void AEnhancedProjectileBase::ApplyPooledInactiveState()
{
	SetActorHiddenInGame(bPooledInactive);
	SetActorEnableCollision(!bPooledInactive);
	SetActorTickEnabled(!bPooledInactive);

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(bPooledInactive ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->SetSimulationEnabled(!bPooledInactive && ShouldRunProjectileLogic());
		ProjectileMovementComponent->SetComponentTickEnabled(!bPooledInactive);
		if (bPooledInactive)
		{
			ProjectileMovementComponent->Velocity = FVector::ZeroVector;
			ProjectileMovementComponent->ClearHomingTarget();
		}
	}

	if (bPooledInactive && StateTreeComponent && StateTreeComponent->IsRunning())
	{
		StateTreeComponent->StopLogic(TEXT("Enhanced projectile pooled inactive"));
	}
}
