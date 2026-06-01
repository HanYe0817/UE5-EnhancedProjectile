// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeComponent.h"
#include "EnhancedProjectileStateTreeComponent.generated.h"

class UStateTree;

UCLASS(ClassGroup = AI, meta = (BlueprintSpawnableComponent))
class ENHANCEDPROJECTILE_API UEnhancedProjectileStateTreeComponent : public UStateTreeComponent
{
	GENERATED_BODY()

public:
	UEnhancedProjectileStateTreeComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category = "Enhanced Projectile|StateTree")
	void SetProjectileStateTree(UStateTree* NewStateTree, bool bRestartIfRunning = true);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
