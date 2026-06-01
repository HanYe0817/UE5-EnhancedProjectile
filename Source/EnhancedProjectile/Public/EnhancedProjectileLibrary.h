// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnhancedProjectileTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/Interface.h"
#include "EnhancedProjectileLibrary.generated.h"

class ACharacter;
class AEnhancedProjectileBase;
class FLifetimeProperty;
class UEnhancedProjectileDefinition;
class UEnhancedProjectileMovementComponent;
class UEnhancedProjectileSpawnContextComponent;
class USceneComponent;
class UStateTree;

UENUM(BlueprintType)
enum class EEnhancedProjectileSpawnDirectionMode : uint8
{
	TransformForward UMETA(DisplayName = "Transform Forward"),
	SourceForward UMETA(DisplayName = "Source Forward"),
	OwnerForward UMETA(DisplayName = "Owner Forward"),
	OwnerView UMETA(DisplayName = "Owner View"),
	TargetActor UMETA(DisplayName = "Target Actor"),
	TargetComponent UMETA(DisplayName = "Target Component"),
	TargetLocation UMETA(DisplayName = "Target Location"),
	ExplicitDirection UMETA(DisplayName = "Explicit Direction")
};

UENUM(BlueprintType)
enum class EEnhancedProjectileSpawnFailureReason : uint8
{
	None UMETA(DisplayName = "None"),
	InvalidWorld UMETA(DisplayName = "Invalid World"),
	InvalidDefinition UMETA(DisplayName = "Invalid Definition"),
	InvalidProjectileClass UMETA(DisplayName = "Invalid Projectile Class"),
	ClientAuthorityBlocked UMETA(DisplayName = "Client Authority Blocked"),
	PoolAcquireFailed UMETA(DisplayName = "Pool Acquire Failed"),
	SpawnFailed UMETA(DisplayName = "Spawn Failed")
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileSpawnContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FName ContextName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<AActor> OwnerActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<APawn> InstigatorPawn = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<AActor> WeaponActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<UObject> SourceObject = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	TObjectPtr<USceneComponent> SourceComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	FName SourceSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	bool bUseSourceTransformOverride = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source", meta = (EditCondition = "bUseSourceTransformOverride"))
	FTransform SourceTransformOverride = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	TObjectPtr<USceneComponent> TargetComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	bool bUseTargetLocationOverride = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target", meta = (EditCondition = "bUseTargetLocationOverride"))
	FVector TargetLocationOverride = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer SourceTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer PayloadTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TMap<FName, float> FloatParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TMap<FName, int32> IntParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TMap<FName, FVector> VectorParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TMap<FName, FName> NameParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TMap<FName, TObjectPtr<UObject>> ObjectParameters;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileFloatParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Key = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileIntParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Key = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	int32 Value = 0;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileVectorParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Key = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FVector Value = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileNameParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Key = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Value = NAME_None;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileObjectParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	FName Key = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	TObjectPtr<UObject> Value = nullptr;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileReplicatedSpawnContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<AActor> OwnerActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<APawn> InstigatorPawn = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<AActor> WeaponActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	TObjectPtr<USceneComponent> SourceComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	FName SourceSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	bool bUseSourceTransformOverride = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source")
	FTransform SourceTransformOverride = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	TObjectPtr<USceneComponent> TargetComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	bool bUseTargetLocationOverride = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target")
	FVector TargetLocationOverride = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer SourceTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer PayloadTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TArray<FEnhancedProjectileFloatParameter> FloatParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TArray<FEnhancedProjectileIntParameter> IntParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TArray<FEnhancedProjectileVectorParameter> VectorParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TArray<FEnhancedProjectileNameParameter> NameParameters;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameters")
	TArray<FEnhancedProjectileObjectParameter> ObjectParameters;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileSpawnResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	bool bSuccess = false;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	EEnhancedProjectileSpawnFailureReason FailureReason = EEnhancedProjectileSpawnFailureReason::None;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FText FailureMessage;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	TObjectPtr<AEnhancedProjectileBase> Projectile = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	TObjectPtr<UEnhancedProjectileSpawnContextComponent> ContextComponent = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	TObjectPtr<const UEnhancedProjectileDefinition> AppliedDefinition = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FTransform ResolvedTransform = FTransform::Identity;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FVector ResolvedDirection = FVector::ForwardVector;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	bool bFromPool = false;
};

UINTERFACE(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileSourceAdapter : public UInterface
{
	GENERATED_BODY()
};

class ENHANCEDPROJECTILE_API IEnhancedProjectileSourceAdapter
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Source Adapter")
	void BuildProjectileSpawnContext(const UEnhancedProjectileDefinition* Definition, AActor* OwnerActor, UObject* SourceObject, UPARAM(ref) FEnhancedProjectileSpawnContext& Context) const;
};

