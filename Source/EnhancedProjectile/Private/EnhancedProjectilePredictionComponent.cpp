// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectilePredictionComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "EnhancedProjectileDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EnhancedProjectilePredictionComponent)

namespace
{
FEnhancedProjectilePredictionValidationResult MakePredictionResult(
	const FEnhancedProjectilePredictedImpactReport& Report,
	EEnhancedProjectilePredictionValidationStatus Status,
	const TCHAR* Message,
	float ServerTime)
{
	FEnhancedProjectilePredictionValidationResult Result;
	Result.PredictionId = Report.PredictionId;
	Result.ImpactSequence = Report.ImpactSequence;
	Result.Status = Status;
	Result.bAccepted = Status == EEnhancedProjectilePredictionValidationStatus::Accepted;
	Result.Message = Message;
	Result.ServerReceiveTime = ServerTime;
	return Result;
}

int64 MakePredictionKey(const FEnhancedProjectilePredictedImpactReport& Report)
{
	return (static_cast<int64>(Report.PredictionId) << 32) ^ static_cast<uint32>(Report.ImpactSequence);
}

FVector ResolveReportDirection(const FEnhancedProjectilePredictedImpactReport& Report)
{
	if (!Report.ClientInitialVelocity.IsNearlyZero())
	{
		return Report.ClientInitialVelocity.GetSafeNormal();
	}
	if (!Report.ClientImpactVelocity.IsNearlyZero())
	{
		return Report.ClientImpactVelocity.GetSafeNormal();
	}
	return Report.ClientSpawnTransform.GetUnitAxis(EAxis::X).GetSafeNormal();
}
}

UEnhancedProjectilePredictionComponent::UEnhancedProjectilePredictionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UEnhancedProjectilePredictionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!ValidationAdapterObject && ValidationAdapterClass)
	{
		ValidationAdapterObject = NewObject<UObject>(this, ValidationAdapterClass);
	}
}

bool UEnhancedProjectilePredictionComponent::SubmitPredictedImpact(const FEnhancedProjectilePredictedImpactReport& Report)
{
	if (!GetOwner())
	{
		return false;
	}

	if (GetOwner()->HasAuthority())
	{
		ProcessPredictedImpactReport(Report);
		return true;
	}

	ServerSubmitPredictedImpact(Report);
	return true;
}

void UEnhancedProjectilePredictionComponent::ServerSubmitPredictedImpact_Implementation(const FEnhancedProjectilePredictedImpactReport& Report)
{
	const FEnhancedProjectilePredictionValidationResult Result = ProcessPredictedImpactReport(Report);
	ClientReceivePredictedImpactValidation(Report, Result);
}

void UEnhancedProjectilePredictionComponent::ClientReceivePredictedImpactValidation_Implementation(
	const FEnhancedProjectilePredictedImpactReport& Report,
	const FEnhancedProjectilePredictionValidationResult& Result)
{
	OnClientPredictedImpactValidationReceived.Broadcast(Report, Result);
}

FEnhancedProjectilePredictionValidationResult UEnhancedProjectilePredictionComponent::ProcessPredictedImpactReport(const FEnhancedProjectilePredictedImpactReport& Report)
{
	FEnhancedProjectilePredictionValidationResult Result = ValidatePredictedImpactReport(Report);
	UObject* Adapter = GetValidationAdapter();

	if (Result.bAccepted)
	{
		OnServerPredictedImpactAccepted.Broadcast(Report, Result);
		if (Adapter && Adapter->GetClass()->ImplementsInterface(UEnhancedProjectileServerValidationAdapter::StaticClass()))
		{
			IEnhancedProjectileServerValidationAdapter::Execute_ApplyValidatedPredictedImpact(Adapter, this, Report, Result);
		}
	}
	else
	{
		OnServerPredictedImpactRejected.Broadcast(Report, Result);
		if (Adapter && Adapter->GetClass()->ImplementsInterface(UEnhancedProjectileServerValidationAdapter::StaticClass()))
		{
			IEnhancedProjectileServerValidationAdapter::Execute_HandleRejectedPredictedImpact(Adapter, this, Report, Result);
		}
	}

	return Result;
}

