// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "Components/ActorComponent.h"
#include "EnhancedProjectilePredictionTypes.h"
#include "UObject/Interface.h"
#include "EnhancedProjectilePredictionComponent.generated.h"

class UEnhancedProjectilePredictionComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnhancedProjectilePredictionValidationSignature, const FEnhancedProjectilePredictedImpactReport&, Report, const FEnhancedProjectilePredictionValidationResult&, Result);

UINTERFACE(BlueprintType)
class ENHANCEDPROJECTILE_API UEnhancedProjectileServerValidationAdapter : public UInterface
{
	GENERATED_BODY()
};

class ENHANCEDPROJECTILE_API IEnhancedProjectileServerValidationAdapter
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	void ApplyValidatedPredictedImpact(UEnhancedProjectilePredictionComponent* ValidationComponent, const FEnhancedProjectilePredictedImpactReport& Report, const FEnhancedProjectilePredictionValidationResult& Result);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	void HandleRejectedPredictedImpact(UEnhancedProjectilePredictionComponent* ValidationComponent, const FEnhancedProjectilePredictedImpactReport& Report, const FEnhancedProjectilePredictionValidationResult& Result);
};

UCLASS(BlueprintType, Blueprintable, ClassGroup = (EnhancedProjectile), meta = (BlueprintSpawnableComponent))
class ENHANCEDPROJECTILE_API UEnhancedProjectilePredictionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnhancedProjectilePredictionComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationConfig DefaultValidationConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enhanced Projectile|Prediction", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileServerValidationAdapter"))
	TObjectPtr<UObject> ValidationAdapterObject = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enhanced Projectile|Prediction", meta = (MustImplement = "/Script/EnhancedProjectile.EnhancedProjectileServerValidationAdapter"))
	TSubclassOf<UObject> ValidationAdapterClass;

	UPROPERTY(BlueprintAssignable, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationSignature OnServerPredictedImpactAccepted;

	UPROPERTY(BlueprintAssignable, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationSignature OnServerPredictedImpactRejected;

	UPROPERTY(BlueprintAssignable, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationSignature OnClientPredictedImpactValidationReceived;

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	bool SubmitPredictedImpact(const FEnhancedProjectilePredictedImpactReport& Report);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationResult ValidatePredictedImpactReport(const FEnhancedProjectilePredictedImpactReport& Report);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	FEnhancedProjectilePredictionValidationResult ProcessPredictedImpactReport(const FEnhancedProjectilePredictedImpactReport& Report);

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|Prediction")
	bool SetValidationAdapter(UObject* NewAdapter);

protected:
	virtual void BeginPlay() override;

	UFUNCTION(Server, Unreliable)
	void ServerSubmitPredictedImpact(const FEnhancedProjectilePredictedImpactReport& Report);

	UFUNCTION(Client, Unreliable)
	void ClientReceivePredictedImpactValidation(const FEnhancedProjectilePredictedImpactReport& Report, const FEnhancedProjectilePredictionValidationResult& Result);

private:
	UObject* GetValidationAdapter();
	bool ResolveServerSourceTransform(const FEnhancedProjectilePredictedImpactReport& Report, FTransform& OutTransform) const;
	bool IsRateLimited(float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config);
	bool IsDuplicateReport(const FEnhancedProjectilePredictedImpactReport& Report, float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config);
	void RecordReport(const FEnhancedProjectilePredictedImpactReport& Report, float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config);

	TArray<float> RecentReportTimes;
	TMap<int64, float> RecentPredictionKeys;
};