USTRUCT(BlueprintType)
struct ENHANCEDPROJECTILE_API FEnhancedProjectileSpawnOptions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Class")
	TSubclassOf<AEnhancedProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Definition")
	bool bApplyDefinition = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Definition")
	TObjectPtr<UStateTree> StateTreeOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source Adapter", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileSourceAdapter"))
	TObjectPtr<UObject> SourceAdapterObject = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Source Adapter", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileSourceAdapter"))
	TSubclassOf<UObject> SourceAdapterClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	ESpawnActorCollisionHandlingMethod CollisionHandling = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bSetProjectileSource = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bSetProjectileTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bAttachContextComponent = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bStartStateTree = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bForceArmAfterSpawn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Replication")
	EEnhancedProjectileContextReplicationMode ContextReplicationMode = EEnhancedProjectileContextReplicationMode::Minimal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling")
	bool bUseProjectilePool = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling")
	FName PoolName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pooling", meta = (ClampMin = "1", EditCondition = "bUseProjectilePool"))
	int32 MaxPoolSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	bool bOwnerIgnoresProjectile = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	bool bProjectileIgnoresOwner = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bOverrideInitialSpeed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0", EditCondition = "bOverrideInitialSpeed"))
	float InitialSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bOverrideMaxSpeed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0", EditCondition = "bOverrideMaxSpeed"))
	float MaxSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bOverrideGravityScale = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "bOverrideGravityScale"))
	float GravityScale = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bOverrideVelocity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "bOverrideVelocity"))
	FVector InitialVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bDisableMovementAfterSpawn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
	bool bTargetBecomesHomingTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing", meta = (ClampMin = "0", EditCondition = "bTargetBecomesHomingTarget"))
	float HomingAccelerationOverride = 0.0f;
};

