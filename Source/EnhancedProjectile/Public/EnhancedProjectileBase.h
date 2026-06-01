// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedProjectileDebugTypes.h"
#include "EnhancedProjectilePredictionTypes.h"
#include "EnhancedProjectileStateTreeComponent.h"
#include "EnhancedProjectileTypes.h"
#include "GameFramework/Actor.h"
#include "StateTreeExecutionContext.h"
#include "EnhancedProjectileBase.generated.h"

class UEnhancedProjectileDefinition;
class UStateTree;
class UEnhancedProjectileMovementComponent;
class UEnhancedProjectileSpawnContextComponent;
class USphereComponent;
class FLifetimeProperty;
class AEnhancedProjectileBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnhancedProjectileImpactSignature, const FEnhancedProjectileImpactResult&, Impact);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnhancedProjectileDamagedSignature, const FEnhancedProjectileDamageEvent&, DamageEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnhancedProjectileHealthChangedSignature, float, OldHealth, float, NewHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnhancedProjectileDecisionResolvedSignature, const FEnhancedProjectilePostHitDecision&, Decision);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnhancedProjectileSimpleSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnhancedProjectileContextAppliedSignature, AEnhancedProjectileBase*, Projectile, UEnhancedProjectileSpawnContextComponent*, ContextComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnhancedProjectilePredictedImpactSubmittedSignature, AEnhancedProjectileBase*, Projectile, const FEnhancedProjectilePredictedImpactReport&, Report);
DECLARE_MULTICAST_DELEGATE_TwoParams(FEnhancedProjectilePostHitDecisionNativeSignature, AEnhancedProjectileBase&, FEnhancedProjectilePostHitDecision&);
DECLARE_DELEGATE_RetVal_OneParam(bool, FEnhancedProjectileDestroyRequestOverride, AEnhancedProjectileBase&);

UCLASS(Blueprintable, BlueprintType)
class ENHANCEDPROJECTILE_API AEnhancedProjectileBase : public AActor
{
	GENERATED_BODY()

public:
	AEnhancedProjectileBase();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void ApplyDefinition(const UEnhancedProjectileDefinition* NewDefinition);

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void ArmProjectile();

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void DetonateProjectile();

