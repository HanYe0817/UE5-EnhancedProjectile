// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileLibrary.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileMovementComponent.h"
#include "EnhancedProjectilePoolSubsystem.h"
#include "EnhancedProjectileStateTreeComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

namespace
{
UWorld* ResolveWorld(const UObject* WorldContextObject)
{
	return GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
}

USceneComponent* FindBestSourceComponent(AActor* Actor, FName SocketName)
{
	if (!Actor)
	{
		return nullptr;
	}

	if (SocketName != NAME_None)
	{
		TArray<USceneComponent*> SceneComponents;
		Actor->GetComponents(SceneComponents);
		for (USceneComponent* Component : SceneComponents)
		{
			if (Component && Component->DoesSocketExist(SocketName))
			{
				return Component;
			}
		}
	}

	return Actor->GetRootComponent();
}

FTransform GetComponentOrSocketTransform(const USceneComponent* Component, FName SocketName)
{
	if (!Component)
	{
		return FTransform::Identity;
	}

	return SocketName != NAME_None && Component->DoesSocketExist(SocketName)
		? Component->GetSocketTransform(SocketName, RTS_World)
		: Component->GetComponentTransform();
}

AActor* ResolveOwnerActor(const FEnhancedProjectileSpawnContext& Context)
{
	if (Context.OwnerActor)
	{
		return Context.OwnerActor;
	}
	if (Context.OwnerCharacter)
	{
		return Context.OwnerCharacter;
	}
	if (Context.WeaponActor)
	{
		return Context.WeaponActor;
	}
	if (Context.SourceComponent)
	{
		return Context.SourceComponent->GetOwner();
	}
	return nullptr;
}

APawn* ResolveInstigatorPawn(const FEnhancedProjectileSpawnContext& Context, AActor* OwnerActor)
{
	if (Context.InstigatorPawn)
	{
		return Context.InstigatorPawn;
	}
	if (Context.OwnerCharacter)
	{
		return Context.OwnerCharacter;
	}
	return Cast<APawn>(OwnerActor);
}

bool ResolveSourceTransform(const FEnhancedProjectileSpawnContext& Context, FTransform& OutTransform)
{
	if (Context.bUseSourceTransformOverride)
	{
		OutTransform = Context.SourceTransformOverride;
		return true;
	}

	if (Context.SourceComponent)
	{
		OutTransform = GetComponentOrSocketTransform(Context.SourceComponent, Context.SourceSocketName);
		return true;
	}

	if (Context.WeaponActor)
	{
		if (const USceneComponent* Component = FindBestSourceComponent(Context.WeaponActor, Context.SourceSocketName))
		{
			OutTransform = GetComponentOrSocketTransform(Component, Context.SourceSocketName);
			return true;
		}
	}

	if (Context.OwnerCharacter)
	{
		OutTransform = Context.OwnerCharacter->GetActorTransform();
		return true;
	}

	if (Context.OwnerActor)
	{
		OutTransform = Context.OwnerActor->GetActorTransform();
		return true;
	}

	return false;
}

bool ResolveTargetLocation(const FEnhancedProjectileSpawnContext& Context, FVector& OutLocation)
{
	if (Context.bUseTargetLocationOverride)
	{
		OutLocation = Context.TargetLocationOverride;
		return true;
	}
	if (Context.TargetComponent)
	{
		OutLocation = Context.TargetComponent->GetComponentLocation();
		return true;
	}
	if (Context.TargetActor)
	{
		OutLocation = Context.TargetActor->GetActorLocation();
		return true;
	}
	return false;
}

FVector ResolveDirection(
	const FEnhancedProjectileSpawnContext& Context,
	const FTransform& BaseTransform,
	EEnhancedProjectileSpawnDirectionMode DirectionMode,
	FVector ExplicitDirection,
	FVector ExplicitTargetLocation)
{
	FVector Direction = FVector::ZeroVector;

	switch (DirectionMode)
	{
	case EEnhancedProjectileSpawnDirectionMode::SourceForward:
		{
			FTransform SourceTransform;
			if (ResolveSourceTransform(Context, SourceTransform))
			{
				Direction = SourceTransform.GetRotation().GetForwardVector();
			}
			break;
		}
	case EEnhancedProjectileSpawnDirectionMode::OwnerForward:
		if (AActor* OwnerActor = ResolveOwnerActor(Context))
		{
			Direction = OwnerActor->GetActorForwardVector();
		}
		break;
	case EEnhancedProjectileSpawnDirectionMode::OwnerView:
		if (AActor* OwnerActor = ResolveOwnerActor(Context))
		{
			FVector EyeLocation = FVector::ZeroVector;
			FRotator EyeRotation = FRotator::ZeroRotator;
			OwnerActor->GetActorEyesViewPoint(EyeLocation, EyeRotation);
			Direction = EyeRotation.Vector();
		}
		break;
	case EEnhancedProjectileSpawnDirectionMode::TargetActor:
	case EEnhancedProjectileSpawnDirectionMode::TargetComponent:
		{
			FVector TargetLocation = FVector::ZeroVector;
			if (ResolveTargetLocation(Context, TargetLocation))
			{
				Direction = TargetLocation - BaseTransform.GetLocation();
			}
			break;
		}
	case EEnhancedProjectileSpawnDirectionMode::TargetLocation:
		Direction = ExplicitTargetLocation - BaseTransform.GetLocation();
		break;
	case EEnhancedProjectileSpawnDirectionMode::ExplicitDirection:
		Direction = ExplicitDirection;
		break;
	case EEnhancedProjectileSpawnDirectionMode::TransformForward:
	default:
		Direction = BaseTransform.GetRotation().GetForwardVector();
		break;
	}

	if (Direction.IsNearlyZero())
	{
		Direction = BaseTransform.GetRotation().GetForwardVector();
	}
	if (Direction.IsNearlyZero())
	{
		Direction = FVector::ForwardVector;
	}

	return Direction.GetSafeNormal();
}

FEnhancedProjectileSpawnContext MergeContextWithSource(const FEnhancedProjectileSpawnContext& Context, USceneComponent* SourceComponent, FName SocketName)
{
	FEnhancedProjectileSpawnContext MergedContext = Context;
	if (SourceComponent)
	{
		MergedContext.SourceComponent = SourceComponent;
		MergedContext.SourceSocketName = SocketName;
		MergedContext.SourceObject = SourceComponent;
		if (!MergedContext.OwnerActor)
		{
			MergedContext.OwnerActor = SourceComponent->GetOwner();
		}
		if (!MergedContext.InstigatorPawn)
		{
			MergedContext.InstigatorPawn = Cast<APawn>(MergedContext.OwnerActor);
		}
	}
	return MergedContext;
}

void ApplyContextLinksToProjectile(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnContext& Context, bool bSetProjectileSource, bool bSetProjectileTarget)
{
	if (!Projectile)
	{
		return;
	}

	if (bSetProjectileSource)
	{
		AActor* SourceActor = Context.SourceComponent ? Context.SourceComponent->GetOwner() : ResolveOwnerActor(Context);
		if (!SourceActor && Context.SourceObject)
		{
			SourceActor = Cast<AActor>(Context.SourceObject);
		}
		Projectile->SetProjectileSource(SourceActor, Context.SourceComponent, Context.SourceSocketName);

		if (Context.bUseSourceTransformOverride && !Context.SourceComponent)
		{
			Projectile->SetActorTransform(Context.SourceTransformOverride);
			Projectile->CaptureCurrentTransformAsSource();
		}
	}

	if (bSetProjectileTarget)
	{
		Projectile->SetCurrentTarget(Context.TargetActor, Context.TargetComponent);
	}
}

UEnhancedProjectileSpawnContextComponent* FindOrCreateContextComponent(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}