FEnhancedProjectilePredictionValidationResult UEnhancedProjectilePredictionComponent::ValidatePredictedImpactReport(const FEnhancedProjectilePredictedImpactReport& Report)
{
	UWorld* World = GetWorld();
	const float ServerTime = World ? World->GetTimeSeconds() : 0.0f;
	if (!World)
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::ServerError, TEXT("Missing world."), ServerTime);
	}

	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::InvalidOwner, TEXT("Prediction validation must run on the server owner."), ServerTime);
	}

	const UEnhancedProjectileDefinition* Definition = Report.Definition;
	if (!Definition)
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::InvalidDefinition, TEXT("Missing projectile definition."), ServerTime);
	}

	const FEnhancedProjectilePredictionValidationConfig Config = Definition->PredictionValidation;

	if (!Config.bEnableServerValidation)
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::Rejected, TEXT("Server validation is disabled for this definition."), ServerTime);
	}

	if (Config.bRequireClientPredictedPolicy && Definition->NetworkPolicy != EEnhancedProjectileNetworkPolicy::ClientPredicted)
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::InvalidDefinition, TEXT("Definition is not ClientPredicted."), ServerTime);
	}

	if (IsDuplicateReport(Report, ServerTime, Config))
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::Duplicate, TEXT("Duplicate prediction report."), ServerTime);
	}

	if (IsRateLimited(ServerTime, Config))
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::RateLimited, TEXT("Prediction report rate limit exceeded."), ServerTime);
	}

	RecordReport(Report, ServerTime, Config);

	FTransform ServerSourceTransform = Report.ClientSpawnTransform;
	if (ResolveServerSourceTransform(Report, ServerSourceTransform))
	{
		const float SourceError = FVector::Distance(ServerSourceTransform.GetLocation(), Report.ClientSpawnTransform.GetLocation());
		if (SourceError > Config.SourceLocationTolerance)
		{
			FEnhancedProjectilePredictionValidationResult Result = MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::SourceMismatch, TEXT("Client source transform is outside server tolerance."), ServerTime);
			Result.SourceLocationError = SourceError;
			return Result;
		}
	}

	const FVector TraceStart = ServerSourceTransform.GetLocation();
	const FVector ReportPath = Report.ClientImpactLocation - Report.ClientSpawnTransform.GetLocation();
	const float ReportDistance = ReportPath.Size();
	const float ReportTravelTime = FMath::Max(0.0f, Report.ClientImpactTime - Report.ClientFireTime);
	const float AllowedTravelTime = FMath::Max(Definition->LifeSeconds, ReportTravelTime) + Config.LifetimeGraceSeconds;
	const float AllowedDistance = FMath::Max(Definition->Movement.MaxSpeed, Definition->Movement.InitialSpeed) * AllowedTravelTime + Config.MaxDistancePadding;
	if (ReportDistance > AllowedDistance)
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::OutOfRange, TEXT("Predicted impact is beyond the definition's allowed range."), ServerTime);
	}

	const FVector PathDirection = ReportPath.GetSafeNormal();
	const FVector VelocityDirection = ResolveReportDirection(Report);
	if (PathDirection.IsNearlyZero() || VelocityDirection.IsNearlyZero())
	{
		return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::AimMismatch, TEXT("Missing valid prediction direction."), ServerTime);
	}

	const float AimDot = FMath::Clamp(FVector::DotProduct(PathDirection, VelocityDirection), -1.0f, 1.0f);
	const float AimErrorDegrees = FMath::RadiansToDegrees(FMath::Acos(AimDot));
	if (AimErrorDegrees > Config.AimToleranceDegrees)
	{
		FEnhancedProjectilePredictionValidationResult Result = MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::AimMismatch, TEXT("Predicted path does not match reported velocity."), ServerTime);
		Result.AimErrorDegrees = AimErrorDegrees;
		return Result;
	}

	const FVector TraceEnd = TraceStart + PathDirection * (ReportDistance + Config.MaxDistancePadding);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnhancedProjectilePredictionValidation), true);
	QueryParams.AddIgnoredActor(OwnerActor);
	if (Report.Context.OwnerActor)
	{
		QueryParams.AddIgnoredActor(Report.Context.OwnerActor);
	}
	if (Report.Context.WeaponActor)
	{
		QueryParams.AddIgnoredActor(Report.Context.WeaponActor);
	}

	FHitResult ServerHit;
	const bool bServerHit = World->LineTraceSingleByChannel(ServerHit, TraceStart, TraceEnd, Config.TraceChannel, QueryParams);
	if (!bServerHit)
	{
		if (Config.bRequireServerTraceHit)
		{
			return MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::TraceMissed, TEXT("Server trace did not hit."), ServerTime);
		}
	}
	else
	{
		const float ImpactError = FVector::Distance(ServerHit.ImpactPoint, Report.ClientImpactLocation);
		if (ImpactError > Config.ImpactLocationTolerance)
		{
			FEnhancedProjectilePredictionValidationResult Result = MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::ImpactMismatch, TEXT("Server impact point is outside tolerance."), ServerTime);
			Result.ServerHit = ServerHit;
			Result.ImpactLocationError = ImpactError;
			return Result;
		}

		if (Config.bRequireHitActorMatch && Report.PredictedHitActor && ServerHit.GetActor() != Report.PredictedHitActor)
		{
			FEnhancedProjectilePredictionValidationResult Result = MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::TargetMismatch, TEXT("Server hit actor does not match client report."), ServerTime);
			Result.ServerHit = ServerHit;
			Result.ImpactLocationError = ImpactError;
			return Result;
		}
	}

	FEnhancedProjectilePredictionValidationResult Result = MakePredictionResult(Report, EEnhancedProjectilePredictionValidationStatus::Accepted, TEXT("Prediction accepted."), ServerTime);
	Result.ServerHit = ServerHit;
	Result.AimErrorDegrees = AimErrorDegrees;
	Result.SourceLocationError = FVector::Distance(ServerSourceTransform.GetLocation(), Report.ClientSpawnTransform.GetLocation());
	Result.ImpactLocationError = bServerHit ? FVector::Distance(ServerHit.ImpactPoint, Report.ClientImpactLocation) : 0.0f;
	return Result;
}