	void DetonateProjectileDeferred();

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void ExpireProjectile();

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void SetCurrentTarget(AActor* NewTargetActor, USceneComponent* NewTargetComponent);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Source")
	void SetProjectileSource(AActor* NewSourceActor, USceneComponent* NewSourceComponent, FName NewSourceSocketName = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Source")
	void CaptureCurrentTransformAsSource();

	UFUNCTION(BlueprintCallable, Category = "Projectile|Source")
	bool GetSourceTransform(FTransform& OutTransform, bool bUseLiveSource = true) const;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void ResetImpactState();

	UFUNCTION(BlueprintCallable, Category = "Projectile|Pooling")
	void ResetForReuse();

	UFUNCTION(BlueprintCallable, Category = "Projectile|Pooling")
	void ActivateFromPool(const FTransform& NewTransform, AActor* NewOwner, APawn* NewInstigator);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Pooling")
	void DeactivateForPool();

	UFUNCTION(BlueprintCallable, Category = "Projectile|Health")
	void ApplyProjectileDamage(const FEnhancedProjectileDamageEvent& DamageEvent);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Health")
	void SetProjectileHealth(float NewHealth);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Health")
	void RepairProjectile(float RepairAmount);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Health")
	bool DeflectProjectile(const FVector& Direction, float SpeedScale = 1.0f);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Projectile|Impact")
	void ModifyPostHitDecision(const FEnhancedProjectileImpactResult& Impact, UPARAM(ref) FEnhancedProjectilePostHitDecision& Decision);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Spawn")
	int32 SpawnConfiguredProjectiles(FName SpawnProfileName, const FVector& DirectionOverride = FVector::ZeroVector);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Adapters")
	bool SetDamageAdapter(UObject* NewAdapter);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Adapters")
	bool SetEffectAdapter(UObject* NewAdapter);

	UFUNCTION(BlueprintCallable, Category = "Projectile|Adapters")
	bool SetSurfaceAdapter(UObject* NewAdapter);

	UFUNCTION(BlueprintCallable, Category = "Projectile|FX")
	bool PlayFX(FName FXName) const;

	UFUNCTION(BlueprintCallable, Category = "Projectile|Destroy")
	void SetDestroyReason(EEnhancedProjectileDestroyReason NewReason);

	void SetDestroyReasonIfUnset(EEnhancedProjectileDestroyReason NewReason);

	void RequestDeferredDestroy();

	UFUNCTION(BlueprintPure, Category = "Projectile")
	const UEnhancedProjectileDefinition* GetProjectileDefinition() const { return ProjectileDefinition; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	UEnhancedProjectileMovementComponent* GetProjectileMovementComponent() const { return ProjectileMovementComponent; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	UEnhancedProjectileStateTreeComponent* GetStateTreeComponent() const { return StateTreeComponent; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	UEnhancedProjectileSpawnContextComponent* GetSpawnContextComponent() const { return SpawnContextComponent; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	USphereComponent* GetCollisionComponent() const { return CollisionComponent; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	AActor* GetCurrentTargetActor() const { return CurrentTargetActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	USceneComponent* GetCurrentTargetComponent() const { return CurrentTargetComponent.Get(); }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	float GetDistanceTraveled() const { return DistanceTraveled; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	bool IsArmed() const { return bIsArmed; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	bool HasImpacted() const { return bHasImpacted; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	FEnhancedProjectileImpactResult GetLastImpactResult() const { return LastImpactResult; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	FEnhancedProjectilePostHitDecision GetLastPostHitDecision() const { return LastPostHitDecision; }

	UFUNCTION(BlueprintPure, Category = "Projectile")
	int32 GetBounceCount() const { return BounceCount; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	bool IsProjectileHealthEnabled() const { return bProjectileHealthEnabled; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	int32 GetExternalHitCount() const { return ExternalHitCount; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	bool IsProjectileHealthDepleted() const { return bProjectileHealthEnabled && bProjectileHealthDepleted; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	bool IsProjectileDisabledByHealth() const { return bProjectileDisabledByHealth; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Health")
	FEnhancedProjectileDamageEvent GetLastDamageEvent() const { return LastDamageEvent; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Destroy")
	EEnhancedProjectileDestroyReason GetDestroyReason() const { return DestroyReason; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Pooling")
	bool IsPooledInactive() const { return bPooledInactive; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Pooling")
	FName GetRuntimePoolKey() const { return RuntimePoolKey; }

	void SetRuntimePoolKey(FName NewRuntimePoolKey) { RuntimePoolKey = NewRuntimePoolKey; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Source")
	AActor* GetSourceActor() const { return SourceActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Projectile|Source")
	USceneComponent* GetSourceComponent() const { return SourceComponent.Get(); }

	UFUNCTION(BlueprintPure, Category = "Projectile|Source")
	FName GetSourceSocketName() const { return SourceSocketName; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Source")
	bool HasSourceTransform() const { return bHasSourceTransform; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Adapters")
	UObject* GetDamageAdapter() const { return DamageAdapterObject; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Adapters")
	UObject* GetEffectAdapter() const { return EffectAdapterObject; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Adapters")
	UObject* GetSurfaceAdapter() const { return SurfaceAdapterObject; }

	UFUNCTION(BlueprintPure, Category = "Projectile|Debug")
	FEnhancedProjectileDebugSnapshot GetDebugSnapshot() const;

	UFUNCTION(BlueprintPure, Category = "Projectile|Prediction")
	FEnhancedProjectilePredictedImpactReport BuildPredictedImpactReport() const;

	UFUNCTION(BlueprintCallable, Category = "Projectile|Prediction")
	bool SubmitLastImpactForServerValidation();

	UFUNCTION(BlueprintPure, Category = "Projectile|Prediction")
	bool ShouldSubmitPredictedImpactForValidation() const;

	/** StateTree asset to use for this projectile's logic */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_StateTreeAsset, Category = "StateTree")
	TObjectPtr<UStateTree> StateTreeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_ProjectileDefinition, Category = "Projectile")
	TObjectPtr<const UEnhancedProjectileDefinition> ProjectileDefinition;

	UPROPERTY(BlueprintAssignable, Category = "Projectile")
	FEnhancedProjectileSimpleSignature OnProjectileArmed;

	UPROPERTY(BlueprintAssignable, Category = "Projectile")
	FEnhancedProjectileImpactSignature OnProjectileImpact;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Impact")
	FEnhancedProjectileDecisionResolvedSignature OnBeforeImpactPolicy;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Impact")
	FEnhancedProjectileDecisionResolvedSignature OnAfterImpactPolicy;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Health")
	FEnhancedProjectileDamagedSignature OnProjectileDamaged;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Health")
	FEnhancedProjectileHealthChangedSignature OnProjectileHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Health")
	FEnhancedProjectileDamagedSignature OnProjectileHealthDepleted;

	UPROPERTY(BlueprintAssignable, Category = "Projectile")
	FEnhancedProjectileSimpleSignature OnProjectileDetonated;

	UPROPERTY(BlueprintAssignable, Category = "Projectile")
	FEnhancedProjectileSimpleSignature OnProjectileExpired;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Context")
	FEnhancedProjectileContextAppliedSignature OnSpawnContextApplied;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Pooling")
	FEnhancedProjectileSimpleSignature OnProjectilePooledActivated;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Pooling")
	FEnhancedProjectileSimpleSignature OnProjectilePooledDeactivated;

	UPROPERTY(BlueprintAssignable, Category = "Projectile|Prediction")
	FEnhancedProjectilePredictedImpactSubmittedSignature OnPredictedImpactSubmitted;

	FEnhancedProjectilePostHitDecisionNativeSignature OnResolvePostHitDecisionNative;

	FEnhancedProjectileDestroyRequestOverride OnDestroyRequestOverride;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	TObjectPtr<USphereComponent> CollisionComponent;

	/** Component to handle StateTree execution */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StateTree")
	TObjectPtr<UEnhancedProjectileStateTreeComponent> StateTreeComponent;

	/** Custom movement component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UEnhancedProjectileMovementComponent> ProjectileMovementComponent;

	/** Runtime context available to Blueprint and StateTree. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Context")
	TObjectPtr<UEnhancedProjectileSpawnContextComponent> SpawnContextComponent;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	FVector SpawnLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	float DistanceTraveled = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Prediction")
	float SpawnWorldTimeSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile")
	bool bIsArmed = false;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile")
	bool bHasImpacted = false;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile")
	FEnhancedProjectileImpactResult LastImpactResult;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Impact")
	FEnhancedProjectilePostHitDecision LastPostHitDecision;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	bool bProjectileHealthEnabled = false;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	float CurrentHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	float MaxHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	int32 ExternalHitCount = 0;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	bool bProjectileDisabledByHealth = false;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	bool bProjectileHealthDepleted = false;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile|Health")
	FEnhancedProjectileDamageEvent LastDamageEvent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Projectile|Destroy")
	EEnhancedProjectileDestroyReason DestroyReason = EEnhancedProjectileDestroyReason::Unknown;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_PooledInactive, Category = "Projectile|Pooling")
	bool bPooledInactive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_RuntimePoolKey, Category = "Projectile|Pooling")
	FName RuntimePoolKey = NAME_None;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile")
	int32 PierceCount = 0;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Projectile")
	int32 BounceCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	TWeakObjectPtr<AActor> CurrentTargetActor;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	TWeakObjectPtr<USceneComponent> CurrentTargetComponent;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Source")
	TWeakObjectPtr<AActor> SourceActor;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Source")
	TWeakObjectPtr<USceneComponent> SourceComponent;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Source")
	FName SourceSocketName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Source")
	FTransform CachedSourceTransform = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile|Source")
	bool bHasSourceTransform = false;

	UPROPERTY(Transient)
	TObjectPtr<UObject> DamageAdapterObject;

	UPROPERTY(Transient)
	TObjectPtr<UObject> EffectAdapterObject;

	UPROPERTY(Transient)
	TObjectPtr<UObject> SurfaceAdapterObject;

	UFUNCTION()
	void HandleMovementStopped(const FHitResult& ImpactResult);

	UFUNCTION()
	void HandleMovementBounced(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	UFUNCTION()
	void OnRep_ProjectileDefinition();

	UFUNCTION()
	void OnRep_StateTreeAsset();

	UFUNCTION()
	void OnRep_PooledInactive();

	UFUNCTION()
	void OnRep_RuntimePoolKey();

	bool ShouldRunProjectileLogic() const;
	void ApplyNetworkPolicy(EEnhancedProjectileNetworkPolicy NetworkPolicy);
	void InitializeHealthFromDefinition();
	void InitializeAdaptersFromDefinition();
	void PopulateImpactContext(FEnhancedProjectileImpactResult& Impact) const;
	void HandleImpactPolicy();
	void HandleImpactPolicy(const FEnhancedProjectilePostHitDecision& Decision);
	FEnhancedProjectilePostHitDecision BuildDefaultPostHitDecision() const;
	void ResolvePostHitDecision(FEnhancedProjectilePostHitDecision& Decision);
	void ApplyResponseRulesToDecision(FEnhancedProjectilePostHitDecision& Decision) const;
	void ApplyPostHitSideEffects(const FEnhancedProjectilePostHitDecision& Decision);
	void ApplyAdaptersForImpact(const FEnhancedProjectilePostHitDecision& Decision);
	void HandleHealthDepleted(const FEnhancedProjectileDamageEvent& DamageEvent);
	void DisableProjectileFromHealth();
	bool ContinueAfterPierce();
	void ExecuteDeferredDestroy();
	void ApplyPooledInactiveState();
	bool ShouldSkipClientPredictedDamageAdapter() const;
	void SubmitPredictedImpactIfNeeded();

	bool bDeferredDestroyRequested = false;
};
