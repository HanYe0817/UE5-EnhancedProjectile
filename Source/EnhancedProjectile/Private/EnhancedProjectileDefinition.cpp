// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileDefinition.h"

#include "EnhancedProjectileBase.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "EnhancedProjectileDefinition"

#if WITH_EDITOR
EDataValidationResult UEnhancedProjectileDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);

	if (!DefaultProjectileClass)
	{
		Context.AddWarning(LOCTEXT("MissingDefaultProjectileClass", "DefaultProjectileClass is empty. Library calls without an explicit ProjectileClass will fall back to AEnhancedProjectileBase."));
	}
	else if (!DefaultProjectileClass->IsChildOf(AEnhancedProjectileBase::StaticClass()))
	{
		Context.AddError(LOCTEXT("InvalidDefaultProjectileClass", "DefaultProjectileClass must derive from AEnhancedProjectileBase."));
		Result = EDataValidationResult::Invalid;
	}

	if (!StateTreeAsset)
	{
		Context.AddWarning(LOCTEXT("MissingStateTree", "StateTreeAsset is empty. This is valid for simple projectile blueprints, but no StateTree logic will run."));
	}

	if (CollisionRadius <= 0.0f)
	{
		Context.AddError(LOCTEXT("InvalidCollisionRadius", "CollisionRadius must be greater than zero."));
		Result = EDataValidationResult::Invalid;
	}

	if (Movement.InitialSpeed < 0.0f || Movement.MaxSpeed < 0.0f)
	{
		Context.AddError(LOCTEXT("InvalidMovementSpeed", "Movement speeds must be non-negative."));
		Result = EDataValidationResult::Invalid;
	}

	if (Movement.MaxSpeed > 0.0f && Movement.InitialSpeed > Movement.MaxSpeed)
	{
		Context.AddWarning(LOCTEXT("InitialSpeedOverMaxSpeed", "InitialSpeed is greater than MaxSpeed. Runtime code can clamp/override this, but designers should verify the intent."));
	}

	if (ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce && MaxPierceCount <= 0)
	{
		Context.AddWarning(LOCTEXT("PierceWithoutLimit", "Penetrate/Pierce policy has MaxPierceCount <= 0. The projectile can continue until another rule stops it."));
	}

	if (bEnablePoolingByDefault && DefaultPoolSize <= 0)
	{
		Context.AddError(LOCTEXT("InvalidDefaultPoolSize", "DefaultPoolSize must be greater than zero when pooling is enabled."));
		Result = EDataValidationResult::Invalid;
	}

	if (NetworkPolicy == EEnhancedProjectileNetworkPolicy::ClientPredicted && !PredictionValidation.bEnableServerValidation)
	{
		Context.AddWarning(LOCTEXT("ClientPredictedWithoutValidation", "ClientPredicted projectiles should normally keep server validation enabled before applying gameplay damage."));
	}

	if (Replication.NetUpdateFrequency <= 0.0f)
	{
		Context.AddError(LOCTEXT("InvalidNetUpdateFrequency", "Replication NetUpdateFrequency must be greater than zero."));
		Result = EDataValidationResult::Invalid;
	}

	if (Replication.MinNetUpdateFrequency <= 0.0f)
	{
		Context.AddError(LOCTEXT("InvalidMinNetUpdateFrequency", "Replication MinNetUpdateFrequency must be greater than zero."));
		Result = EDataValidationResult::Invalid;
	}

	if (Replication.MinNetUpdateFrequency > Replication.NetUpdateFrequency)
	{
		Context.AddWarning(LOCTEXT("MinNetUpdateAboveNetUpdate", "MinNetUpdateFrequency is greater than NetUpdateFrequency. Runtime will clamp MinNetUpdateFrequency down."));
	}

	if (ContextReplicationMode == EEnhancedProjectileContextReplicationMode::Full)
	{
		Context.AddWarning(LOCTEXT("FullContextReplicationCost", "Full context replication sends object parameter references. Prefer Minimal or TagsAndParameters unless remote gameplay explicitly needs those references."));
	}

	if (NetworkPolicy == EEnhancedProjectileNetworkPolicy::ClientPredicted && Replication.bReplicateMovement && !Replication.bDisableReplicatedMovementForClientPredicted)
	{
		Context.AddWarning(LOCTEXT("ClientPredictedMovementReplicationCost", "ClientPredicted projectiles usually should not replicate movement; keep bDisableReplicatedMovementForClientPredicted enabled unless other clients need the server actor movement."));
	}

	if (PredictionValidation.bEnableServerValidation)
	{
		if (PredictionValidation.SourceLocationTolerance < 0.0f || PredictionValidation.ImpactLocationTolerance < 0.0f || PredictionValidation.MaxDistancePadding < 0.0f)
		{
			Context.AddError(LOCTEXT("InvalidPredictionTolerance", "Prediction validation tolerances must be non-negative."));
			Result = EDataValidationResult::Invalid;
		}
		if (PredictionValidation.MaxReportsPerSecond <= 0)
		{
			Context.AddError(LOCTEXT("InvalidPredictionRateLimit", "Prediction validation MaxReportsPerSecond must be greater than zero."));
			Result = EDataValidationResult::Invalid;
		}
	}

	for (const TPair<FName, FEnhancedProjectileSpawnInfo>& Pair : SpawnProjectiles)
	{
		if (Pair.Key.IsNone())
		{
			Context.AddError(LOCTEXT("SpawnProfileNoneKey", "SpawnProjectiles contains an entry with NAME_None as key."));
			Result = EDataValidationResult::Invalid;
		}

		const FEnhancedProjectileSpawnInfo& SpawnInfo = Pair.Value;
		if (!SpawnInfo.ProjectileClass)
		{
			Context.AddError(FText::Format(LOCTEXT("SpawnProfileMissingClass", "Spawn profile '{0}' has no ProjectileClass."), FText::FromName(Pair.Key)));
			Result = EDataValidationResult::Invalid;
		}
		if (!SpawnInfo.ProjectileDefinition)
		{
			Context.AddWarning(FText::Format(LOCTEXT("SpawnProfileMissingDefinition", "Spawn profile '{0}' has no ProjectileDefinition. The spawned actor must provide one."), FText::FromName(Pair.Key)));
		}
		if (SpawnInfo.bOverrideInitialSpeed && SpawnInfo.InitialSpeed <= 0.0f)
		{
			Context.AddWarning(FText::Format(LOCTEXT("SpawnProfileInvalidSpeed", "Spawn profile '{0}' overrides speed with a non-positive value."), FText::FromName(Pair.Key)));
		}
	}

	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