UCLASS(BlueprintType, ClassGroup = (EnhancedProjectile), meta = (BlueprintSpawnableComponent))
class ENHANCEDPROJECTILE_API UEnhancedProjectileSpawnContextComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnhancedProjectileSpawnContextComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhanced Projectile|Context")
	FEnhancedProjectileSpawnContext Context;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhanced Projectile|Replication")
	EEnhancedProjectileContextReplicationMode ReplicationMode = EEnhancedProjectileContextReplicationMode::Minimal;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedContext)
	FEnhancedProjectileReplicatedSpawnContext ReplicatedContext;

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	void SetContext(const FEnhancedProjectileSpawnContext& InContext);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	void SetContextReplicationMode(EEnhancedProjectileContextReplicationMode NewReplicationMode);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	FEnhancedProjectileSpawnContext GetContext() const { return Context; }

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	AActor* GetContextOwnerActor() const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	ACharacter* GetContextOwnerCharacter() const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	AActor* GetContextWeaponActor() const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool GetFloatParameter(FName Key, float& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool GetIntParameter(FName Key, int32& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool GetVectorParameter(FName Key, FVector& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool GetNameParameter(FName Key, FName& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool GetObjectParameter(FName Key, UObject*& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool HasPayloadTag(FGameplayTag Tag, bool bExactMatch = true) const;

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	bool HasSourceTag(FGameplayTag Tag, bool bExactMatch = true) const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnRep_ReplicatedContext();

	void RefreshReplicatedContext();
	void ApplyReplicatedContext();
};

UCLASS()
class ENHANCEDPROJECTILE_API UEnhancedProjectileLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context", meta = (AutoCreateRefTerm = "SourceTags,PayloadTags"))
	static FEnhancedProjectileSpawnContext MakeProjectileSpawnContext(
		AActor* OwnerActor,
		ACharacter* OwnerCharacter,
		AActor* WeaponActor,
		USceneComponent* SourceComponent,
		FName SourceSocketName,
		AActor* TargetActor,
		const FGameplayTagContainer& SourceTags,
		const FGameplayTagContainer& PayloadTags);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context", meta = (AutoCreateRefTerm = "SourceTags,PayloadTags"))
	static FEnhancedProjectileSpawnContext MakeProjectileSpawnContextFromOwnerWeapon(
		ACharacter* OwnerCharacter,
		AActor* WeaponActor,
		FName WeaponSocketName,
		AActor* TargetActor,
		const FGameplayTagContainer& SourceTags,
		const FGameplayTagContainer& PayloadTags);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextSourceTransform(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, const FTransform& SourceTransform);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextTargetLocation(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FVector TargetLocation);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextFloat(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FName Key, float Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextInt(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FName Key, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextVector(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FName Key, FVector Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextName(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FName Key, FName Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileContextObject(UPARAM(ref) FEnhancedProjectileSpawnContext& Context, FName Key, UObject* Value);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Transform")
	static bool GetProjectileContextSourceTransform(const FEnhancedProjectileSpawnContext& Context, FTransform& OutTransform);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Transform")
	static bool GetProjectileContextTargetLocation(const FEnhancedProjectileSpawnContext& Context, FVector& OutLocation);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Transform")
	static FTransform MakeProjectileSpawnTransformFromComponent(USceneComponent* SourceComponent, FName SocketName, FVector LocalOffset, FRotator RotationOffset);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Transform")
	static FTransform MakeProjectileAimTransform(FVector SourceLocation, FVector TargetLocation, FRotator RotationOffset);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Transform")
	static FTransform ResolveProjectileSpawnTransform(
		const FEnhancedProjectileSpawnContext& Context,
		FTransform FallbackTransform,
		EEnhancedProjectileSpawnDirectionMode DirectionMode,
		FVector ExplicitDirection,
		FVector ExplicitTargetLocation,
		FVector LocalOffset,
		FRotator RotationOffset);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectile(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		const FTransform& SpawnTransform,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static FEnhancedProjectileSpawnResult SpawnEnhancedProjectileResult(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		const FTransform& SpawnTransform,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileWithDirection(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		FVector Location,
		FVector Direction,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileFromComponent(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		USceneComponent* SourceComponent,
		FName SocketName,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileFromActor(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		AActor* SourceActor,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileFromOwnerWeapon(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		ACharacter* OwnerCharacter,
		AActor* WeaponActor,
		FName WeaponSocketName,
		AActor* TargetActor,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileAtTarget(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		USceneComponent* SourceComponent,
		FName SocketName,
		AActor* TargetActor,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static TArray<AEnhancedProjectileBase*> SpawnEnhancedProjectileSpread(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		const FTransform& CenterTransform,
		int32 Count,
		float HorizontalSpreadDegrees,
		float VerticalSpreadDegrees,
		bool bRandomize,
		int32 RandomSeed,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static TArray<AEnhancedProjectileBase*> SpawnEnhancedProjectileRadialBurst(
		const UObject* WorldContextObject,
		const UEnhancedProjectileDefinition* Definition,
		FVector Origin,
		int32 Count,
		float PitchDegrees,
		float StartYawDegrees,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Spawn", meta = (WorldContext = "WorldContextObject", AutoCreateRefTerm = "Context,Options"))
	static AEnhancedProjectileBase* SpawnEnhancedProjectileFromSpawnInfo(
		const UObject* WorldContextObject,
		const FEnhancedProjectileSpawnInfo& SpawnInfo,
		const FTransform& SpawnTransform,
		const FEnhancedProjectileSpawnContext& Context,
		const FEnhancedProjectileSpawnOptions& Options);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static UEnhancedProjectileSpawnContextComponent* ApplyProjectileSpawnContext(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnContext& Context, bool bSetProjectileSource = true, bool bSetProjectileTarget = true);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static UEnhancedProjectileSpawnContextComponent* ApplyProjectileSpawnContextWithReplication(AEnhancedProjectileBase* Projectile, const FEnhancedProjectileSpawnContext& Context, EEnhancedProjectileContextReplicationMode ReplicationMode, bool bSetProjectileSource = true, bool bSetProjectileTarget = true);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static UEnhancedProjectileSpawnContextComponent* GetProjectileSpawnContextComponent(AActor* ProjectileActor);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static bool GetProjectileSpawnContext(AActor* ProjectileActor, FEnhancedProjectileSpawnContext& OutContext);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileRuntimeFloat(AActor* ProjectileActor, FName Key, float Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileRuntimeInt(AActor* ProjectileActor, FName Key, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileRuntimeVector(AActor* ProjectileActor, FName Key, FVector Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileRuntimeName(AActor* ProjectileActor, FName Key, FName Value);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Context")
	static void SetProjectileRuntimeObject(AActor* ProjectileActor, FName Key, UObject* Value);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static float GetProjectileRuntimeFloat(AActor* ProjectileActor, FName Key, float DefaultValue = 0.0f);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static int32 GetProjectileRuntimeInt(AActor* ProjectileActor, FName Key, int32 DefaultValue = 0);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static FVector GetProjectileRuntimeVector(AActor* ProjectileActor, FName Key, FVector DefaultValue = FVector::ZeroVector);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static FName GetProjectileRuntimeName(AActor* ProjectileActor, FName Key, FName DefaultValue = NAME_None);

	UFUNCTION(BlueprintPure, Category = "Enhanced Projectile|Context")
	static UObject* GetProjectileRuntimeObject(AActor* ProjectileActor, FName Key);
};