	if (UEnhancedProjectileSpawnContextComponent* ExistingComponent = Actor->FindComponentByClass<UEnhancedProjectileSpawnContextComponent>())
	{
		return ExistingComponent;
	}

	UEnhancedProjectileSpawnContextComponent* NewComponent = NewObject<UEnhancedProjectileSpawnContextComponent>(Actor, UEnhancedProjectileSpawnContextComponent::StaticClass(), TEXT("ProjectileSpawnContext"));
	if (!NewComponent)
	{
		return nullptr;
	}

	Actor->AddInstanceComponent(NewComponent);
	NewComponent->RegisterComponent();
	return NewComponent;
}

bool HasReplicableContextPayload(const FEnhancedProjectileSpawnContext& Context)
{
	return Context.OwnerActor
		|| Context.OwnerCharacter
		|| Context.InstigatorPawn
		|| Context.WeaponActor
		|| Context.SourceComponent
		|| !Context.SourceSocketName.IsNone()
		|| Context.bUseSourceTransformOverride
		|| Context.TargetActor
		|| Context.TargetComponent
		|| Context.bUseTargetLocationOverride
		|| !Context.SourceTags.IsEmpty()
		|| !Context.PayloadTags.IsEmpty()
		|| !Context.FloatParameters.IsEmpty()
		|| !Context.IntParameters.IsEmpty()
		|| !Context.VectorParameters.IsEmpty()
		|| !Context.NameParameters.IsEmpty()
		|| !Context.ObjectParameters.IsEmpty();
}

bool ShouldReplicateContextPayload(const FEnhancedProjectileSpawnContext& Context, EEnhancedProjectileContextReplicationMode ReplicationMode)
{
	return ReplicationMode != EEnhancedProjectileContextReplicationMode::None && HasReplicableContextPayload(Context);
}

FEnhancedProjectileReplicatedSpawnContext MakeReplicatedContext(const FEnhancedProjectileSpawnContext& Context, EEnhancedProjectileContextReplicationMode ReplicationMode)
{
	FEnhancedProjectileReplicatedSpawnContext ReplicatedContext;
	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::None)
	{
		return ReplicatedContext;
	}

	ReplicatedContext.OwnerActor = Context.OwnerActor;
	ReplicatedContext.OwnerCharacter = Context.OwnerCharacter;
	ReplicatedContext.InstigatorPawn = Context.InstigatorPawn;
	ReplicatedContext.WeaponActor = Context.WeaponActor;
	ReplicatedContext.SourceComponent = Context.SourceComponent;
	ReplicatedContext.SourceSocketName = Context.SourceSocketName;
	ReplicatedContext.bUseSourceTransformOverride = Context.bUseSourceTransformOverride;
	ReplicatedContext.SourceTransformOverride = Context.SourceTransformOverride;
	ReplicatedContext.TargetActor = Context.TargetActor;
	ReplicatedContext.TargetComponent = Context.TargetComponent;
	ReplicatedContext.bUseTargetLocationOverride = Context.bUseTargetLocationOverride;
	ReplicatedContext.TargetLocationOverride = Context.TargetLocationOverride;

	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::TagsAndParameters || ReplicationMode == EEnhancedProjectileContextReplicationMode::Full)
	{
		ReplicatedContext.SourceTags = Context.SourceTags;
		ReplicatedContext.PayloadTags = Context.PayloadTags;

		for (const TPair<FName, float>& Pair : Context.FloatParameters)
		{
			ReplicatedContext.FloatParameters.Add({ Pair.Key, Pair.Value });
		}
		for (const TPair<FName, int32>& Pair : Context.IntParameters)
		{
			ReplicatedContext.IntParameters.Add({ Pair.Key, Pair.Value });
		}
		for (const TPair<FName, FVector>& Pair : Context.VectorParameters)
		{
			ReplicatedContext.VectorParameters.Add({ Pair.Key, Pair.Value });
		}
		for (const TPair<FName, FName>& Pair : Context.NameParameters)
		{
			ReplicatedContext.NameParameters.Add({ Pair.Key, Pair.Value });
		}
	}

	if (ReplicationMode == EEnhancedProjectileContextReplicationMode::Full)
	{
		for (const TPair<FName, TObjectPtr<UObject>>& Pair : Context.ObjectParameters)
		{
			ReplicatedContext.ObjectParameters.Add({ Pair.Key, Pair.Value });
		}
	}

	return ReplicatedContext;
}

