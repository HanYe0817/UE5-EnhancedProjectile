// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Commandlets/EnhancedProjectileSimulateScenarioCommandlet.h"

#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileSimulationScenario.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Simulation/EnhancedProjectileSimulationController.h"
#include "StateTree.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnhancedProjectileSimulateScenarioCommandlet, Log, All);

namespace
{
template <typename AssetType>
AssetType* LoadCommandletAsset(const FString& RawPath)
{
	FString ObjectPath = RawPath;
	ObjectPath.TrimStartAndEndInline();
	if (ObjectPath.IsEmpty())
	{
		return nullptr;
	}

	if (!ObjectPath.Contains(TEXT(".")))
	{
		ObjectPath = ObjectPath + TEXT(".") + FPackageName::GetShortName(ObjectPath);
	}

	return LoadObject<AssetType>(nullptr, *ObjectPath);
}

FString EscapeCommandletJsonString(FString Value)
{
	Value.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
	Value.ReplaceInline(TEXT("\""), TEXT("\\\""));
	Value.ReplaceInline(TEXT("\r"), TEXT("\\r"));
	Value.ReplaceInline(TEXT("\n"), TEXT("\\n"));
	return Value;
}

FString TagsToJsonArray(const FGameplayTagContainer& Tags)
{
	FString Json = TEXT("[");
	bool bFirst = true;
	for (const FGameplayTag& Tag : Tags)
	{
		if (!bFirst)
		{
			Json += TEXT(",");
		}
		bFirst = false;
		Json += FString::Printf(TEXT("\"%s\""), *EscapeCommandletJsonString(Tag.ToString()));
	}
	Json += TEXT("]");
	return Json;
}

FString SnapshotToJson(const FEnhancedProjectileSimulationFrame& Frame)
{
	const FEnhancedProjectileDebugSnapshot& Snapshot = Frame.Snapshot;
	const FVector Location = Snapshot.Transform.GetLocation();
	const FVector Velocity = Snapshot.Movement.Velocity;

	return FString::Printf(
		TEXT("{\"frame\":%d,\"time\":%.6f,\"liveProjectiles\":%d,\"spawnedProjectiles\":%d,\"worldTicks\":%d,\"manualProjectileTicks\":%d,\"location\":[%.6f,%.6f,%.6f],\"velocity\":[%.6f,%.6f,%.6f],\"distance\":%.6f,\"armed\":%s,\"hasImpact\":%s,\"hasSource\":%s,\"healthEnabled\":%s,\"currentHealth\":%.6f,\"maxHealth\":%.6f,\"externalHitCount\":%d,\"healthDepleted\":%s,\"bounceCount\":%d,\"surfaceTags\":%s,\"targetTags\":%s,\"responseTags\":%s}"),
		Frame.FrameIndex,
		Frame.TimeSeconds,
		Frame.LiveProjectileCount,
		Frame.SpawnedProjectileCount,
		Frame.WorldTickCount,
		Frame.ManualProjectileTickCount,
		Location.X,
		Location.Y,
		Location.Z,
		Velocity.X,
		Velocity.Y,
		Velocity.Z,
		Snapshot.DistanceTraveled,
		Snapshot.bIsArmed ? TEXT("true") : TEXT("false"),
		Snapshot.bHasImpacted ? TEXT("true") : TEXT("false"),
		Snapshot.bHasSourceTransform ? TEXT("true") : TEXT("false"),
		Snapshot.bHealthEnabled ? TEXT("true") : TEXT("false"),
		Snapshot.CurrentHealth,
		Snapshot.MaxHealth,
		Snapshot.ExternalHitCount,
		Snapshot.bHealthDepleted ? TEXT("true") : TEXT("false"),
		Snapshot.BounceCount,
		*TagsToJsonArray(Snapshot.SurfaceTags),
		*TagsToJsonArray(Snapshot.TargetTags),
		*TagsToJsonArray(Snapshot.ResponseTags));
}

bool TryParsePreset(const FString& RawPreset, EEnhancedProjectileSimulationPreset& OutPreset)
{
	if (RawPreset.Equals(TEXT("OpenRange"), ESearchCase::IgnoreCase) || RawPreset.Equals(TEXT("Open"), ESearchCase::IgnoreCase))
	{
		OutPreset = EEnhancedProjectileSimulationPreset::OpenRange;
		return true;
	}
	if (RawPreset.Equals(TEXT("WalledArena"), ESearchCase::IgnoreCase) || RawPreset.Equals(TEXT("Walls"), ESearchCase::IgnoreCase))
	{
		OutPreset = EEnhancedProjectileSimulationPreset::WalledArena;
		return true;
	}
	if (RawPreset.Equals(TEXT("MovingTarget"), ESearchCase::IgnoreCase) || RawPreset.Equals(TEXT("Moving"), ESearchCase::IgnoreCase))
	{
		OutPreset = EEnhancedProjectileSimulationPreset::MovingTarget;
		return true;
	}
	if (RawPreset.Equals(TEXT("SocketSource"), ESearchCase::IgnoreCase) || RawPreset.Equals(TEXT("Socket"), ESearchCase::IgnoreCase))
	{
		OutPreset = EEnhancedProjectileSimulationPreset::SocketSource;
		return true;
	}
	return false;
}
}

UEnhancedProjectileSimulateScenarioCommandlet::UEnhancedProjectileSimulateScenarioCommandlet()
{
	IsEditor = true;
	LogToConsole = true;
}

