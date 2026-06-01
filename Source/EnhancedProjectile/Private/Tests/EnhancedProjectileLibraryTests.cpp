// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#if WITH_DEV_AUTOMATION_TESTS

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileLibrary.h"
#include "EnhancedProjectilePredictionComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedProjectileContextParametersTest,
	"EnhancedProjectile.Library.ContextParameters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnhancedProjectileContextParametersTest::RunTest(const FString& Parameters)
{
	FEnhancedProjectileSpawnContext Context;
	UEnhancedProjectileLibrary::SetProjectileContextFloat(Context, TEXT("Speed"), 4200.0f);
	UEnhancedProjectileLibrary::SetProjectileContextInt(Context, TEXT("Pierce"), 3);
	UEnhancedProjectileLibrary::SetProjectileContextVector(Context, TEXT("Aim"), FVector(1.0, 2.0, 3.0));
	UEnhancedProjectileLibrary::SetProjectileContextName(Context, TEXT("Mode"), TEXT("Charged"));

	UEnhancedProjectileSpawnContextComponent* ContextComponent = NewObject<UEnhancedProjectileSpawnContextComponent>();
	ContextComponent->SetContext(Context);

	float Speed = 0.0f;
	int32 Pierce = 0;
	FVector Aim = FVector::ZeroVector;
	FName Mode = NAME_None;
	TestTrue(TEXT("Float parameter is available"), ContextComponent->GetFloatParameter(TEXT("Speed"), Speed));
	TestEqual(TEXT("Float parameter value"), Speed, 4200.0f);
	TestTrue(TEXT("Int parameter is available"), ContextComponent->GetIntParameter(TEXT("Pierce"), Pierce));
	TestEqual(TEXT("Int parameter value"), Pierce, 3);
	TestTrue(TEXT("Vector parameter is available"), ContextComponent->GetVectorParameter(TEXT("Aim"), Aim));
	TestEqual(TEXT("Vector parameter value"), Aim, FVector(1.0, 2.0, 3.0));
	TestTrue(TEXT("Name parameter is available"), ContextComponent->GetNameParameter(TEXT("Mode"), Mode));
	TestEqual(TEXT("Name parameter value"), Mode, FName(TEXT("Charged")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedProjectileSpawnResultFailureTest,
	"EnhancedProjectile.Library.SpawnResultFailure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnhancedProjectileSpawnResultFailureTest::RunTest(const FString& Parameters)
{
	const FEnhancedProjectileSpawnResult Result = UEnhancedProjectileLibrary::SpawnEnhancedProjectileResult(
		nullptr,
		nullptr,
		FTransform::Identity,
		FEnhancedProjectileSpawnContext(),
		FEnhancedProjectileSpawnOptions());

	TestFalse(TEXT("Spawn result fails without world"), Result.bSuccess);
	TestEqual(TEXT("Failure reason reports invalid world"), Result.FailureReason, EEnhancedProjectileSpawnFailureReason::InvalidWorld);
	TestNull(TEXT("No projectile is returned"), Result.Projectile.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedProjectileDefinitionDefaultsTest,
	"EnhancedProjectile.Definition.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnhancedProjectileDefinitionDefaultsTest::RunTest(const FString& Parameters)
{
	UEnhancedProjectileDefinition* Definition = NewObject<UEnhancedProjectileDefinition>();
	Definition->DefaultProjectileClass = AEnhancedProjectileBase::StaticClass();
	Definition->bEnablePoolingByDefault = true;
	Definition->DefaultPoolSize = 30;
	Definition->ContextReplicationMode = EEnhancedProjectileContextReplicationMode::Minimal;

	TestEqual(TEXT("Default projectile class can be set"), Definition->DefaultProjectileClass.Get(), AEnhancedProjectileBase::StaticClass());
	TestTrue(TEXT("Pooling can be enabled by default"), Definition->bEnablePoolingByDefault);
	TestEqual(TEXT("Default pool size"), Definition->DefaultPoolSize, 30);
	TestEqual(TEXT("Context replication mode"), Definition->ContextReplicationMode, EEnhancedProjectileContextReplicationMode::Minimal);
	TestTrue(TEXT("Movement replication defaults on for server-authored projectiles"), Definition->Replication.bReplicateMovement);
	TestTrue(TEXT("Client predicted movement replication is disabled by default"), Definition->Replication.bDisableReplicatedMovementForClientPredicted);
	TestFalse(TEXT("Damage events are opt-in replicated state"), Definition->Replication.bReplicateDamageEvents);
	TestFalse(TEXT("Runtime counters are opt-in replicated state"), Definition->Replication.bReplicateRuntimeCounters);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnhancedProjectilePredictionDefaultsTest,
	"EnhancedProjectile.Prediction.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnhancedProjectilePredictionDefaultsTest::RunTest(const FString& Parameters)
{
	UEnhancedProjectileDefinition* Definition = NewObject<UEnhancedProjectileDefinition>();
	Definition->NetworkPolicy = EEnhancedProjectileNetworkPolicy::ClientPredicted;
	Definition->PredictionValidation.bEnableServerValidation = true;
	Definition->PredictionValidation.MaxReportsPerSecond = 30;

	UEnhancedProjectilePredictionComponent* PredictionComponent = NewObject<UEnhancedProjectilePredictionComponent>();
	FEnhancedProjectilePredictedImpactReport Report;
	Report.Definition = Definition;
	Report.PredictionId = 123;
	Report.ImpactSequence = 1;
	FEnhancedProjectileFloatParameter ChargeParameter;
	ChargeParameter.Key = TEXT("Charge");
	ChargeParameter.Value = 1.0f;
	Report.Context.FloatParameters.Add(ChargeParameter);

	TestTrue(TEXT("Client predicted definitions validate through server by default"), Definition->PredictionValidation.bEnableServerValidation);
	TestTrue(TEXT("Client predicted damage adapter is skipped until validation by default"), Definition->bSkipClientPredictedDamageAdapterUntilServerValidation);
	TestEqual(TEXT("Prediction component default report rate"), PredictionComponent->DefaultValidationConfig.MaxReportsPerSecond, 30);
	TestEqual(TEXT("Prediction report stores compact replicated parameters"), Report.Context.FloatParameters.Num(), 1);
	return true;
}

#endif