void ApplyReplicatedContextToContext(const FEnhancedProjectileReplicatedSpawnContext& ReplicatedContext, FEnhancedProjectileSpawnContext& Context)
{
	Context.OwnerActor = ReplicatedContext.OwnerActor;
	Context.OwnerCharacter = ReplicatedContext.OwnerCharacter;
	Context.InstigatorPawn = ReplicatedContext.InstigatorPawn;
	Context.WeaponActor = ReplicatedContext.WeaponActor;
	Context.SourceComponent = ReplicatedContext.SourceComponent;
	Context.SourceSocketName = ReplicatedContext.SourceSocketName;
	Context.bUseSourceTransformOverride = ReplicatedContext.bUseSourceTransformOverride;
	Context.SourceTransformOverride = ReplicatedContext.SourceTransformOverride;
	Context.TargetActor = ReplicatedContext.TargetActor;
	Context.TargetComponent = ReplicatedContext.TargetComponent;
	Context.bUseTargetLocationOverride = ReplicatedContext.bUseTargetLocationOverride;
	Context.TargetLocationOverride = ReplicatedContext.TargetLocationOverride;
	Context.SourceTags = ReplicatedContext.SourceTags;
	Context.PayloadTags = ReplicatedContext.PayloadTags;
	Context.FloatParameters.Reset();
	Context.IntParameters.Reset();
	Context.VectorParameters.Reset();
	Context.NameParameters.Reset();
	Context.ObjectParameters.Reset();

	for (const FEnhancedProjectileFloatParameter& Parameter : ReplicatedContext.FloatParameters)
	{
		if (!Parameter.Key.IsNone())
		{
			Context.FloatParameters.Add(Parameter.Key, Parameter.Value);
		}
	}
	for (const FEnhancedProjectileIntParameter& Parameter : ReplicatedContext.IntParameters)
	{
		if (!Parameter.Key.IsNone())
		{
			Context.IntParameters.Add(Parameter.Key, Parameter.Value);
		}
	}
	for (const FEnhancedProjectileVectorParameter& Parameter : ReplicatedContext.VectorParameters)
	{
		if (!Parameter.Key.IsNone())
		{
			Context.VectorParameters.Add(Parameter.Key, Parameter.Value);
		}
	}
	for (const FEnhancedProjectileNameParameter& Parameter : ReplicatedContext.NameParameters)
	{
		if (!Parameter.Key.IsNone())
		{
			Context.NameParameters.Add(Parameter.Key, Parameter.Value);
		}
	}
	for (const FEnhancedProjectileObjectParameter& Parameter : ReplicatedContext.ObjectParameters)
	{
		if (!Parameter.Key.IsNone())
		{
			Context.ObjectParameters.Add(Parameter.Key, Parameter.Value);
		}
	}
}

FEnhancedProjectileSpawnResult MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason Reason, const TCHAR* Message, const FTransform& Transform)
{
	FEnhancedProjectileSpawnResult Result;
	Result.bSuccess = false;
	Result.FailureReason = Reason;
	Result.FailureMessage = FText::FromString(Message);
	Result.ResolvedTransform = Transform;
	Result.ResolvedDirection = Transform.GetRotation().GetForwardVector();
	return Result;
}

void ApplySourceAdapter(const UEnhancedProjectileDefinition* Definition, FEnhancedProjectileSpawnContext& Context, const FEnhancedProjectileSpawnOptions& Options)
{
	UObject* SourceAdapterObject = Options.SourceAdapterObject;
	if (!SourceAdapterObject && Options.SourceAdapterClass && Options.SourceAdapterClass->ImplementsInterface(UEnhancedProjectileSourceAdapter::StaticClass()))
	{
		SourceAdapterObject = NewObject<UObject>(GetTransientPackage(), Options.SourceAdapterClass);
	}

	if (!SourceAdapterObject || !SourceAdapterObject->GetClass()->ImplementsInterface(UEnhancedProjectileSourceAdapter::StaticClass()))
	{
		return;
	}

	IEnhancedProjectileSourceAdapter::Execute_BuildProjectileSpawnContext(
		SourceAdapterObject,
		Definition,
		ResolveOwnerActor(Context),
		Context.SourceObject ? Context.SourceObject.Get() : Cast<UObject>(Context.WeaponActor.Get()),
		Context);
}

void ApplyMovementOverrides(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnOptions& Options)
{
	if (!Projectile)
	{
		return;
	}

	UEnhancedProjectileMovementComponent* MovementComponent = Projectile->GetProjectileMovementComponent();
	if (!MovementComponent)
	{
		return;
	}

	if (Options.bOverrideInitialSpeed)
	{
		MovementComponent->InitialSpeed = FMath::Max(0.0f, Options.InitialSpeed);
	}

	if (Options.bOverrideMaxSpeed)
	{
		MovementComponent->RequestMaxSpeed(FMath::Max(0.0f, Options.MaxSpeed));
	}
	else if (Options.bOverrideInitialSpeed && MovementComponent->MaxSpeed > 0.0f && MovementComponent->MaxSpeed < Options.InitialSpeed)
	{
		MovementComponent->RequestMaxSpeed(Options.InitialSpeed);
	}

	if (Options.bOverrideGravityScale)
	{
		MovementComponent->RequestGravityScale(Options.GravityScale);
	}

	if (Options.bOverrideVelocity)
	{
		MovementComponent->RequestVelocityOverride(Options.InitialVelocity);
	}
	else if (Options.bOverrideInitialSpeed)
	{
		MovementComponent->RequestVelocityOverride(Projectile->GetActorForwardVector() * FMath::Max(0.0f, Options.InitialSpeed));
	}

	if (Options.bDisableMovementAfterSpawn)
	{
		MovementComponent->RequestVelocityOverride(FVector::ZeroVector);
		MovementComponent->SetSimulationEnabled(false);
	}

	MovementComponent->UpdateTickRegistration();
}

void ApplyHomingTarget(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnContext& Context, const FEnhancedProjectileSpawnOptions& Options)
{
	if (!Projectile || !Options.bTargetBecomesHomingTarget)
	{
		return;
	}

	USceneComponent* TargetComponent = Context.TargetComponent;
	if (!TargetComponent && Context.TargetActor)
	{
		TargetComponent = Context.TargetActor->GetRootComponent();
	}
	if (!TargetComponent)
	{
		return;
	}

	if (UEnhancedProjectileMovementComponent* MovementComponent = Projectile->GetProjectileMovementComponent())
	{
		const float HomingAcceleration = Options.HomingAccelerationOverride > 0.0f
			? Options.HomingAccelerationOverride
			: MovementComponent->HomingAccelerationMagnitude;
		MovementComponent->RequestHomingTarget(TargetComponent, HomingAcceleration);
	}
}