bool UEnhancedProjectilePredictionComponent::SetValidationAdapter(UObject* NewAdapter)
{
	if (NewAdapter && !NewAdapter->GetClass()->ImplementsInterface(UEnhancedProjectileServerValidationAdapter::StaticClass()))
	{
		return false;
	}
	ValidationAdapterObject = NewAdapter;
	return true;
}

UObject* UEnhancedProjectilePredictionComponent::GetValidationAdapter()
{
	if (!ValidationAdapterObject && ValidationAdapterClass)
	{
		ValidationAdapterObject = NewObject<UObject>(this, ValidationAdapterClass);
	}
	return ValidationAdapterObject;
}

bool UEnhancedProjectilePredictionComponent::ResolveServerSourceTransform(const FEnhancedProjectilePredictedImpactReport& Report, FTransform& OutTransform) const
{
	if (const USceneComponent* SourceComponent = Report.Context.SourceComponent)
	{
		if (!Report.Context.SourceSocketName.IsNone() && SourceComponent->DoesSocketExist(Report.Context.SourceSocketName))
		{
			OutTransform = SourceComponent->GetSocketTransform(Report.Context.SourceSocketName);
			return true;
		}

		OutTransform = SourceComponent->GetComponentTransform();
		return true;
	}

	if (const AActor* SourceActor = Report.Context.OwnerActor)
	{
		OutTransform = SourceActor->GetActorTransform();
		return true;
	}

	if (const AActor* OwnerActor = GetOwner())
	{
		OutTransform = OwnerActor->GetActorTransform();
		return true;
	}

	return false;
}

bool UEnhancedProjectilePredictionComponent::IsRateLimited(float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config)
{
	RecentReportTimes.RemoveAllSwap([ServerTime](float ReportTime)
	{
		return ServerTime - ReportTime > 1.0f;
	});
	return RecentReportTimes.Num() >= FMath::Max(1, Config.MaxReportsPerSecond);
}

bool UEnhancedProjectilePredictionComponent::IsDuplicateReport(const FEnhancedProjectilePredictedImpactReport& Report, float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config)
{
	for (auto It = RecentPredictionKeys.CreateIterator(); It; ++It)
	{
		if (ServerTime - It.Value() > Config.DuplicateMemorySeconds)
		{
			It.RemoveCurrent();
		}
	}

	const int64 PredictionKey = MakePredictionKey(Report);
	return RecentPredictionKeys.Contains(PredictionKey);
}

void UEnhancedProjectilePredictionComponent::RecordReport(const FEnhancedProjectilePredictedImpactReport& Report, float ServerTime, const FEnhancedProjectilePredictionValidationConfig& Config)
{
	RecentReportTimes.Add(ServerTime);
	RecentPredictionKeys.Add(MakePredictionKey(Report), ServerTime);

	for (auto It = RecentPredictionKeys.CreateIterator(); It; ++It)
	{
		if (ServerTime - It.Value() > Config.DuplicateMemorySeconds)
		{
			It.RemoveCurrent();
		}
	}
}
