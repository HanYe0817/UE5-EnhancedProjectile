// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileStateTreeSchema.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileLibrary.h"

UEnhancedProjectileStateTreeSchema::UEnhancedProjectileStateTreeSchema()
{
	ContextActorClass = AEnhancedProjectileBase::StaticClass();
}

bool UEnhancedProjectileStateTreeSchema::IsStructAllowed(const UScriptStruct* InStruct) const
{
	return Super::IsStructAllowed(InStruct);
}

bool UEnhancedProjectileStateTreeSchema::IsClassAllowed(const UClass* InClass) const
{
	return Super::IsClassAllowed(InClass)
		|| (InClass && InClass->IsChildOf(UEnhancedProjectileSpawnContextComponent::StaticClass()));
}