void ApplyCollisionIgnores(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnContext& Context, const FEnhancedProjectileSpawnOptions& Options)
{
	if (!Projectile)
	{
		return;
	}

	TArray<AActor*> ActorsToIgnore;
	auto AddUniqueActor = [&ActorsToIgnore](AActor* Actor)
	{
		if (Actor)
		{
			ActorsToIgnore.AddUnique(Actor);
		}
	};

	AddUniqueActor(Context.OwnerActor);
	AddUniqueActor(Context.OwnerCharacter);
	AddUniqueActor(Context.WeaponActor);
	AddUniqueActor(Context.SourceComponent ? Context.SourceComponent->GetOwner() : nullptr);

	UPrimitiveComponent* ProjectilePrimitive = Cast<UPrimitiveComponent>(Projectile->GetCollisionComponent());
	for (AActor* ActorToIgnore : ActorsToIgnore)
	{
		if (Options.bProjectileIgnoresOwner && ProjectilePrimitive)
		{
			ProjectilePrimitive->IgnoreActorWhenMoving(ActorToIgnore, true);
		}

		if (Options.bOwnerIgnoresProjectile)
		{
			if (UPrimitiveComponent* OwnerPrimitive = Cast<UPrimitiveComponent>(ActorToIgnore->GetRootComponent()))
			{
				OwnerPrimitive->IgnoreActorWhenMoving(Projectile, true);
			}
		}
	}
}

TSubclassOf<AEnhancedProjectileBase> ResolveProjectileClass(const UEnhancedProjectileDefinition* Definition, const FEnhancedProjectileSpawnOptions& Options)
{
	if (Options.ProjectileClass)
	{
		return Options.ProjectileClass;
	}
	if (Definition && Definition->DefaultProjectileClass)
	{
		return Definition->DefaultProjectileClass;
	}
	return AEnhancedProjectileBase::StaticClass();
}
}

UEnhancedProjectileSpawnContextComponent::UEnhancedProjectileSpawnContextComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UEnhancedProjectileSpawnContextComponent::SetContext(const FEnhancedProjectileSpawnContext& InContext)
{
	Context = InContext;
	SetIsReplicated(ShouldReplicateContextPayload(Context, ReplicationMode));
	RefreshReplicatedContext();
}

void UEnhancedProjectileSpawnContextComponent::SetContextReplicationMode(EEnhancedProjectileContextReplicationMode NewReplicationMode)
{
	ReplicationMode = NewReplicationMode;
	SetIsReplicated(ShouldReplicateContextPayload(Context, ReplicationMode));
	RefreshReplicatedContext();
}

AActor* UEnhancedProjectileSpawnContextComponent::GetContextOwnerActor() const
{
	return Context.OwnerActor ? Context.OwnerActor.Get() : Context.OwnerCharacter.Get();
}

ACharacter* UEnhancedProjectileSpawnContextComponent::GetContextOwnerCharacter() const
{
	return Context.OwnerCharacter;
}

AActor* UEnhancedProjectileSpawnContextComponent::GetContextWeaponActor() const
{
	return Context.WeaponActor;
}

bool UEnhancedProjectileSpawnContextComponent::GetFloatParameter(FName Key, float& OutValue) const
{
	if (const float* Value = Context.FloatParameters.Find(Key))
	{
		OutValue = *Value;
		return true;
	}
	return false;
}

bool UEnhancedProjectileSpawnContextComponent::GetIntParameter(FName Key, int32& OutValue) const
{
	if (const int32* Value = Context.IntParameters.Find(Key))
	{
		OutValue = *Value;
		return true;
	}
	return false;
}

bool UEnhancedProjectileSpawnContextComponent::GetVectorParameter(FName Key, FVector& OutValue) const
{
	if (const FVector* Value = Context.VectorParameters.Find(Key))
	{
		OutValue = *Value;
		return true;
	}
	return false;
}

bool UEnhancedProjectileSpawnContextComponent::GetNameParameter(FName Key, FName& OutValue) const
{
	if (const FName* Value = Context.NameParameters.Find(Key))
	{
		OutValue = *Value;
		return true;
	}
	return false;
}

bool UEnhancedProjectileSpawnContextComponent::GetObjectParameter(FName Key, UObject*& OutValue) const
{
	if (const TObjectPtr<UObject>* Value = Context.ObjectParameters.Find(Key))
	{
		OutValue = Value->Get();
		return true;
	}
	return false;
}

bool UEnhancedProjectileSpawnContextComponent::HasPayloadTag(FGameplayTag Tag, bool bExactMatch) const
{
	return bExactMatch ? Context.PayloadTags.HasTagExact(Tag) : Context.PayloadTags.HasTag(Tag);
}

bool UEnhancedProjectileSpawnContextComponent::HasSourceTag(FGameplayTag Tag, bool bExactMatch) const
{
	return bExactMatch ? Context.SourceTags.HasTagExact(Tag) : Context.SourceTags.HasTag(Tag);
}

void UEnhancedProjectileSpawnContextComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ReplicatedContext);
}

void UEnhancedProjectileSpawnContextComponent::OnRep_ReplicatedContext()
{
	ApplyReplicatedContext();
}

void UEnhancedProjectileSpawnContextComponent::RefreshReplicatedContext()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (!ShouldReplicateContextPayload(Context, ReplicationMode))
		{
			ReplicatedContext = FEnhancedProjectileReplicatedSpawnContext();
			return;
		}

		ReplicatedContext = MakeReplicatedContext(Context, ReplicationMode);
	}
}

void UEnhancedProjectileSpawnContextComponent::ApplyReplicatedContext()
{
	ApplyReplicatedContextToContext(ReplicatedContext, Context);
}

