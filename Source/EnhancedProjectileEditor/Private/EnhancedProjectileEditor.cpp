// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "EnhancedProjectileEditor.h"

#include "Brushes/SlateImageBrush.h"
#include "Interfaces/IPluginManager.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SEnhancedProjectileSimulator.h"

#define LOCTEXT_NAMESPACE "EnhancedProjectileEditor"

namespace UE::EnhancedProjectile::Editor
{
	static const FName SimulatorTabName(TEXT("EnhancedProjectileSimulator"));
	static const FName SimulatorStyleSetName(TEXT("EnhancedProjectileEditorStyle"));
	static const FName SimulatorTabIconName(TEXT("EnhancedProjectile.SimulatorTabIcon"));
	static const FName SimulatorMenuIconName(TEXT("EnhancedProjectile.SimulatorMenuIcon"));
}

void FEnhancedProjectileEditorModule::StartupModule()
{
	RegisterStyle();

	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		UE::EnhancedProjectile::Editor::SimulatorTabName,
		FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
		{
			TSharedRef<SDockTab> SimulatorTab = SNew(SDockTab)
				.TabRole(ETabRole::NomadTab)
				.Label(LOCTEXT("SimulatorTabTitle", "Enhanced Projectile Simulator"));
			SimulatorTab->SetTabIcon(FSlateIcon(
				UE::EnhancedProjectile::Editor::SimulatorStyleSetName,
				UE::EnhancedProjectile::Editor::SimulatorTabIconName).GetIcon());

			SimulatorTab->SetContent(
				SNew(SEnhancedProjectileSimulator)
				.OwnerTab(SimulatorTab));

			return SimulatorTab;
		}))
		.SetDisplayName(LOCTEXT("SimulatorTabTitle", "Enhanced Projectile Simulator"))
		.SetTooltipText(LOCTEXT("SimulatorTabTooltip", "Preview and debug EnhancedProjectile definitions and StateTrees."))
		.SetIcon(FSlateIcon(
			UE::EnhancedProjectile::Editor::SimulatorStyleSetName,
			UE::EnhancedProjectile::Editor::SimulatorTabIconName));

	ToolMenusStartupHandle = UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FEnhancedProjectileEditorModule::RegisterMenus));
}

void FEnhancedProjectileEditorModule::ShutdownModule()
{
	UnregisterMenus();

	if (UToolMenus::IsToolMenuUIEnabled())
	{
		UToolMenus::UnRegisterStartupCallback(ToolMenusStartupHandle);
	}

	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UE::EnhancedProjectile::Editor::SimulatorTabName);
	UnregisterStyle();
}

void FEnhancedProjectileEditorModule::OpenSimulatorTab()
{
	FGlobalTabmanager::Get()->TryInvokeTab(UE::EnhancedProjectile::Editor::SimulatorTabName);
}

void FEnhancedProjectileEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Window"));
	FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("WindowLayout"));
	Section.AddMenuEntry(
		TEXT("OpenEnhancedProjectileSimulator"),
		LOCTEXT("OpenSimulatorLabel", "Enhanced Projectile Simulator"),
		LOCTEXT("OpenSimulatorTooltip", "Open the Enhanced Projectile simulation editor tool."),
		FSlateIcon(
			UE::EnhancedProjectile::Editor::SimulatorStyleSetName,
			UE::EnhancedProjectile::Editor::SimulatorMenuIconName),
		FUIAction(FExecuteAction::CreateRaw(this, &FEnhancedProjectileEditorModule::OpenSimulatorTab)));
}

void FEnhancedProjectileEditorModule::RegisterStyle()
{
	if (StyleSet.IsValid())
	{
		return;
	}

	StyleSet = MakeShared<FSlateStyleSet>(UE::EnhancedProjectile::Editor::SimulatorStyleSetName);
	if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("EnhancedProjectile")))
	{
		StyleSet->SetContentRoot(Plugin->GetBaseDir() / TEXT("Resources"));
	}

	const FVector2D Icon16(16.0f, 16.0f);
	const FVector2D Icon20(20.0f, 20.0f);
	const FString IconPath = StyleSet->RootToContentDir(TEXT("EnhancedProjectileSimulator_Icon.svg"));
	StyleSet->Set(UE::EnhancedProjectile::Editor::SimulatorTabIconName, new FSlateVectorImageBrush(IconPath, Icon16));
	StyleSet->Set(UE::EnhancedProjectile::Editor::SimulatorMenuIconName, new FSlateVectorImageBrush(IconPath, Icon20));
	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void FEnhancedProjectileEditorModule::UnregisterStyle()
{
	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		ensure(StyleSet.IsUnique());
		StyleSet.Reset();
	}
}

void FEnhancedProjectileEditorModule::UnregisterMenus()
{
	if (UToolMenus::IsToolMenuUIEnabled())
	{
		UToolMenus::UnregisterOwner(this);
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FEnhancedProjectileEditorModule, EnhancedProjectileEditor)