int32 UEnhancedProjectileSimulateScenarioCommandlet::Main(const FString& Params)
{
	FString ScenarioPath;
	FString DefinitionPath;
	FString CompareDefinitionPath;
	FString StateTreePath;
	FString PresetName;
	FString OutputPath;
	int32 Steps = 240;
	int32 DamageStep = INDEX_NONE;
	float DamageAmount = 0.0f;
	float InitialHealth = 0.0f;

	FParse::Value(*Params, TEXT("Scenario="), ScenarioPath);
	FParse::Value(*Params, TEXT("Definition="), DefinitionPath);
	FParse::Value(*Params, TEXT("CompareDefinition="), CompareDefinitionPath);
	FParse::Value(*Params, TEXT("StateTree="), StateTreePath);
	FParse::Value(*Params, TEXT("Preset="), PresetName);
	FParse::Value(*Params, TEXT("Output="), OutputPath);
	FParse::Value(*Params, TEXT("Steps="), Steps);
	FParse::Value(*Params, TEXT("DamageStep="), DamageStep);
	FParse::Value(*Params, TEXT("DamageAmount="), DamageAmount);
	FParse::Value(*Params, TEXT("Health="), InitialHealth);
	Steps = FMath::Max(1, Steps);

	TSharedRef<FEnhancedProjectileSimulationController> Controller = MakeShared<FEnhancedProjectileSimulationController>();

	if (!ScenarioPath.IsEmpty())
	{
		UEnhancedProjectileSimulationScenario* Scenario = LoadCommandletAsset<UEnhancedProjectileSimulationScenario>(ScenarioPath);
		if (!Scenario)
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Failed to load Scenario: %s"), *ScenarioPath);
			return 1;
		}
		Controller->SetScenario(Scenario);
	}
	else if (!DefinitionPath.IsEmpty())
	{
		UEnhancedProjectileDefinition* Definition = LoadCommandletAsset<UEnhancedProjectileDefinition>(DefinitionPath);
		if (!Definition)
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Failed to load Definition: %s"), *DefinitionPath);
			return 1;
		}
		Controller->SetDefinition(Definition);
	}
	else
	{
		Controller->LoadReturnToSourceSample();
	}

	if (!PresetName.IsEmpty())
	{
		EEnhancedProjectileSimulationPreset Preset = EEnhancedProjectileSimulationPreset::OpenRange;
		if (!TryParsePreset(PresetName, Preset))
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Unknown Preset: %s"), *PresetName);
			return 1;
		}
		Controller->LoadPreset(Preset);
	}

	if (!StateTreePath.IsEmpty())
	{
		UStateTree* StateTree = LoadCommandletAsset<UStateTree>(StateTreePath);
		if (!StateTree)
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Failed to load StateTree: %s"), *StateTreePath);
			return 1;
		}
		Controller->SetStateTree(StateTree);
	}

	if (!CompareDefinitionPath.IsEmpty())
	{
		UEnhancedProjectileDefinition* CompareDefinition = LoadCommandletAsset<UEnhancedProjectileDefinition>(CompareDefinitionPath);
		if (!CompareDefinition)
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Failed to load CompareDefinition: %s"), *CompareDefinitionPath);
			return 1;
		}
		Controller->SetComparisonDefinition(CompareDefinition);
	}

	if (InitialHealth > 0.0f)
	{
		if (AEnhancedProjectileBase* Projectile = Controller->GetDebugProjectile())
		{
			Projectile->SetProjectileHealth(InitialHealth);
		}
	}

	for (int32 StepIndex = 0; StepIndex < Steps; ++StepIndex)
	{
		Controller->Step();
		if (StepIndex == DamageStep && DamageAmount > 0.0f)
		{
			if (AEnhancedProjectileBase* Projectile = Controller->GetDebugProjectile())
			{
				FEnhancedProjectileDamageEvent DamageEvent;
				DamageEvent.DamageAmount = DamageAmount;
				DamageEvent.DamageDirection = -Projectile->GetActorForwardVector();
				DamageEvent.DamageCauser = Projectile;
				Projectile->ApplyProjectileDamage(DamageEvent);
			}
		}
	}

	const TArray<FEnhancedProjectileSimulationFrame>& Frames = Controller->GetFrames();
	if (Frames.IsEmpty())
	{
		UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Simulation produced no frames."));
		return 1;
	}

	const FEnhancedProjectileSimulationFrame& FinalFrame = Frames.Last();
	const FVector FinalLocation = FinalFrame.Snapshot.Transform.GetLocation();
	UE_LOG(
		LogEnhancedProjectileSimulateScenarioCommandlet,
		Display,
		TEXT("EnhancedProjectile simulation complete. Frames=%d Time=%.3f Location=%s Live=%d Spawned=%d WorldTicks=%d ManualTicks=%d Status=\"%s\""),
		Frames.Num(),
		FinalFrame.TimeSeconds,
		*FinalLocation.ToCompactString(),
		FinalFrame.LiveProjectileCount,
		FinalFrame.SpawnedProjectileCount,
		FinalFrame.WorldTickCount,
		FinalFrame.ManualProjectileTickCount,
		*Controller->GetStatusText().ToString());

	if (!OutputPath.IsEmpty())
	{
		FString Json;
		Json += FString::Printf(TEXT("{\"status\":\"%s\",\"frames\":["), *EscapeCommandletJsonString(Controller->GetStatusText().ToString()));
		for (int32 Index = 0; Index < Frames.Num(); ++Index)
		{
			if (Index > 0)
			{
				Json += TEXT(",");
			}
			Json += SnapshotToJson(Frames[Index]);
		}
		Json += TEXT("]}");

		if (!FFileHelper::SaveStringToFile(Json, *OutputPath))
		{
			UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Error, TEXT("Failed to write output file: %s"), *OutputPath);
			return 1;
		}
		UE_LOG(LogEnhancedProjectileSimulateScenarioCommandlet, Display, TEXT("Wrote simulation output: %s"), *OutputPath);
	}

	return 0;
}