FEnhancedProjectileSpawnContext UEnhancedProjectileLibrary::MakeProjectileSpawnContext(
	AActor* OwnerActor,
	ACharacter* OwnerCharacter,
	AActor* WeaponActor,
	USceneComponent* SourceComponent,
	FName SourceSocketName,
	AActor* TargetActor,
	const FGameplayTagContainer& SourceTags,
	const FGameplayTagContainer& PayloadTags)
{
	FEnhancedProjectileSpawnContext Context;
	Context.OwnerActor = OwnerActor ? OwnerActor : OwnerCharacter;
	Context.OwnerCharacter = OwnerCharacter;
	Context.InstigatorPawn = OwnerCharacter ? Cast<APawn>(OwnerCharacter) : Cast<APawn>(OwnerActor);
	Context.WeaponActor = WeaponActor;
	Context.SourceObject = SourceComponent ? Cast<UObject>(SourceComponent) : Cast<UObject>(WeaponActor);
	Context.SourceComponent = SourceComponent;
	Context.SourceSocketName = SourceSocketName;
	Context.TargetActor = TargetActor;
	Context.SourceTags = SourceTags;
	Context.PayloadTags = PayloadTags;
	return Context;
}

FEnhancedProjectileSpawnContext UEnhancedProjectileLibrary::MakeProjectileSpawnContextFromOwnerWeapon(
	ACharacter* OwnerCharacter,
	AActor* WeaponActor,
	FName WeaponSocketName,
	AActor* TargetActor,
	const FGameplayTagContainer& SourceTags,
	const FGameplayTagContainer& PayloadTags)
{
	USceneComponent* SourceComponent = FindBestSourceComponent(WeaponActor, WeaponSocketName);
	FEnhancedProjectileSpawnContext Context = MakeProjectileSpawnContext(
		OwnerCharacter,
		OwnerCharacter,
		WeaponActor,
		SourceComponent,
		WeaponSocketName,
		TargetActor,
		SourceTags,
		PayloadTags);
	Context.SourceObject = WeaponActor ? Cast<UObject>(WeaponActor) : Cast<UObject>(OwnerCharacter);
	return Context;
}

void UEnhancedProjectileLibrary::SetProjectileContextSourceTransform(FEnhancedProjectileSpawnContext& Context, const FTransform& SourceTransform)
{
	Context.SourceTransformOverride = SourceTransform;
	Context.bUseSourceTransformOverride = true;
}

void UEnhancedProjectileLibrary::SetProjectileContextTargetLocation(FEnhancedProjectileSpawnContext& Context, FVector TargetLocation)
{
	Context.TargetLocationOverride = TargetLocation;
	Context.bUseTargetLocationOverride = true;
}

void UEnhancedProjectileLibrary::SetProjectileContextFloat(FEnhancedProjectileSpawnContext& Context, FName Key, float Value)
{
	if (!Key.IsNone())
	{
		Context.FloatParameters.Add(Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileContextInt(FEnhancedProjectileSpawnContext& Context, FName Key, int32 Value)
{
	if (!Key.IsNone())
	{
		Context.IntParameters.Add(Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileContextVector(FEnhancedProjectileSpawnContext& Context, FName Key, FVector Value)
{
	if (!Key.IsNone())
	{
		Context.VectorParameters.Add(Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileContextName(FEnhancedProjectileSpawnContext& Context, FName Key, FName Value)
{
	if (!Key.IsNone())
	{
		Context.NameParameters.Add(Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileContextObject(FEnhancedProjectileSpawnContext& Context, FName Key, UObject* Value)
{
	if (!Key.IsNone())
	{
		Context.ObjectParameters.Add(Key, Value);
	}
}

bool UEnhancedProjectileLibrary::GetProjectileContextSourceTransform(const FEnhancedProjectileSpawnContext& Context, FTransform& OutTransform)
{
	return ResolveSourceTransform(Context, OutTransform);
}

bool UEnhancedProjectileLibrary::GetProjectileContextTargetLocation(const FEnhancedProjectileSpawnContext& Context, FVector& OutLocation)
{
	return ResolveTargetLocation(Context, OutLocation);
}

FTransform UEnhancedProjectileLibrary::MakeProjectileSpawnTransformFromComponent(USceneComponent* SourceComponent, FName SocketName, FVector LocalOffset, FRotator RotationOffset)
{
	if (!SourceComponent)
	{
		return FTransform(RotationOffset, LocalOffset);
	}

	FTransform SourceTransform = GetComponentOrSocketTransform(SourceComponent, SocketName);
	SourceTransform.SetLocation(SourceTransform.GetLocation() + SourceTransform.TransformVectorNoScale(LocalOffset));
	SourceTransform.SetRotation((SourceTransform.GetRotation().Rotator() + RotationOffset).Quaternion());
	return SourceTransform;
}

FTransform UEnhancedProjectileLibrary::MakeProjectileAimTransform(FVector SourceLocation, FVector TargetLocation, FRotator RotationOffset)
{
	const FVector Direction = (TargetLocation - SourceLocation).GetSafeNormal();
	const FRotator Rotation = (!Direction.IsNearlyZero() ? Direction.Rotation() : FRotator::ZeroRotator) + RotationOffset;
	return FTransform(Rotation, SourceLocation);
}

FTransform UEnhancedProjectileLibrary::ResolveProjectileSpawnTransform(
	const FEnhancedProjectileSpawnContext& Context,
	FTransform FallbackTransform,
	EEnhancedProjectileSpawnDirectionMode DirectionMode,
	FVector ExplicitDirection,
	FVector ExplicitTargetLocation,
	FVector LocalOffset,
	FRotator RotationOffset)
{
	FTransform BaseTransform = FallbackTransform;
	ResolveSourceTransform(Context, BaseTransform);

	BaseTransform.SetLocation(BaseTransform.GetLocation() + BaseTransform.TransformVectorNoScale(LocalOffset));
	const FVector Direction = ResolveDirection(Context, BaseTransform, DirectionMode, ExplicitDirection, ExplicitTargetLocation);
	BaseTransform.SetRotation((Direction.Rotation() + RotationOffset).Quaternion());
	return BaseTransform;
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectile(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	const FTransform& SpawnTransform,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	return SpawnEnhancedProjectileResult(WorldContextObject, Definition, SpawnTransform, Context, Options).Projectile;
}

FEnhancedProjectileSpawnResult UEnhancedProjectileLibrary::SpawnEnhancedProjectileResult(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	const FTransform& SpawnTransform,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	UWorld* World = ResolveWorld(WorldContextObject);
	if (!World)
	{
		return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::InvalidWorld, TEXT("Invalid world context."), SpawnTransform);
	}

	if (!Definition && !Options.ProjectileClass)
	{
		return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::InvalidDefinition, TEXT("Missing projectile definition and projectile class."), SpawnTransform);
	}

	FEnhancedProjectileSpawnContext ResolvedContext = Context;
	ApplySourceAdapter(Definition, ResolvedContext, Options);

	AActor* OwnerActor = ResolveOwnerActor(ResolvedContext);
	APawn* InstigatorPawn = ResolveInstigatorPawn(ResolvedContext, OwnerActor);
	const TSubclassOf<AEnhancedProjectileBase> ProjectileClass = ResolveProjectileClass(Definition, Options);
	if (!ProjectileClass)
	{
		return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::InvalidProjectileClass, TEXT("Invalid projectile class."), SpawnTransform);
	}

	const EEnhancedProjectileNetworkPolicy NetworkPolicy = Definition ? Definition->NetworkPolicy : EEnhancedProjectileNetworkPolicy::ServerAuthority;
	const bool bClientSideAllowed = NetworkPolicy == EEnhancedProjectileNetworkPolicy::ClientPredicted || NetworkPolicy == EEnhancedProjectileNetworkPolicy::LocalOnly;
	if (World->GetNetMode() == NM_Client && !bClientSideAllowed)
	{
		return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::ClientAuthorityBlocked, TEXT("Client cannot spawn a server-authority projectile."), SpawnTransform);
	}

	bool bFromPool = false;
	AEnhancedProjectileBase* Projectile = nullptr;
	if (Options.bUseProjectilePool || (Definition && Definition->bEnablePoolingByDefault))
	{
		if (UEnhancedProjectilePoolSubsystem* PoolSubsystem = World->GetSubsystem<UEnhancedProjectilePoolSubsystem>())
		{
			FEnhancedProjectilePoolRequest PoolRequest;
			PoolRequest.ProjectileClass = ProjectileClass;
			PoolRequest.Definition = Definition;
			PoolRequest.PoolName = Options.PoolName != NAME_None ? Options.PoolName : (Definition ? Definition->DefaultPoolName : NAME_None);
			PoolRequest.MaxPoolSize = Options.MaxPoolSize > 0 ? Options.MaxPoolSize : (Definition ? Definition->DefaultPoolSize : 30);
			PoolRequest.CollisionHandling = Options.CollisionHandling;
			PoolRequest.bAllowClientSideAcquire = bClientSideAllowed;
			Projectile = PoolSubsystem->AcquireProjectileDeferred(PoolRequest, SpawnTransform, OwnerActor, InstigatorPawn, bFromPool);
			if (!Projectile)
			{
				return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::PoolAcquireFailed, TEXT("Projectile pool could not provide an actor."), SpawnTransform);
			}
		}
	}

	if (!Projectile)
	{
		Projectile = World->SpawnActorDeferred<AEnhancedProjectileBase>(
			ProjectileClass,
			SpawnTransform,
			OwnerActor,
			InstigatorPawn,
			Options.CollisionHandling);
	}
	if (!Projectile)
	{
		return MakeSpawnFailure(EEnhancedProjectileSpawnFailureReason::SpawnFailed, TEXT("Failed to spawn projectile actor."), SpawnTransform);
	}

	Projectile->SetOwner(OwnerActor);
	if (Options.bApplyDefinition)
	{
		Projectile->ProjectileDefinition = Definition;
	}
	if (Options.StateTreeOverride)
	{
		Projectile->StateTreeAsset = Options.StateTreeOverride;
	}

	if (Options.bAttachContextComponent)
	{
		ApplyProjectileSpawnContextWithReplication(Projectile, ResolvedContext, Definition ? Definition->ContextReplicationMode : Options.ContextReplicationMode, Options.bSetProjectileSource, Options.bSetProjectileTarget);
	}
	else
	{
		ApplyContextLinksToProjectile(Projectile, ResolvedContext, Options.bSetProjectileSource, Options.bSetProjectileTarget);
	}

	if (!bFromPool)
	{
		Projectile->FinishSpawning(SpawnTransform);
	}
	else if (Options.bApplyDefinition && Definition)
	{
		Projectile->ApplyDefinition(Definition);
	}

	if (!Options.bApplyDefinition)
	{
		Projectile->ProjectileDefinition = Definition;
	}

	if (Options.StateTreeOverride)
	{
		Projectile->StateTreeAsset = Options.StateTreeOverride;
		if (Options.bStartStateTree && Projectile->GetStateTreeComponent())
		{
			Projectile->GetStateTreeComponent()->SetProjectileStateTree(Options.StateTreeOverride);
		}
	}

	if (!Options.bStartStateTree && Projectile->GetStateTreeComponent() && Projectile->GetStateTreeComponent()->IsRunning())
	{
		Projectile->GetStateTreeComponent()->StopLogic(TEXT("Spawned with bStartStateTree disabled"));
	}

	ApplyMovementOverrides(Projectile, Options);
	ApplyHomingTarget(Projectile, ResolvedContext, Options);
	ApplyCollisionIgnores(Projectile, ResolvedContext, Options);

	if (Options.bForceArmAfterSpawn)
	{
		Projectile->ArmProjectile();
	}

	FEnhancedProjectileSpawnResult Result;
	Result.bSuccess = true;
	Result.FailureReason = EEnhancedProjectileSpawnFailureReason::None;
	Result.Projectile = Projectile;
	Result.ContextComponent = GetProjectileSpawnContextComponent(Projectile);
	Result.AppliedDefinition = Definition;
	Result.ResolvedTransform = SpawnTransform;
	Result.ResolvedDirection = SpawnTransform.GetRotation().GetForwardVector();
	Result.bFromPool = bFromPool;
	return Result;
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileWithDirection(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	FVector Location,
	FVector Direction,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	Direction = Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = FVector::ForwardVector;
	}
	const FTransform SpawnTransform(Direction.Rotation(), Location);
	return SpawnEnhancedProjectile(WorldContextObject, Definition, SpawnTransform, Context, Options);
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromComponent(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	USceneComponent* SourceComponent,
	FName SocketName,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	FEnhancedProjectileSpawnContext MergedContext = MergeContextWithSource(Context, SourceComponent, SocketName);
	const FTransform SourceTransform = MakeProjectileSpawnTransformFromComponent(SourceComponent, SocketName, FVector::ZeroVector, FRotator::ZeroRotator);
	return SpawnEnhancedProjectile(WorldContextObject, Definition, SourceTransform, MergedContext, Options);
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromActor(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	AActor* SourceActor,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	FEnhancedProjectileSpawnContext MergedContext = Context;
	if (SourceActor)
	{
		MergedContext.OwnerActor = MergedContext.OwnerActor ? MergedContext.OwnerActor.Get() : SourceActor;
		MergedContext.SourceObject = SourceActor;
		MergedContext.SourceComponent = SourceActor->GetRootComponent();
		if (!MergedContext.InstigatorPawn)
		{
			MergedContext.InstigatorPawn = Cast<APawn>(SourceActor);
		}
	}

	const FTransform SpawnTransform = SourceActor ? SourceActor->GetActorTransform() : FTransform::Identity;
	return SpawnEnhancedProjectile(WorldContextObject, Definition, SpawnTransform, MergedContext, Options);
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromOwnerWeapon(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	ACharacter* OwnerCharacter,
	AActor* WeaponActor,
	FName WeaponSocketName,
	AActor* TargetActor,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	FEnhancedProjectileSpawnContext MergedContext = Context;
	MergedContext.OwnerCharacter = OwnerCharacter ? OwnerCharacter : MergedContext.OwnerCharacter.Get();
	MergedContext.OwnerActor = MergedContext.OwnerActor ? MergedContext.OwnerActor.Get() : OwnerCharacter;
	MergedContext.InstigatorPawn = MergedContext.InstigatorPawn ? MergedContext.InstigatorPawn.Get() : OwnerCharacter;
	MergedContext.WeaponActor = WeaponActor ? WeaponActor : MergedContext.WeaponActor.Get();
	MergedContext.SourceObject = MergedContext.WeaponActor ? Cast<UObject>(MergedContext.WeaponActor.Get()) : Cast<UObject>(OwnerCharacter);
	MergedContext.SourceComponent = FindBestSourceComponent(MergedContext.WeaponActor, WeaponSocketName);
	MergedContext.SourceSocketName = WeaponSocketName;
	MergedContext.TargetActor = TargetActor ? TargetActor : MergedContext.TargetActor.Get();

	FTransform SpawnTransform;
	if (!ResolveSourceTransform(MergedContext, SpawnTransform))
	{
		SpawnTransform = OwnerCharacter ? OwnerCharacter->GetActorTransform() : FTransform::Identity;
	}

	const EEnhancedProjectileSpawnDirectionMode DirectionMode = MergedContext.TargetActor || MergedContext.TargetComponent || MergedContext.bUseTargetLocationOverride
		? EEnhancedProjectileSpawnDirectionMode::TargetActor
		: EEnhancedProjectileSpawnDirectionMode::SourceForward;
	SpawnTransform = ResolveProjectileSpawnTransform(MergedContext, SpawnTransform, DirectionMode, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FRotator::ZeroRotator);
	return SpawnEnhancedProjectile(WorldContextObject, Definition, SpawnTransform, MergedContext, Options);
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileAtTarget(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	USceneComponent* SourceComponent,
	FName SocketName,
	AActor* TargetActor,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	FEnhancedProjectileSpawnContext MergedContext = MergeContextWithSource(Context, SourceComponent, SocketName);
	MergedContext.TargetActor = TargetActor ? TargetActor : MergedContext.TargetActor.Get();

	FTransform SourceTransform = MakeProjectileSpawnTransformFromComponent(SourceComponent, SocketName, FVector::ZeroVector, FRotator::ZeroRotator);
	SourceTransform = ResolveProjectileSpawnTransform(
		MergedContext,
		SourceTransform,
		EEnhancedProjectileSpawnDirectionMode::TargetActor,
		FVector::ZeroVector,
		FVector::ZeroVector,
		FVector::ZeroVector,
		FRotator::ZeroRotator);
	return SpawnEnhancedProjectile(WorldContextObject, Definition, SourceTransform, MergedContext, Options);
}

TArray<AEnhancedProjectileBase*> UEnhancedProjectileLibrary::SpawnEnhancedProjectileSpread(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	const FTransform& CenterTransform,
	int32 Count,
	float HorizontalSpreadDegrees,
	float VerticalSpreadDegrees,
	bool bRandomize,
	int32 RandomSeed,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	TArray<AEnhancedProjectileBase*> SpawnedProjectiles;
	if (Count <= 0)
	{
		return SpawnedProjectiles;
	}

	SpawnedProjectiles.Reserve(Count);
	FRandomStream RandomStream(RandomSeed != 0 ? RandomSeed : FMath::Rand());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		float Yaw = 0.0f;
		float Pitch = 0.0f;
		if (bRandomize)
		{
			Yaw = RandomStream.FRandRange(-HorizontalSpreadDegrees * 0.5f, HorizontalSpreadDegrees * 0.5f);
			Pitch = RandomStream.FRandRange(-VerticalSpreadDegrees * 0.5f, VerticalSpreadDegrees * 0.5f);
		}
		else if (Count > 1)
		{
			const float Alpha = static_cast<float>(Index) / static_cast<float>(Count - 1);
			Yaw = FMath::Lerp(-HorizontalSpreadDegrees * 0.5f, HorizontalSpreadDegrees * 0.5f, Alpha);
		}

		const FRotator OffsetRotation(Pitch, Yaw, 0.0f);
		const FVector Direction = OffsetRotation.RotateVector(CenterTransform.GetRotation().GetForwardVector()).GetSafeNormal();
		const FTransform SpawnTransform(Direction.Rotation(), CenterTransform.GetLocation(), CenterTransform.GetScale3D());
		if (AEnhancedProjectileBase* SpawnedProjectile = SpawnEnhancedProjectile(WorldContextObject, Definition, SpawnTransform, Context, Options))
		{
			SpawnedProjectiles.Add(SpawnedProjectile);
		}
	}

	return SpawnedProjectiles;
}

TArray<AEnhancedProjectileBase*> UEnhancedProjectileLibrary::SpawnEnhancedProjectileRadialBurst(
	const UObject* WorldContextObject,
	const UEnhancedProjectileDefinition* Definition,
	FVector Origin,
	int32 Count,
	float PitchDegrees,
	float StartYawDegrees,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	TArray<AEnhancedProjectileBase*> SpawnedProjectiles;
	if (Count <= 0)
	{
		return SpawnedProjectiles;
	}

	SpawnedProjectiles.Reserve(Count);
	const float YawStep = 360.0f / static_cast<float>(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FRotator Rotation(PitchDegrees, StartYawDegrees + YawStep * static_cast<float>(Index), 0.0f);
		const FTransform SpawnTransform(Rotation, Origin);
		if (AEnhancedProjectileBase* SpawnedProjectile = SpawnEnhancedProjectile(WorldContextObject, Definition, SpawnTransform, Context, Options))
		{
			SpawnedProjectiles.Add(SpawnedProjectile);
		}
	}

	return SpawnedProjectiles;
}

AEnhancedProjectileBase* UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromSpawnInfo(
	const UObject* WorldContextObject,
	const FEnhancedProjectileSpawnInfo& SpawnInfo,
	const FTransform& SpawnTransform,
	const FEnhancedProjectileSpawnContext& Context,
	const FEnhancedProjectileSpawnOptions& Options)
{
	FEnhancedProjectileSpawnOptions ResolvedOptions = Options;
	if (!ResolvedOptions.ProjectileClass && SpawnInfo.ProjectileClass)
	{
		ResolvedOptions.ProjectileClass = SpawnInfo.ProjectileClass;
	}
	ResolvedOptions.CollisionHandling = SpawnInfo.CollisionHandling;
	if (SpawnInfo.bOverrideInitialSpeed)
	{
		ResolvedOptions.bOverrideInitialSpeed = true;
		ResolvedOptions.InitialSpeed = SpawnInfo.InitialSpeed;
	}

	return SpawnEnhancedProjectile(WorldContextObject, SpawnInfo.ProjectileDefinition, SpawnTransform, Context, ResolvedOptions);
}

UEnhancedProjectileSpawnContextComponent* UEnhancedProjectileLibrary::ApplyProjectileSpawnContext(
	AEnhancedProjectileBase* Projectile,
	const FEnhancedProjectileSpawnContext& Context,
	bool bSetProjectileSource,
	bool bSetProjectileTarget)
{
	return ApplyProjectileSpawnContextWithReplication(Projectile, Context, EEnhancedProjectileContextReplicationMode::Minimal, bSetProjectileSource, bSetProjectileTarget);
}

UEnhancedProjectileSpawnContextComponent* UEnhancedProjectileLibrary::ApplyProjectileSpawnContextWithReplication(
	AEnhancedProjectileBase* Projectile,
	const FEnhancedProjectileSpawnContext& Context,
	EEnhancedProjectileContextReplicationMode ReplicationMode,
	bool bSetProjectileSource,
	bool bSetProjectileTarget)
{
	if (!Projectile)
	{
		return nullptr;
	}

	UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(Projectile);
	if (ContextComponent)
	{
		ContextComponent->SetContextReplicationMode(ReplicationMode);
		ContextComponent->SetContext(Context);
	}

	ApplyContextLinksToProjectile(Projectile, Context, bSetProjectileSource, bSetProjectileTarget);
	Projectile->OnSpawnContextApplied.Broadcast(Projectile, ContextComponent);
	return ContextComponent;
}

UEnhancedProjectileSpawnContextComponent* UEnhancedProjectileLibrary::GetProjectileSpawnContextComponent(AActor* ProjectileActor)
{
	return ProjectileActor ? ProjectileActor->FindComponentByClass<UEnhancedProjectileSpawnContextComponent>() : nullptr;
}

bool UEnhancedProjectileLibrary::GetProjectileSpawnContext(AActor* ProjectileActor, FEnhancedProjectileSpawnContext& OutContext)
{
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		OutContext = ContextComponent->Context;
		return true;
	}
	return false;
}

void UEnhancedProjectileLibrary::SetProjectileRuntimeFloat(AActor* ProjectileActor, FName Key, float Value)
{
	if (UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(ProjectileActor))
	{
		SetProjectileContextFloat(ContextComponent->Context, Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileRuntimeInt(AActor* ProjectileActor, FName Key, int32 Value)
{
	if (UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(ProjectileActor))
	{
		SetProjectileContextInt(ContextComponent->Context, Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileRuntimeVector(AActor* ProjectileActor, FName Key, FVector Value)
{
	if (UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(ProjectileActor))
	{
		SetProjectileContextVector(ContextComponent->Context, Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileRuntimeName(AActor* ProjectileActor, FName Key, FName Value)
{
	if (UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(ProjectileActor))
	{
		SetProjectileContextName(ContextComponent->Context, Key, Value);
	}
}

void UEnhancedProjectileLibrary::SetProjectileRuntimeObject(AActor* ProjectileActor, FName Key, UObject* Value)
{
	if (UEnhancedProjectileSpawnContextComponent* ContextComponent = FindOrCreateContextComponent(ProjectileActor))
	{
		SetProjectileContextObject(ContextComponent->Context, Key, Value);
	}
}

float UEnhancedProjectileLibrary::GetProjectileRuntimeFloat(AActor* ProjectileActor, FName Key, float DefaultValue)
{
	float Value = DefaultValue;
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		ContextComponent->GetFloatParameter(Key, Value);
	}
	return Value;
}

int32 UEnhancedProjectileLibrary::GetProjectileRuntimeInt(AActor* ProjectileActor, FName Key, int32 DefaultValue)
{
	int32 Value = DefaultValue;
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		ContextComponent->GetIntParameter(Key, Value);
	}
	return Value;
}

FVector UEnhancedProjectileLibrary::GetProjectileRuntimeVector(AActor* ProjectileActor, FName Key, FVector DefaultValue)
{
	FVector Value = DefaultValue;
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		ContextComponent->GetVectorParameter(Key, Value);
	}
	return Value;
}

FName UEnhancedProjectileLibrary::GetProjectileRuntimeName(AActor* ProjectileActor, FName Key, FName DefaultValue)
{
	FName Value = DefaultValue;
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		ContextComponent->GetNameParameter(Key, Value);
	}
	return Value;
}

UObject* UEnhancedProjectileLibrary::GetProjectileRuntimeObject(AActor* ProjectileActor, FName Key)
{
	UObject* Value = nullptr;
	if (const UEnhancedProjectileSpawnContextComponent* ContextComponent = GetProjectileSpawnContextComponent(ProjectileActor))
	{
		ContextComponent->GetObjectParameter(Key, Value);
	}
	return Value;
}
