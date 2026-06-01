// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Widgets/SEnhancedProjectileSimulator.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetToolsModule.h"
#include "Blueprint/BlueprintSupport.h"
#include "ContentBrowserModule.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileSimulationScenario.h"
#include "FileHelpers.h"
#include "Framework/Docking/LayoutService.h"
#include "Framework/Docking/WorkspaceItem.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GameFramework/Actor.h"
#include "IDetailsView.h"
#include "IAssetTools.h"
#include "Modules/ModuleManager.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PropertyEditorModule.h"
#include "PropertyCustomizationHelpers.h"
#include "ScopedTransaction.h"
#include "Simulation/EnhancedProjectileSimulationController.h"
#include "StateTree.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditorData.h"
#include "StateTreeEditingSubsystem.h"
#include "StateTreeState.h"
#include "StateTreeViewModel.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateIconFinder.h"
#if WITH_STATETREE_TRACE_DEBUGGER
#include "Debugger/StateTreeDebugger.h"
#endif
#include "Subsystems/AssetEditorSubsystem.h"
#include "Framework/Commands/UICommandList.h"
#include "Viewport/SEnhancedProjectilePreviewViewport.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "EnhancedProjectileSimulator"

DEFINE_LOG_CATEGORY_STATIC(LogEnhancedProjectileSimulator, Log, All);

namespace
{
const FName AssetsTabId(TEXT("EnhancedProjectileSimulator.Assets"));
const FName ViewportTabId(TEXT("EnhancedProjectileSimulator.Viewport"));
const FName ScenarioDetailsTabId(TEXT("EnhancedProjectileSimulator.ScenarioDetails"));
const FName DefinitionDetailsTabId(TEXT("EnhancedProjectileSimulator.DefinitionDetails"));
const FName StateTreeTabId(TEXT("EnhancedProjectileSimulator.StateTree"));
const FName StateTreeSelectionDetailsTabId(TEXT("EnhancedProjectileSimulator.StateTreeSelectionDetails"));
const FName StateTreeAssetDetailsTabId(TEXT("EnhancedProjectileSimulator.StateTreeAssetDetails"));
const FName WorldOutlinerTabId(TEXT("EnhancedProjectileSimulator.WorldOutliner"));
const FName ActorDetailsTabId(TEXT("EnhancedProjectileSimulator.ActorDetails"));
const FName SimulatorPreviewSourceTag(TEXT("EnhancedProjectile.Source"));
const FName SimulatorPreviewAttachedSourceTag(TEXT("EnhancedProjectile.AttachedSource"));
const FName SimulatorPreviewTargetTag(TEXT("EnhancedProjectile.Target"));
const FName SimulatorPreviewObstacleTag(TEXT("EnhancedProjectile.Obstacle"));
const FName SimulatorPreviewProjectileTag(TEXT("EnhancedProjectile.Projectile"));

TSharedRef<SWidget> MakeIconTextContent(const FSlateBrush* Icon, const FText& Text)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 4.0f, 0.0f)
		[
			SNew(SImage)
			.Image(Icon)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Text)
		];
}

TSharedRef<SWidget> MakePanelSeparator()
{
	return SNew(SSeparator)
		.Orientation(Orient_Horizontal)
		.Thickness(1.0f);
}

FString FormatCompilerMessageLine(const TSharedRef<FTokenizedMessage>& Message)
{
	return FString::Printf(
		TEXT("%s: %s"),
		*FTokenizedMessage::GetSeverityText(Message->GetSeverity()).ToString(),
		*Message->ToText().ToString());
}

FString GetActorDisplayString(const AActor* Actor)
{
	if (!Actor)
	{
		return TEXT("None");
	}

#if WITH_EDITOR
	return Actor->GetActorLabel();
#else
	return Actor->GetName();
#endif
}

FText GetPreviewActorRoleText(const AActor* Actor)
{
	if (!Actor)
	{
		return FText::GetEmpty();
	}
	if (Actor->IsA<AEnhancedProjectileBase>() || Actor->ActorHasTag(SimulatorPreviewProjectileTag))
	{
		return LOCTEXT("WorldOutlinerRoleProjectile", "Projectile");
	}
	if (Actor->ActorHasTag(SimulatorPreviewSourceTag))
	{
		return LOCTEXT("WorldOutlinerRoleSource", "Source");
	}
	if (Actor->ActorHasTag(SimulatorPreviewAttachedSourceTag))
	{
		return LOCTEXT("WorldOutlinerRoleAttachedSource", "Attached Source");
	}
	if (Actor->ActorHasTag(SimulatorPreviewTargetTag))
	{
		return LOCTEXT("WorldOutlinerRoleTarget", "Target");
	}
	if (Actor->ActorHasTag(SimulatorPreviewObstacleTag))
	{
		return LOCTEXT("WorldOutlinerRoleObstacle", "Obstacle");
	}
	return LOCTEXT("WorldOutlinerRoleActor", "Actor");
}

FText GetActorLocationText(const AActor* Actor)
{
	if (!Actor)
	{
		return FText::GetEmpty();
	}

	const FVector Location = Actor->GetActorLocation();
	return FText::FromString(FString::Printf(TEXT("X %.0f  Y %.0f  Z %.0f"), Location.X, Location.Y, Location.Z));
}

FString BuildActorSearchText(const AActor* Actor)
{
	if (!Actor)
	{
		return FString();
	}

	return FString::Printf(
		TEXT("%s %s %s"),
		*GetActorDisplayString(Actor),
		*Actor->GetClass()->GetName(),
		*GetPreviewActorRoleText(Actor).ToString());
}

uint32 BuildActorListSignature(const TArray<TWeakObjectPtr<AActor>>& Actors)
{
	uint32 Signature = GetTypeHash(Actors.Num());
	for (const TWeakObjectPtr<AActor>& ActorPtr : Actors)
	{
		const AActor* Actor = ActorPtr.Get();
		if (!Actor)
		{
			continue;
		}

		Signature = HashCombine(Signature, GetTypeHash(Actor->GetUniqueID()));
		Signature = HashCombine(Signature, GetTypeHash(Actor->GetClass()->GetFName()));
	}
	return Signature;
}

FString GetImpactPolicyName(EEnhancedProjectileImpactPolicy ImpactPolicy)
{
	switch (ImpactPolicy)
	{
	case EEnhancedProjectileImpactPolicy::Bounce:
		return TEXT("Bounce");
	case EEnhancedProjectileImpactPolicy::Pierce:
		return TEXT("Pierce");
	case EEnhancedProjectileImpactPolicy::Detonate:
		return TEXT("Detonate");
	case EEnhancedProjectileImpactPolicy::Ignore:
		return TEXT("Ignore");
	case EEnhancedProjectileImpactPolicy::Stop:
	default:
		return TEXT("Stop");
	}
}

FString GetPresetName(EEnhancedProjectileSimulationPreset Preset)
{
	switch (Preset)
	{
	case EEnhancedProjectileSimulationPreset::WalledArena:
		return TEXT("Walls");
	case EEnhancedProjectileSimulationPreset::MovingTarget:
		return TEXT("Moving");
	case EEnhancedProjectileSimulationPreset::SocketSource:
		return TEXT("Socket");
	case EEnhancedProjectileSimulationPreset::OpenRange:
	default:
		return TEXT("Open");
	}
}

const TCHAR* GetDesignerTemplateName(EEnhancedProjectileDesignerTemplate TemplateType)
{
	switch (TemplateType)
	{
	case EEnhancedProjectileDesignerTemplate::Homing:
		return TEXT("Homing");
	case EEnhancedProjectileDesignerTemplate::Bouncy:
		return TEXT("Bouncy");
	case EEnhancedProjectileDesignerTemplate::Pierce:
		return TEXT("Pierce");
	case EEnhancedProjectileDesignerTemplate::ImpactDetonate:
		return TEXT("ImpactDetonate");
	case EEnhancedProjectileDesignerTemplate::GrenadeArc:
		return TEXT("GrenadeArc");
	case EEnhancedProjectileDesignerTemplate::ScatterArrow:
		return TEXT("ScatterArrow");
	case EEnhancedProjectileDesignerTemplate::Straight:
	default:
		return TEXT("Straight");
	}
}

EEnhancedProjectileDesignerTemplate InferDesignerTemplateFromDefinition(const UEnhancedProjectileDefinition* Definition)
{
	if (!Definition)
	{
		return EEnhancedProjectileDesignerTemplate::ImpactDetonate;
	}

	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Bounce)
	{
		return EEnhancedProjectileDesignerTemplate::Bouncy;
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce)
	{
		return EEnhancedProjectileDesignerTemplate::Pierce;
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Detonate && Definition->Movement.GravityScale > 0.5f)
	{
		return EEnhancedProjectileDesignerTemplate::GrenadeArc;
	}
	for (const FEnhancedProjectileResponseRule& Rule : Definition->SurfaceResponses)
	{
		if (Rule.bSpawnChildren && Rule.SpawnCount > 1)
		{
			return EEnhancedProjectileDesignerTemplate::ScatterArrow;
		}
	}
	for (const FEnhancedProjectileResponseRule& Rule : Definition->TargetResponses)
	{
		if (Rule.bSpawnChildren && Rule.SpawnCount > 1)
		{
			return EEnhancedProjectileDesignerTemplate::ScatterArrow;
		}
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Detonate)
	{
		return EEnhancedProjectileDesignerTemplate::ImpactDetonate;
	}
	if (Definition->Movement.HomingAcceleration > Definition->Movement.InitialSpeed * 3.0f)
	{
		return EEnhancedProjectileDesignerTemplate::Homing;
	}
	return EEnhancedProjectileDesignerTemplate::Straight;
}

FString MakeCsvCell(FString Cell)
{
	Cell.ReplaceInline(TEXT("\""), TEXT("\"\""));
	if (Cell.Contains(TEXT(",")) || Cell.Contains(TEXT("\n")) || Cell.Contains(TEXT("\r")) || Cell.Contains(TEXT("\"")))
	{
		return FString::Printf(TEXT("\"%s\""), *Cell);
	}
	return Cell;
}

struct FEnhancedProjectileTrajectoryMetrics
{
	int32 Count = 0;
	float PathDistance = 0.0f;
	float MaxDistanceFromStart = 0.0f;
	float FirstImpactTime = -1.0f;
	float EndTime = 0.0f;
};

FEnhancedProjectileTrajectoryMetrics BuildTrajectoryMetrics(const TArray<FEnhancedProjectilePreviewProjectile>& Projectiles, bool bComparisonProjectile)
{
	FEnhancedProjectileTrajectoryMetrics Metrics;
	for (const FEnhancedProjectilePreviewProjectile& Projectile : Projectiles)
	{
		if (Projectile.bComparisonProjectile != bComparisonProjectile || Projectile.TrajectoryPoints.Num() == 0)
		{
			continue;
		}

		++Metrics.Count;
		const FVector StartLocation = Projectile.TrajectoryPoints[0].Location;
		for (int32 Index = 1; Index < Projectile.TrajectoryPoints.Num(); ++Index)
		{
			const FEnhancedProjectileTrajectoryPoint& PreviousPoint = Projectile.TrajectoryPoints[Index - 1];
			const FEnhancedProjectileTrajectoryPoint& CurrentPoint = Projectile.TrajectoryPoints[Index];
			Metrics.PathDistance += FVector::Distance(PreviousPoint.Location, CurrentPoint.Location);
			Metrics.MaxDistanceFromStart = FMath::Max(Metrics.MaxDistanceFromStart, FVector::Distance(StartLocation, CurrentPoint.Location));
			Metrics.EndTime = FMath::Max(Metrics.EndTime, CurrentPoint.TimeSeconds);
			if (CurrentPoint.bHasImpacted && Metrics.FirstImpactTime < 0.0f)
			{
				Metrics.FirstImpactTime = CurrentPoint.TimeSeconds;
			}
		}
	}
	return Metrics;
}

FString FormatMetricsLine(const TCHAR* Label, const FEnhancedProjectileTrajectoryMetrics& Metrics)
{
	if (Metrics.Count <= 0)
	{
		return FString::Printf(TEXT("%s: no projectile"), Label);
	}

	const float AverageSpeed = Metrics.EndTime > UE_KINDA_SMALL_NUMBER ? Metrics.PathDistance / Metrics.EndTime : 0.0f;
	const FString ImpactText = Metrics.FirstImpactTime >= 0.0f
		? FString::Printf(TEXT("%.2fs"), Metrics.FirstImpactTime)
		: TEXT("none");

	return FString::Printf(
		TEXT("%s: count=%d firstImpact=%s maxDistance=%.0f path=%.0f avgSpeed=%.0f"),
		Label,
		Metrics.Count,
		*ImpactText,
		Metrics.MaxDistanceFromStart,
		Metrics.PathDistance,
		AverageSpeed);
}

FString BuildControllerMetricsText(const FEnhancedProjectileSimulationController& Controller)
{
	const TArray<FEnhancedProjectilePreviewProjectile>& Projectiles = Controller.GetPreviewProjectiles();
	const FEnhancedProjectileTrajectoryMetrics AMetrics = BuildTrajectoryMetrics(Projectiles, false);
	const FEnhancedProjectileTrajectoryMetrics BMetrics = BuildTrajectoryMetrics(Projectiles, true);
	const FEnhancedProjectileDebugSnapshot Snapshot = Controller.GetDebugProjectile()
		? Controller.GetDebugProjectile()->GetDebugSnapshot()
		: FEnhancedProjectileDebugSnapshot();
	const FString HealthText = Snapshot.bHealthEnabled
		? FString::Printf(TEXT("Health=%.1f/%.1f Hits=%d Depleted=%s"), Snapshot.CurrentHealth, Snapshot.MaxHealth, Snapshot.ExternalHitCount, Snapshot.bHealthDepleted ? TEXT("true") : TEXT("false"))
		: TEXT("Health=disabled");
	return FString::Printf(
		TEXT("%s\n%s\nWorldTicks=%d ManualTicks=%d Spawned=%d Live=%d Bounce=%d SurfaceTags=%d TargetTags=%d ResponseTags=%d %s"),
		*FormatMetricsLine(TEXT("A"), AMetrics),
		*FormatMetricsLine(TEXT("B"), BMetrics),
		Controller.GetWorldTickCount(),
		Controller.GetManualProjectileTickCount(),
		Controller.GetSpawnedProjectileCount(),
		Controller.GetLiveProjectileCount(),
		Snapshot.BounceCount,
		Snapshot.SurfaceTags.Num(),
		Snapshot.TargetTags.Num(),
		Snapshot.ResponseTags.Num(),
		*HealthText);
}

FString GetDefinitionValidationSummary(const UEnhancedProjectileDefinition* Definition)
{
	if (!Definition)
	{
		return TEXT("Error: no Definition");
	}
	if (Definition->CollisionRadius <= UE_KINDA_SMALL_NUMBER || Definition->Movement.InitialSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		return TEXT("Error");
	}
	if (Definition->Health.bEnableHealth && Definition->Health.MaxHealth <= UE_KINDA_SMALL_NUMBER)
	{
		return TEXT("Error");
	}
	if (!Definition->StateTreeAsset || Definition->LifeSeconds <= UE_KINDA_SMALL_NUMBER || (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce && Definition->MaxPierceCount <= 0))
	{
		return TEXT("Warning");
	}
	if (Definition->Health.DepletedPolicy == EEnhancedProjectileHealthDepletedPolicy::Split && Definition->Health.SplitSpawnProfileName == NAME_None)
	{
		return TEXT("Warning");
	}
	for (const FEnhancedProjectileResponseRule& Rule : Definition->SurfaceResponses)
	{
		if ((Rule.TagQuery.IsEmpty() && !Rule.bMatchIfQueryEmpty) || (Rule.bSpawnChildren && Rule.SpawnProfileName != NAME_None && !Definition->SpawnProjectiles.Contains(Rule.SpawnProfileName)) || (Rule.bPlayFX && Rule.FXProfileName != NAME_None && !Definition->FX.Contains(Rule.FXProfileName)))
		{
			return TEXT("Warning");
		}
	}
	for (const FEnhancedProjectileResponseRule& Rule : Definition->TargetResponses)
	{
		if ((Rule.TagQuery.IsEmpty() && !Rule.bMatchIfQueryEmpty) || (Rule.bSpawnChildren && Rule.SpawnProfileName != NAME_None && !Definition->SpawnProjectiles.Contains(Rule.SpawnProfileName)) || (Rule.bPlayFX && Rule.FXProfileName != NAME_None && !Definition->FX.Contains(Rule.FXProfileName)))
		{
			return TEXT("Warning");
		}
	}
	return TEXT("Ready");
}
}

void SEnhancedProjectileSimulator::Construct(const FArguments& InArgs)
{
	SimulationController = MakeShared<FEnhancedProjectileSimulationController>();
	StateTreeCommandList = MakeShared<FUICommandList>();
	ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintDefaultStatus", "Any Blueprint path is accepted when its generated class derives from AEnhancedProjectileBase.");
	StateTreeCompileStatusText = LOCTEXT("StateTreeCompileDefaultStatus", "Select a StateTree, then use Compile to validate generated runtime data.");
	BatchValidationText = LOCTEXT("BatchValidationDefaultStatus", "Batch validation has not run.");

	FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	FDetailsViewArgs DetailsViewArgs;
	DetailsViewArgs.bAllowSearch = true;
	DetailsViewArgs.bHideSelectionTip = true;
	DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	DetailsViewArgs.ViewIdentifier = TEXT("EnhancedProjectileSimulatorDetails");

	ScenarioDetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
	ScenarioDetailsView->OnFinishedChangingProperties().AddSP(this, &SEnhancedProjectileSimulator::HandleScenarioDetailsChanged);

	DefinitionDetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
	DefinitionDetailsView->OnFinishedChangingProperties().AddSP(this, &SEnhancedProjectileSimulator::HandleDefinitionDetailsChanged);

	StateTreeSelectionDetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
	StateTreeSelectionDetailsView->OnFinishedChangingProperties().AddSP(this, &SEnhancedProjectileSimulator::HandleStateTreeSelectionDetailsChanged);

	StateTreeAssetDetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
	StateTreeAssetDetailsView->OnFinishedChangingProperties().AddSP(this, &SEnhancedProjectileSimulator::HandleStateTreeAssetDetailsChanged);

	FDetailsViewArgs ActorDetailsViewArgs = DetailsViewArgs;
	ActorDetailsViewArgs.ViewIdentifier = TEXT("EnhancedProjectileSimulatorActorDetails");
	ActorDetailsView = PropertyEditorModule.CreateDetailView(ActorDetailsViewArgs);
	ActorDetailsView->OnFinishedChangingProperties().AddSP(this, &SEnhancedProjectileSimulator::HandleActorDetailsChanged);

	OwnerTab = InArgs._OwnerTab;
	if (!OwnerTab.IsValid())
	{
		FallbackOwnerTab = SNew(SDockTab)
			.TabRole(ETabRole::NomadTab)
			.Label(LOCTEXT("FallbackOwnerTabLabel", "Enhanced Projectile Simulator"));
		OwnerTab = FallbackOwnerTab;
	}

	SimulatorWorkspaceRoot = FWorkspaceItem::NewGroup(LOCTEXT("SimulatorWindowMenuRoot", "Enhanced Projectile Simulator"));
	SimulatorWorkspaceGroup = SimulatorWorkspaceRoot->AddGroup(LOCTEXT("SimulatorPanelsWindowMenuGroup", "Panels"));

	SimulatorTabManager = FGlobalTabmanager::Get()->NewTabManager(OwnerTab.ToSharedRef());
	SimulatorTabManager->SetOnPersistLayout(FTabManager::FOnPersistLayout::CreateSP(this, &SEnhancedProjectileSimulator::HandlePersistLayout));
	RegisterTabSpawners();

	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(6.0f, 4.0f)
		[
			MakeToolbar()
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(6.0f, 0.0f, 6.0f, 6.0f)
		[
			SAssignNew(DockAreaContainer, SBox)
		]
	];

	RestoreLayout(FLayoutSaveRestore::LoadFromConfig(GEditorLayoutIni, MakeDefaultLayout()));

	SimulationController->LoadReturnToSourceSample();
	RefreshProjectileGallery();
	RefreshDetailsViews();
	RefreshStateTreeEditor();
	RefreshWorldOutliner(true);
}

SEnhancedProjectileSimulator::~SEnhancedProjectileSimulator()
{
	if (ActiveStateTreeViewModel.IsValid())
	{
		ActiveStateTreeViewModel->GetOnSelectionChanged().RemoveAll(this);
	}

	if (SimulatorTabManager.IsValid())
	{
		UnregisterTabSpawners();
		SimulatorTabManager->CloseAllAreas();
		SimulatorTabManager.Reset();
	}
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeToolbar()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				MakeWindowMenuBar()
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(8.0f, 3.0f))
				.ToolTipText(LOCTEXT("PlayPauseTooltip", "Play or pause the preview simulation."))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandlePlayPauseClicked)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.0f, 0.0f, 4.0f, 0.0f)
					[
						SNew(SImage)
						.Image(this, &SEnhancedProjectileSimulator::GetPlayPauseIcon)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(this, &SEnhancedProjectileSimulator::GetPlayPauseText)
					]
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(8.0f, 3.0f))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleStepClicked)
				[
					MakeIconTextContent(FAppStyle::GetBrush("PlayWorld.SingleFrameAdvance.Small"), LOCTEXT("Step", "Step"))
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(8.0f, 3.0f))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleResetClicked)
				[
					MakeIconTextContent(FAppStyle::GetBrush("AnimEditor.RefreshButton"), LOCTEXT("Reset", "Reset"))
				]
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			.Padding(10.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &SEnhancedProjectileSimulator::GetStatusText)
				.AutoWrapText(false)
			]
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeWindowMenuBar()
{
	FMenuBarBuilder MenuBarBuilder { TSharedPtr<FUICommandList>() };
	MenuBarBuilder.AddPullDownMenu(
		LOCTEXT("WindowMenuLabel", "Window"),
		LOCTEXT("WindowMenuTooltip", "Restore closed Simulator panels or reset the panel layout."),
		FNewMenuDelegate::CreateSP(this, &SEnhancedProjectileSimulator::PopulateWindowMenu));
	return MenuBarBuilder.MakeWidget();
}

void SEnhancedProjectileSimulator::RegisterTabSpawners()
{
	if (!SimulatorTabManager.IsValid() || !SimulatorWorkspaceGroup.IsValid())
	{
		return;
	}

	SimulatorTabManager->RegisterTabSpawner(AssetsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnAssetsTab))
		.SetDisplayName(LOCTEXT("AssetsTabTitle", "Assets"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.RecentAssets"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(ViewportTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnViewportTab))
		.SetDisplayName(LOCTEXT("ViewportTabTitle", "Viewport"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.ViewportScalability"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(ScenarioDetailsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnScenarioDetailsTab))
		.SetDisplayName(LOCTEXT("ScenarioDetailsTabTitle", "Scenario Details"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Details"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(DefinitionDetailsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnDefinitionDetailsTab))
		.SetDisplayName(LOCTEXT("DefinitionDetailsTabTitle", "Definition Details"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Blueprint"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(StateTreeTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnStateTreeTab))
		.SetDisplayName(LOCTEXT("StateTreeTabTitle", "StateTree"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Blueprint.CompileStatus.Background"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(StateTreeSelectionDetailsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnStateTreeSelectionDetailsTab))
		.SetDisplayName(LOCTEXT("StateTreeSelectionDetailsTabTitle", "Selection Details"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Toolbar.Details"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(StateTreeAssetDetailsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnStateTreeAssetDetailsTab))
		.SetDisplayName(LOCTEXT("StateTreeAssetDetailsTabTitle", "Asset Details"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Audit"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(WorldOutlinerTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnWorldOutlinerTab))
		.SetDisplayName(LOCTEXT("WorldOutlinerTabTitle", "World Outliner"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.World"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
	SimulatorTabManager->RegisterTabSpawner(ActorDetailsTabId, FOnSpawnTab::CreateSP(this, &SEnhancedProjectileSimulator::SpawnActorDetailsTab))
		.SetDisplayName(LOCTEXT("ActorDetailsTabTitle", "Actor Details"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Details"))
		.SetGroup(SimulatorWorkspaceGroup.ToSharedRef());
}

void SEnhancedProjectileSimulator::UnregisterTabSpawners()
{
	if (!SimulatorTabManager.IsValid())
	{
		return;
	}

	SimulatorTabManager->UnregisterTabSpawner(AssetsTabId);
	SimulatorTabManager->UnregisterTabSpawner(ViewportTabId);
	SimulatorTabManager->UnregisterTabSpawner(ScenarioDetailsTabId);
	SimulatorTabManager->UnregisterTabSpawner(DefinitionDetailsTabId);
	SimulatorTabManager->UnregisterTabSpawner(StateTreeTabId);
	SimulatorTabManager->UnregisterTabSpawner(StateTreeSelectionDetailsTabId);
	SimulatorTabManager->UnregisterTabSpawner(StateTreeAssetDetailsTabId);
	SimulatorTabManager->UnregisterTabSpawner(WorldOutlinerTabId);
	SimulatorTabManager->UnregisterTabSpawner(ActorDetailsTabId);
}

TSharedRef<FTabManager::FLayout> SEnhancedProjectileSimulator::MakeDefaultLayout() const
{
	return FTabManager::NewLayout("EnhancedProjectileSimulatorLayout_v6")
		->AddArea
		(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Vertical)
			->Split
			(
				FTabManager::NewSplitter()
				->SetOrientation(Orient_Horizontal)
				->SetSizeCoefficient(0.56f)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.22f)
					->AddTab(AssetsTabId, ETabState::OpenedTab)
					->SetForegroundTab(AssetsTabId)
				)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.55f)
					->AddTab(ViewportTabId, ETabState::OpenedTab)
					->SetForegroundTab(ViewportTabId)
				)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.23f)
					->AddTab(DefinitionDetailsTabId, ETabState::OpenedTab)
					->AddTab(ScenarioDetailsTabId, ETabState::OpenedTab)
					->SetForegroundTab(ScenarioDetailsTabId)
				)
			)
			->Split
			(
				FTabManager::NewSplitter()
				->SetOrientation(Orient_Horizontal)
				->SetSizeCoefficient(0.44f)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.48f)
					->AddTab(StateTreeTabId, ETabState::OpenedTab)
					->SetForegroundTab(StateTreeTabId)
				)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.22f)
					->AddTab(WorldOutlinerTabId, ETabState::OpenedTab)
					->SetForegroundTab(WorldOutlinerTabId)
				)
				->Split
				(
					FTabManager::NewStack()
					->SetSizeCoefficient(0.30f)
					->AddTab(StateTreeAssetDetailsTabId, ETabState::OpenedTab)
					->AddTab(StateTreeSelectionDetailsTabId, ETabState::OpenedTab)
					->AddTab(ActorDetailsTabId, ETabState::OpenedTab)
					->SetForegroundTab(ActorDetailsTabId)
				)
			)
		);
}

void SEnhancedProjectileSimulator::RestoreLayout(const TSharedRef<FTabManager::FLayout>& Layout)
{
	if (!SimulatorTabManager.IsValid() || !DockAreaContainer.IsValid())
	{
		return;
	}

	const TSharedPtr<SWindow> ParentWindow = OwnerTab.IsValid() ? OwnerTab->GetParentWindow() : TSharedPtr<SWindow>();
	TSharedPtr<SWidget> RestoredWidget = SimulatorTabManager->RestoreFrom(Layout, ParentWindow);
	DockAreaContainer->SetContent(RestoredWidget.IsValid() ? RestoredWidget.ToSharedRef() : SNullWidget::NullWidget);
}

void SEnhancedProjectileSimulator::PopulateWindowMenu(FMenuBuilder& MenuBuilder)
{
	if (SimulatorTabManager.IsValid() && SimulatorWorkspaceRoot.IsValid())
	{
		SimulatorTabManager->PopulateTabSpawnerMenu(MenuBuilder, SimulatorWorkspaceRoot.ToSharedRef());
	}

	MenuBuilder.AddMenuSeparator();
	MenuBuilder.AddMenuEntry(
		LOCTEXT("RestoreDefaultLayoutLabel", "Restore Default Layout"),
		LOCTEXT("RestoreDefaultLayoutTooltip", "Reopen every Simulator panel and restore the default docking layout."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"),
		FUIAction(FExecuteAction::CreateSP(this, &SEnhancedProjectileSimulator::RestoreDefaultLayout)));
}

void SEnhancedProjectileSimulator::RestoreDefaultLayout()
{
	if (!SimulatorTabManager.IsValid())
	{
		return;
	}

	SimulatorTabManager->CloseAllAreas();
	const TSharedRef<FTabManager::FLayout> DefaultLayout = MakeDefaultLayout();
	FLayoutSaveRestore::SaveToConfig(GEditorLayoutIni, DefaultLayout);
	RestoreLayout(DefaultLayout);
	RefreshDetailsViews();
	RefreshStateTreeEditor();
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::HandlePersistLayout(const TSharedRef<FTabManager::FLayout>& Layout) const
{
	if (Layout->GetPrimaryArea().IsValid())
	{
		FLayoutSaveRestore::SaveToConfig(GEditorLayoutIni, Layout);
	}
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnAssetsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("AssetsTabLabel", "Assets"))
		[
			MakeAssetsPanel()
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnViewportTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("ViewportTabLabel", "Viewport"))
		[
			SAssignNew(PreviewViewport, SEnhancedProjectilePreviewViewport)
			.SimulationController(SimulationController)
			.OnActorSelected(this, &SEnhancedProjectileSimulator::HandleViewportActorSelected)
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnScenarioDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("ScenarioDetailsTabLabel", "Scenario Details"))
		[
			MakeScenarioDetailsPanel()
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnDefinitionDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("DefinitionDetailsTabLabel", "Definition Details"))
		[
			MakeDefinitionDetailsPanel()
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnStateTreeTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> Tab = SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("StateTreeTabLabel", "StateTree"))
		[
			MakeStateTreePanel()
		];

	RefreshStateTreeEditor();
	return Tab;
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnStateTreeSelectionDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("StateTreeSelectionDetailsTabLabel", "Selection Details"))
		[
			MakeStateTreeSelectionDetailsPanel()
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnStateTreeAssetDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("StateTreeAssetDetailsTabLabel", "Asset Details"))
		[
			MakeStateTreeAssetDetailsPanel()
		];
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnWorldOutlinerTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> Tab = SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("WorldOutlinerTabLabel", "World Outliner"))
		[
			MakeWorldOutlinerPanel()
		];

	RefreshWorldOutliner(true);
	return Tab;
}

TSharedRef<SDockTab> SEnhancedProjectileSimulator::SpawnActorDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		.Label(LOCTEXT("ActorDetailsTabLabel", "Actor Details"))
		[
			MakeActorDetailsPanel()
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeAssetsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(8.0f)
		[
			SNew(SScrollBox)

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("AssetsHeader", "Assets"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ScenarioLabel", "Simulation Scenario"))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UEnhancedProjectileSimulationScenario::StaticClass())
				.ObjectPath(this, &SEnhancedProjectileSimulator::GetScenarioObjectPath)
				.OnObjectChanged(this, &SEnhancedProjectileSimulator::HandleScenarioChanged)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.ToolTipText(LOCTEXT("SaveCurrentScenarioTooltip", "Create a Scenario asset from the current Definition, source, target, wall placement, and simulator options."))
				.Text(LOCTEXT("SaveCurrentScenario", "Save Current Scenario"))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleSaveCurrentScenarioClicked)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DefinitionLabel", "Projectile Definition"))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UEnhancedProjectileDefinition::StaticClass())
				.ObjectPath(this, &SEnhancedProjectileSimulator::GetDefinitionObjectPath)
				.OnObjectChanged(this, &SEnhancedProjectileSimulator::HandleDefinitionChanged)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ComparisonDefinitionLabel", "A/B Comparison Definition"))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				[
					SNew(SObjectPropertyEntryBox)
					.AllowedClass(UEnhancedProjectileDefinition::StaticClass())
					.ObjectPath(this, &SEnhancedProjectileSimulator::GetComparisonDefinitionObjectPath)
					.OnObjectChanged(this, &SEnhancedProjectileSimulator::HandleComparisonDefinitionChanged)
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(4.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(8.0f, 3.0f))
					.ToolTipText(LOCTEXT("ClearComparisonDefinitionTooltip", "Clear the B-side comparison Definition."))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleClearComparisonDefinitionClicked)
					[
						MakeIconTextContent(FAppStyle::GetBrush("Icons.Delete"), LOCTEXT("ClearComparisonDefinition", "Clear"))
					]
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("StateTreeLabel", "StateTree Override"))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UStateTree::StaticClass())
				.ObjectPath(this, &SEnhancedProjectileSimulator::GetStateTreeObjectPath)
				.OnObjectChanged(this, &SEnhancedProjectileSimulator::HandleStateTreeChanged)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("BlueprintLabel", "Projectile Blueprint"))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UBlueprint::StaticClass())
				.ObjectPath(this, &SEnhancedProjectileSimulator::GetProjectileBlueprintObjectPath)
				.OnShouldFilterAsset(this, &SEnhancedProjectileSimulator::ShouldFilterProjectileBlueprint)
				.OnObjectChanged(this, &SEnhancedProjectileSimulator::HandleProjectileBlueprintChanged)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(this, &SEnhancedProjectileSimulator::GetProjectileBlueprintStatusText)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SourceSetupHeader", "Source Setup"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(this, &SEnhancedProjectileSimulator::GetSourceSetupText)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.ToolTipText(LOCTEXT("UseLauncherSourceTooltip", "Use an editable launcher actor. Its viewport rotation becomes the firing direction unless Aim At Target is enabled."))
					.Text(LOCTEXT("UseLauncherSource", "Launcher"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleUseLauncherSourceClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.ToolTipText(LOCTEXT("UseCharacterSourceTooltip", "Use a character source. Fire from a character mesh socket or an attached weapon configured in Scenario Details."))
					.Text(LOCTEXT("UseCharacterSource", "Character"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleUseCharacterSourceClicked)
				]
				+ SUniformGridPanel::Slot(0, 1)
				[
					SNew(SButton)
					.ToolTipText(LOCTEXT("AddWallTooltip", "Add a visible wall obstacle in front of the current source, then edit it from the World Outliner or viewport."))
					.Text(LOCTEXT("AddWall", "Add Wall"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleAddWallClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.ToolTipText(LOCTEXT("ClearWorldProjectilesTooltip", "Destroy every EnhancedProjectile actor in the simulator preview world and clear the current trajectory."))
				.Text(LOCTEXT("ClearWorldProjectiles", "Clear Projectiles"))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleClearWorldProjectilesClicked)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ValidationHeader", "Designer Validation"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
				.Padding(6.0f)
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.ColorAndOpacity(this, &SEnhancedProjectileSimulator::GetDesignerValidationColor)
					.Text(this, &SEnhancedProjectileSimulator::GetDesignerValidationText)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.ToolTipText(LOCTEXT("AutoFixValidationTooltip", "Apply conservative defaults for common invalid projectile values."))
				.Text(LOCTEXT("AutoFixValidation", "Auto-Fix Validation"))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleAutoFixValidationClicked)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("CompactTuningHeader", "Compact Tuning"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TuneSpeed", "Speed"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<float>)
						.MinValue(0.0f)
						.MaxValue(20000.0f)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->Movement.InitialSpeed : 0.0f; })
						.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->Movement.InitialSpeed = FMath::Max(0.0f, Value);
									Definition->Movement.MaxSpeed = FMath::Max(Definition->Movement.MaxSpeed, Definition->Movement.InitialSpeed);
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TuneHealth", "Health"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<float>)
						.MinValue(0.0f)
						.MaxValue(100000.0f)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->Health.MaxHealth : 0.0f; })
						.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->Health.bEnableHealth = Value > UE_KINDA_SMALL_NUMBER;
									Definition->Health.MaxHealth = FMath::Max(0.0f, Value);
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TuneGravity", "Gravity"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<float>)
						.MinValue(-4.0f)
						.MaxValue(4.0f)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->Movement.GravityScale : 0.0f; })
						.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->Movement.GravityScale = Value;
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TuneLife", "Life"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<float>)
						.MinValue(0.0f)
						.MaxValue(120.0f)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->LifeSeconds : 0.0f; })
						.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->LifeSeconds = FMath::Max(0.0f, Value);
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TuneRadius", "Radius"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<float>)
						.MinValue(0.0f)
						.MaxValue(500.0f)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->CollisionRadius : 0.0f; })
						.OnValueCommitted_Lambda([this](float Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->CollisionRadius = FMath::Max(0.0f, Value);
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TunePierce", "Pierce"))]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SSpinBox<int32>)
						.MinValue(0)
						.MaxValue(64)
						.Value_Lambda([this]() { return SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->MaxPierceCount : 0; })
						.OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type)
						{
							if (SimulationController.IsValid())
							{
								if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
								{
									Definition->Modify();
									Definition->MaxPierceCount = FMath::Max(0, Value);
									MarkDefinitionEdited();
								}
							}
						})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 6.0f, 0.0f, 0.0f)
				[
					SNew(SUniformGridPanel)
					.SlotPadding(FMargin(2.0f))
					+ SUniformGridPanel::Slot(0, 0)[SNew(SButton).Text(LOCTEXT("PolicyStop", "Stop")).OnClicked_Lambda([this]() { if (SimulationController.IsValid()) { if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition()) { Definition->Modify(); Definition->ImpactPolicy = EEnhancedProjectileImpactPolicy::Stop; MarkDefinitionEdited(); } } return FReply::Handled(); })]
					+ SUniformGridPanel::Slot(1, 0)[SNew(SButton).Text(LOCTEXT("PolicyBounce", "Bounce")).OnClicked_Lambda([this]() { if (SimulationController.IsValid()) { if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition()) { Definition->Modify(); Definition->ImpactPolicy = EEnhancedProjectileImpactPolicy::Bounce; Definition->Movement.bShouldBounce = true; MarkDefinitionEdited(); } } return FReply::Handled(); })]
					+ SUniformGridPanel::Slot(0, 1)[SNew(SButton).Text(LOCTEXT("PolicyPierce", "Pierce")).OnClicked_Lambda([this]() { if (SimulationController.IsValid()) { if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition()) { Definition->Modify(); Definition->ImpactPolicy = EEnhancedProjectileImpactPolicy::Pierce; Definition->MaxPierceCount = FMath::Max(Definition->MaxPierceCount, 3); MarkDefinitionEdited(); } } return FReply::Handled(); })]
					+ SUniformGridPanel::Slot(1, 1)[SNew(SButton).Text(LOCTEXT("PolicyDetonate", "Detonate")).OnClicked_Lambda([this]() { if (SimulationController.IsValid()) { if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition()) { Definition->Modify(); Definition->ImpactPolicy = EEnhancedProjectileImpactPolicy::Detonate; MarkDefinitionEdited(); } } return FReply::Handled(); })]
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TemplatesHeader", "Projectile Templates"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateStraight", "Straight"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateStraightTemplateClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateHoming", "Homing"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateHomingTemplateClicked)
				]
				+ SUniformGridPanel::Slot(0, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateBouncy", "Bouncy"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateBouncyTemplateClicked)
				]
				+ SUniformGridPanel::Slot(1, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplatePierce", "Pierce"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreatePierceTemplateClicked)
				]
				+ SUniformGridPanel::Slot(0, 2)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateImpactDetonate", "Impact"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateImpactDetonateTemplateClicked)
				]
				+ SUniformGridPanel::Slot(1, 2)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateGrenadeArc", "Grenade"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateGrenadeArcTemplateClicked)
				]
				+ SUniformGridPanel::Slot(0, 3)
				[
					SNew(SButton)
					.Text(LOCTEXT("TemplateScatterArrow", "Scatter"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateScatterArrowTemplateClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.ToolTipText(LOCTEXT("CreateFullRecipeTooltip", "Create a Definition and matching Scenario asset for the current designer recipe."))
				.Text(LOCTEXT("CreateFullRecipe", "Create Full Recipe"))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleCreateRecipeClicked)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("PresetsHeader", "Presets"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("PresetOpenRange", "Open"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleLoadOpenRangePresetClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("PresetWalledArena", "Walls"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleLoadWalledArenaPresetClicked)
				]
				+ SUniformGridPanel::Slot(0, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("PresetMovingTarget", "Moving"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleLoadMovingTargetPresetClicked)
				]
				+ SUniformGridPanel::Slot(1, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("PresetSocketSource", "Socket"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleLoadSocketSourcePresetClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SamplesHeader", "Samples"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.Text(LOCTEXT("LoadReturnSample", "Load Return Sample"))
				.OnClicked(this, &SEnhancedProjectileSimulator::HandleLoadReturnSampleClicked)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 6.0f)
			[
				MakePanelSeparator()
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ComparisonMetricsHeader", "A/B Results"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
				.Padding(6.0f)
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.Text(this, &SEnhancedProjectileSimulator::GetComparisonMetricsText)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("FreezeTrajectory", "Freeze"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleFreezeTrajectoryClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("ClearFrozenTrajectory", "Clear Freeze"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleClearFrozenTrajectoryClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("BatchValidationHeader", "Batch Validation"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
				.Padding(6.0f)
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.Text(this, &SEnhancedProjectileSimulator::GetBatchValidationText)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("RunBatchValidation", "Run Batch"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleRunBatchValidationClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("ExportReport", "Export CSV"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleExportReportClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ProjectileGalleryHeader", "Projectile Gallery"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(this, &SEnhancedProjectileSimulator::GetGallerySummaryText)
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.Text(LOCTEXT("RefreshProjectileGallery", "Refresh"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleRefreshGalleryClicked)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(SBox)
				.HeightOverride(180.0f)
				[
					SAssignNew(ProjectileGalleryListView, SListView<TSharedPtr<FEnhancedProjectileGalleryItem>>)
					.ListItemsSource(&ProjectileGalleryItems)
					.SelectionMode(ESelectionMode::Single)
					.OnGenerateRow(this, &SEnhancedProjectileSimulator::GenerateProjectileGalleryRow)
					.OnSelectionChanged(this, &SEnhancedProjectileSimulator::HandleProjectileGallerySelectionChanged)
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DebugHeader", "Debug Legend"))
				.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
			]

			+ SScrollBox::Slot()
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(LOCTEXT("DebugBody", "A trajectory is cyan when armed, gray before arming, orange at impact. B comparison is magenta. Velocity is green, source guide is blue."))
			]
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeScenarioDetailsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			ScenarioDetailsView.ToSharedRef()
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeDefinitionDetailsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			DefinitionDetailsView.ToSharedRef()
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeStateTreePanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("EmbeddedStateTreeEditorHeader", "StateTree"))
					.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(8.0f, 3.0f))
					.ToolTipText(LOCTEXT("OpenStandaloneStateTreeTooltip", "Open the selected StateTree in the standalone StateTree editor."))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleOpenStandaloneStateTreeClicked)
					[
						MakeIconTextContent(FAppStyle::GetBrush("Icons.OpenInExternalEditor"), LOCTEXT("OpenStandaloneStateTree", "Open"))
					]
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(8.0f, 3.0f))
					.ToolTipText(LOCTEXT("CompileStateTreeTooltip", "Compile the selected StateTree and refresh the Simulator runtime preview."))
					.IsEnabled(this, &SEnhancedProjectileSimulator::CanCompileStateTree)
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleCompileStateTreeClicked)
					[
						MakeIconTextContent(FAppStyle::GetBrush("Blueprint.CompileStatus.Background"), LOCTEXT("CompileStateTree", "Compile"))
					]
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(8.0f, 3.0f))
					.ToolTipText(LOCTEXT("SaveStateTreeTooltip", "Save the selected StateTree asset."))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleSaveStateTreeClicked)
					[
						MakeIconTextContent(FAppStyle::GetBrush("Icons.Save"), LOCTEXT("SaveStateTree", "Save"))
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 6.0f, 0.0f)
				[
					SNew(SImage)
					.Image(this, &SEnhancedProjectileSimulator::GetStateTreeCompileStatusIcon)
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(this, &SEnhancedProjectileSimulator::GetStateTreeCompileStatusText)
					.AutoWrapText(true)
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(2.0f))
				+ SUniformGridPanel::Slot(0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("StateTreeRecipeImpact", "Impact Recipe"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleApplyImpactStateTreeRecipeClicked)
				]
				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("StateTreeRecipeHoming", "Homing Recipe"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleApplyHomingStateTreeRecipeClicked)
				]
				+ SUniformGridPanel::Slot(0, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("StateTreeRecipeReturn", "Return Recipe"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleApplyReturnStateTreeRecipeClicked)
				]
				+ SUniformGridPanel::Slot(1, 1)
				[
					SNew(SButton)
					.Text(LOCTEXT("StateTreeRecipeCluster", "Cluster Recipe"))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleApplyClusterStateTreeRecipeClicked)
				]
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SAssignNew(StateTreeEditorContainer, SBox)
			]
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeStateTreeSelectionDetailsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			StateTreeSelectionDetailsView.ToSharedRef()
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeStateTreeAssetDetailsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			StateTreeAssetDetailsView.ToSharedRef()
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeWorldOutlinerPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("WorldOutlinerHeader", "World Outliner"))
					.Font(FAppStyle::GetFontStyle(TEXT("DetailsView.CategoryFontStyle")))
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ContentPadding(FMargin(8.0f, 3.0f))
					.ToolTipText(LOCTEXT("RefreshWorldOutlinerTooltip", "Refresh the EnhancedProjectile preview world actor list."))
					.OnClicked(this, &SEnhancedProjectileSimulator::HandleRefreshWorldOutlinerClicked)
					[
						MakeIconTextContent(FAppStyle::GetBrush("Icons.Refresh"), LOCTEXT("RefreshWorldOutliner", "Refresh"))
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(SSearchBox)
				.HintText(LOCTEXT("WorldOutlinerSearchHint", "Search actors"))
				.OnTextChanged(this, &SEnhancedProjectileSimulator::HandleWorldOutlinerSearchTextChanged)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(this, &SEnhancedProjectileSimulator::GetWorldOutlinerSummaryText)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SAssignNew(WorldOutlinerListView, SListView<TSharedPtr<FEnhancedProjectileWorldOutlinerItem>>)
				.ListItemsSource(&WorldOutlinerItems)
				.SelectionMode(ESelectionMode::Single)
				.OnGenerateRow(this, &SEnhancedProjectileSimulator::GenerateWorldOutlinerRow)
				.OnSelectionChanged(this, &SEnhancedProjectileSimulator::HandleWorldOutlinerSelectionChanged)
				.OnKeyDownHandler(this, &SEnhancedProjectileSimulator::HandleWorldOutlinerKeyDown)
			]
		];
}

TSharedRef<SWidget> SEnhancedProjectileSimulator::MakeActorDetailsPanel()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(6.0f)
		[
			ActorDetailsView.ToSharedRef()
		];
}

void SEnhancedProjectileSimulator::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (SimulationController.IsValid())
	{
		SimulationController->Tick(InDeltaTime);
	}

	if (SimulationController.IsValid() && SelectedWorldActor.IsValid() && !SelectedWorldActor->IsActorBeingDestroyed())
	{
		const FTransform CurrentTransform = SelectedWorldActor->GetActorTransform();
		if (!bHasLastObservedSelectedActorTransform)
		{
			LastObservedSelectedActorTransform = CurrentTransform;
			bHasLastObservedSelectedActorTransform = true;
		}
		else if (!CurrentTransform.Equals(LastObservedSelectedActorTransform, 0.01f))
		{
			SimulationController->ApplyPreviewActorTransform(SelectedWorldActor.Get(), CurrentTransform);
			LastObservedSelectedActorTransform = SelectedWorldActor->GetActorTransform();
			if (PreviewViewport.IsValid())
			{
				PreviewViewport->InvalidatePreview();
			}
		}
	}
	else
	{
		bHasLastObservedSelectedActorTransform = false;
	}

	if (InCurrentTime >= NextWorldOutlinerRefreshTime)
	{
		RefreshWorldOutliner();
		const float RefreshInterval = SimulationController.IsValid() && SimulationController->IsPlaying() ? 0.10f : 0.35f;
		NextWorldOutlinerRefreshTime = InCurrentTime + RefreshInterval;
	}
}

FString SEnhancedProjectileSimulator::GetDefinitionObjectPath() const
{
	if (SimulationController.IsValid() && SimulationController->GetDefinition())
	{
		return SimulationController->GetDefinition()->GetPathName();
	}
	return FString();
}

FString SEnhancedProjectileSimulator::GetComparisonDefinitionObjectPath() const
{
	if (SimulationController.IsValid() && SimulationController->GetComparisonDefinition())
	{
		return SimulationController->GetComparisonDefinition()->GetPathName();
	}
	return FString();
}

FString SEnhancedProjectileSimulator::GetScenarioObjectPath() const
{
	if (SimulationController.IsValid() && SimulationController->GetScenario())
	{
		return SimulationController->GetScenario()->GetPathName();
	}
	return FString();
}

FString SEnhancedProjectileSimulator::GetStateTreeObjectPath() const
{
	if (SimulationController.IsValid() && SimulationController->GetStateTree())
	{
		return SimulationController->GetStateTree()->GetPathName();
	}
	return FString();
}

FString SEnhancedProjectileSimulator::GetProjectileBlueprintObjectPath() const
{
	if (SelectedProjectileBlueprint.IsValid())
	{
		return SelectedProjectileBlueprint->GetPathName();
	}
	return FString();
}

FText SEnhancedProjectileSimulator::GetPlayPauseText() const
{
	return SimulationController.IsValid() && SimulationController->IsPlaying() ? LOCTEXT("Pause", "Pause") : LOCTEXT("Play", "Play");
}

const FSlateBrush* SEnhancedProjectileSimulator::GetPlayPauseIcon() const
{
	return SimulationController.IsValid() && SimulationController->IsPlaying()
		? FAppStyle::GetBrush("PlayWorld.PausePlaySession.Small")
		: FAppStyle::GetBrush("PlayWorld.RepeatLastPlay");
}

FText SEnhancedProjectileSimulator::GetStatusText() const
{
	return SimulationController.IsValid() ? SimulationController->GetStatusText() : FText::GetEmpty();
}

FText SEnhancedProjectileSimulator::GetProjectileBlueprintStatusText() const
{
	return ProjectileBlueprintStatusText;
}

FText SEnhancedProjectileSimulator::GetDesignerValidationText() const
{
	const UEnhancedProjectileDefinition* Definition = SimulationController.IsValid() ? SimulationController->GetDefinition() : nullptr;
	if (!Definition)
	{
		return LOCTEXT("DesignerValidationNoDefinition", "Error: No Projectile Definition selected.");
	}

	TArray<FString> Errors;
	TArray<FString> Warnings;
	TArray<FString> Notes;

	if (Definition->CollisionRadius <= UE_KINDA_SMALL_NUMBER)
	{
		Errors.Add(TEXT("Collision radius is zero."));
	}
	if (Definition->Movement.InitialSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		Errors.Add(TEXT("Initial speed is zero."));
	}
	if (Definition->Movement.MaxSpeed > UE_KINDA_SMALL_NUMBER && Definition->Movement.MaxSpeed < Definition->Movement.InitialSpeed)
	{
		Warnings.Add(TEXT("Max speed is lower than initial speed."));
	}
	if (Definition->LifeSeconds <= UE_KINDA_SMALL_NUMBER)
	{
		Warnings.Add(TEXT("Life seconds is zero; projectile can live indefinitely."));
	}
	if (Definition->Health.bEnableHealth && Definition->Health.MaxHealth <= UE_KINDA_SMALL_NUMBER)
	{
		Errors.Add(TEXT("Projectile health is enabled but max health is zero."));
	}
	if (!Definition->Health.bEnableHealth && Definition->Health.MaxExternalHitCount > 0)
	{
		Notes.Add(TEXT("Projectile uses hit-count durability without a health pool."));
	}
	if (Definition->Health.DepletedPolicy == EEnhancedProjectileHealthDepletedPolicy::Split && Definition->Health.SplitSpawnProfileName == NAME_None)
	{
		Warnings.Add(TEXT("Health depleted split policy has no spawn profile."));
	}
	if (Definition->Health.DepletedPolicy == EEnhancedProjectileHealthDepletedPolicy::CustomDelegate)
	{
		Notes.Add(TEXT("Health depleted policy is delegated to game code."));
	}
	if (!Definition->StateTreeAsset)
	{
		Warnings.Add(TEXT("StateTree asset is not assigned."));
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce && Definition->MaxPierceCount <= 0)
	{
		Warnings.Add(TEXT("Pierce count is unlimited."));
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Bounce && Definition->Movement.Bounciness <= UE_KINDA_SMALL_NUMBER)
	{
		Warnings.Add(TEXT("Bounce policy has near-zero bounciness."));
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Ignore && Definition->Movement.bSweepCollision)
	{
		Notes.Add(TEXT("Ignore policy disables swept collision at runtime."));
	}
	auto ValidateResponseRules = [Definition, &Warnings, &Notes](const TArray<FEnhancedProjectileResponseRule>& Rules, const TCHAR* Label)
	{
		for (const FEnhancedProjectileResponseRule& Rule : Rules)
		{
			const FString RuleLabel = Rule.RuleName == NAME_None ? FString(Label) : FString::Printf(TEXT("%s '%s'"), Label, *Rule.RuleName.ToString());
			if (Rule.TagQuery.IsEmpty() && !Rule.bMatchIfQueryEmpty)
			{
				Warnings.Add(FString::Printf(TEXT("%s has an empty tag query and will never match."), *RuleLabel));
			}
			if (Rule.bSpawnChildren && Rule.SpawnProfileName == NAME_None)
			{
				Warnings.Add(FString::Printf(TEXT("%s spawns children but has no spawn profile."), *RuleLabel));
			}
			if (Rule.bSpawnChildren && Rule.SpawnProfileName != NAME_None && !Definition->SpawnProjectiles.Contains(Rule.SpawnProfileName))
			{
				Warnings.Add(FString::Printf(TEXT("%s references missing spawn profile '%s'."), *RuleLabel, *Rule.SpawnProfileName.ToString()));
			}
			if (Rule.bPlayFX && Rule.FXProfileName == NAME_None)
			{
				Warnings.Add(FString::Printf(TEXT("%s plays FX but has no FX profile."), *RuleLabel));
			}
			if (Rule.bPlayFX && Rule.FXProfileName != NAME_None && !Definition->FX.Contains(Rule.FXProfileName))
			{
				Warnings.Add(FString::Printf(TEXT("%s references missing FX profile '%s'."), *RuleLabel, *Rule.FXProfileName.ToString()));
			}
			if (Rule.bUsePolicyOverride || Rule.bSpawnChildren || Rule.bPlayFX || !Rule.ResponseTags.IsEmpty())
			{
				Notes.Add(FString::Printf(TEXT("%s is active in the response matrix."), *RuleLabel));
			}
		}
	};
	ValidateResponseRules(Definition->SurfaceResponses, TEXT("Surface response"));
	ValidateResponseRules(Definition->TargetResponses, TEXT("Target response"));
	if (SimulationController.IsValid() && SimulationController->GetComparisonDefinition() == Definition)
	{
		Notes.Add(TEXT("A/B comparison uses the same Definition as A."));
	}

	TArray<FString> Lines;
	for (const FString& Error : Errors)
	{
		Lines.Add(FString::Printf(TEXT("Error: %s"), *Error));
	}
	for (const FString& Warning : Warnings)
	{
		Lines.Add(FString::Printf(TEXT("Warning: %s"), *Warning));
	}
	for (const FString& Note : Notes)
	{
		Lines.Add(FString::Printf(TEXT("Note: %s"), *Note));
	}

	if (Lines.IsEmpty())
	{
		return LOCTEXT("DesignerValidationReady", "Ready: Definition passes designer validation.");
	}
	return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

FSlateColor SEnhancedProjectileSimulator::GetDesignerValidationColor() const
{
	const FString ValidationText = GetDesignerValidationText().ToString();
	if (ValidationText.Contains(TEXT("Error:")))
	{
		return FSlateColor(FLinearColor(1.0f, 0.25f, 0.2f));
	}
	if (ValidationText.Contains(TEXT("Warning:")))
	{
		return FSlateColor(FLinearColor(1.0f, 0.72f, 0.18f));
	}
	return FSlateColor(FLinearColor(0.18f, 0.8f, 0.36f));
}

FText SEnhancedProjectileSimulator::GetComparisonMetricsText() const
{
	return SimulationController.IsValid()
		? FText::FromString(BuildControllerMetricsText(*SimulationController))
		: LOCTEXT("ComparisonMetricsNoController", "Simulator is not available.");
}

FText SEnhancedProjectileSimulator::GetBatchValidationText() const
{
	return BatchValidationText;
}

FText SEnhancedProjectileSimulator::GetGallerySummaryText() const
{
	return FText::Format(
		LOCTEXT("ProjectileGallerySummaryFormat", "{0} Definition asset(s)"),
		FText::AsNumber(ProjectileGalleryItems.Num()));
}

FText SEnhancedProjectileSimulator::GetSourceSetupText() const
{
	return SimulationController.IsValid()
		? SimulationController->GetSourceSummaryText()
		: LOCTEXT("SourceSetupUnavailable", "Source setup is unavailable.");
}

FText SEnhancedProjectileSimulator::GetStateTreeCompileStatusText() const
{
	return StateTreeCompileStatusText;
}

const FSlateBrush* SEnhancedProjectileSimulator::GetStateTreeCompileStatusIcon() const
{
	switch (StateTreeCompileStatus)
	{
	case EEnhancedProjectileStateTreeCompileStatus::Succeeded:
		return FAppStyle::GetBrush("AssetEditor.CompileStatus.Overlay.Good");
	case EEnhancedProjectileStateTreeCompileStatus::Failed:
		return FAppStyle::GetBrush("AssetEditor.CompileStatus.Overlay.Error");
	default:
		return FAppStyle::GetBrush("AssetEditor.CompileStatus.Overlay.Unknown");
	}
}

bool SEnhancedProjectileSimulator::CanCompileStateTree() const
{
	return GEditor
		&& !GEditor->IsPlaySessionInProgress()
		&& SimulationController.IsValid()
		&& SimulationController->GetStateTree() != nullptr;
}

FText SEnhancedProjectileSimulator::GetWorldOutlinerSummaryText() const
{
	int32 ProjectileCount = 0;
	for (const TSharedPtr<FEnhancedProjectileWorldOutlinerItem>& Item : WorldOutlinerItems)
	{
		if (Item.IsValid() && Item->Actor.IsValid() && Item->Actor->IsA<AEnhancedProjectileBase>())
		{
			++ProjectileCount;
		}
	}

	return FText::Format(
		LOCTEXT("WorldOutlinerSummaryFormat", "{0} actor(s), {1} projectile(s)"),
		FText::AsNumber(WorldOutlinerItems.Num()),
		FText::AsNumber(ProjectileCount));
}

TSharedRef<ITableRow> SEnhancedProjectileSimulator::GenerateWorldOutlinerRow(TSharedPtr<FEnhancedProjectileWorldOutlinerItem> Item, const TSharedRef<STableViewBase>& OwnerTable) const
{
	const TWeakObjectPtr<AActor> WeakActor = Item.IsValid() ? Item->Actor : TWeakObjectPtr<AActor>();

	return SNew(STableRow<TSharedPtr<FEnhancedProjectileWorldOutlinerItem>>, OwnerTable)
		.Padding(FMargin(2.0f, 3.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.0f, 0.0f, 6.0f, 0.0f)
			[
				SNew(SImage)
				.Image_Lambda([WeakActor]()
				{
					if (const AActor* Actor = WeakActor.Get())
					{
						return FSlateIconFinder::FindIconBrushForClass(Actor->GetClass(), TEXT("ClassIcon.Actor"));
					}
					return FAppStyle::GetBrush("ClassIcon.Actor");
				})
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakActor]()
				{
					return FText::FromString(GetActorDisplayString(WeakActor.Get()));
				})
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(6.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakActor]()
				{
					return GetPreviewActorRoleText(WeakActor.Get());
				})
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakActor]()
				{
					return GetActorLocationText(WeakActor.Get());
				})
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
		];
}

TSharedRef<ITableRow> SEnhancedProjectileSimulator::GenerateProjectileGalleryRow(TSharedPtr<FEnhancedProjectileGalleryItem> Item, const TSharedRef<STableViewBase>& OwnerTable) const
{
	return SNew(STableRow<TSharedPtr<FEnhancedProjectileGalleryItem>>, OwnerTable)
		.Padding(FMargin(2.0f, 4.0f))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Item.IsValid() ? Item->AssetName : FString(TEXT("None"))))
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Item.IsValid() ? Item->Summary : FString()))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
			]
		];
}

UClass* SEnhancedProjectileSimulator::ResolveProjectileBlueprintClass(const FAssetData& AssetData) const
{
	const FString GeneratedClassPath = AssetData.GetTagValueRef<FString>(FBlueprintTags::GeneratedClassPath);
	if (!GeneratedClassPath.IsEmpty())
	{
		if (UClass* LoadedGeneratedClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath, nullptr, LOAD_NoWarn)))
		{
			return LoadedGeneratedClass;
		}
	}

	if (UBlueprint* Blueprint = Cast<UBlueprint>(AssetData.GetAsset()))
	{
		return Blueprint->GeneratedClass;
	}

	if (UClass* LoadedClass = Cast<UClass>(AssetData.GetAsset()))
	{
		return LoadedClass;
	}

	const FString ObjectPath = AssetData.GetObjectPathString();
	if (ObjectPath.EndsWith(TEXT("_C")))
	{
		return Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *ObjectPath, nullptr, LOAD_NoWarn));
	}

	return nullptr;
}

bool SEnhancedProjectileSimulator::ShouldFilterProjectileBlueprint(const FAssetData& AssetData) const
{
	const UClass* ProjectileClass = ResolveProjectileBlueprintClass(AssetData);
	return !ProjectileClass || !ProjectileClass->IsChildOf(AEnhancedProjectileBase::StaticClass());
}

void SEnhancedProjectileSimulator::RefreshProjectileGallery()
{
	ProjectileGalleryItems.Reset();

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	FARFilter Filter;
	Filter.ClassPaths.Add(UEnhancedProjectileDefinition::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add(FName(TEXT("/Game")));
	Filter.PackagePaths.Add(FName(TEXT("/EnhancedProjectile")));

	TArray<FAssetData> DefinitionAssets;
	AssetRegistry.GetAssets(Filter, DefinitionAssets);
	DefinitionAssets.Sort([](const FAssetData& Left, const FAssetData& Right)
	{
		return Left.AssetName.ToString() < Right.AssetName.ToString();
	});

	for (const FAssetData& AssetData : DefinitionAssets)
	{
		TSharedPtr<FEnhancedProjectileGalleryItem> Item = MakeShared<FEnhancedProjectileGalleryItem>();
		Item->AssetName = AssetData.AssetName.ToString();
		Item->ObjectPath = AssetData.GetObjectPathString();

		const UEnhancedProjectileDefinition* Definition = Cast<UEnhancedProjectileDefinition>(AssetData.GetAsset());
		if (Definition)
		{
			const FString HealthSummary = Definition->Health.bEnableHealth
				? FString::Printf(TEXT("HP %.0f"), Definition->Health.MaxHealth)
				: (Definition->Health.MaxExternalHitCount > 0 ? FString::Printf(TEXT("Hits %d"), Definition->Health.MaxExternalHitCount) : FString(TEXT("No HP")));
			const FString ResponseSummary = (Definition->SurfaceResponses.Num() > 0 || Definition->TargetResponses.Num() > 0)
				? FString::Printf(TEXT("Rules S%d/T%d"), Definition->SurfaceResponses.Num(), Definition->TargetResponses.Num())
				: FString(TEXT("No rules"));
			Item->Summary = FString::Printf(
				TEXT("%s | speed %.0f | life %.1fs | %s | %s | %s"),
				*GetDefinitionValidationSummary(Definition),
				Definition->Movement.InitialSpeed,
				Definition->LifeSeconds,
				*GetImpactPolicyName(Definition->ImpactPolicy),
				*HealthSummary,
				*ResponseSummary);
		}
		else
		{
			Item->Summary = TEXT("Unable to load Definition");
		}

		ProjectileGalleryItems.Add(Item);
	}

	if (ProjectileGalleryListView.IsValid())
	{
		ProjectileGalleryListView->RequestListRefresh();
	}
}

void SEnhancedProjectileSimulator::HandleProjectileGallerySelectionChanged(TSharedPtr<FEnhancedProjectileGalleryItem> Item, ESelectInfo::Type SelectInfo)
{
	if (!SimulationController.IsValid() || !Item.IsValid() || Item->ObjectPath.IsEmpty())
	{
		return;
	}

	UEnhancedProjectileDefinition* Definition = LoadObject<UEnhancedProjectileDefinition>(nullptr, *Item->ObjectPath);
	if (!Definition)
	{
		ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Failed to load gallery Definition: %s"), *Item->ObjectPath));
		return;
	}

	SimulationController->SetDefinition(Definition);
	SelectedProjectileBlueprint.Reset();
	ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Loaded gallery Definition: %s."), *Definition->GetName()));
	RefreshDetailsViews();
	RefreshStateTreeEditor();
}

void SEnhancedProjectileSimulator::HandleScenarioChanged(const FAssetData& AssetData)
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetScenario(Cast<UEnhancedProjectileSimulationScenario>(AssetData.GetAsset()));
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintScenarioStatus", "Scenario projectile class is used when it is set.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
	}
}

void SEnhancedProjectileSimulator::HandleDefinitionChanged(const FAssetData& AssetData)
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetDefinition(Cast<UEnhancedProjectileDefinition>(AssetData.GetAsset()));
		RefreshDetailsViews();
		RefreshStateTreeEditor();
	}
}

void SEnhancedProjectileSimulator::HandleComparisonDefinitionChanged(const FAssetData& AssetData)
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetComparisonDefinition(Cast<UEnhancedProjectileDefinition>(AssetData.GetAsset()));
		RefreshDetailsViews();
	}
}

void SEnhancedProjectileSimulator::HandleStateTreeChanged(const FAssetData& AssetData)
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetStateTree(Cast<UStateTree>(AssetData.GetAsset()));
		RefreshDetailsViews();
		RefreshStateTreeEditor();
	}
}

void SEnhancedProjectileSimulator::HandleProjectileBlueprintChanged(const FAssetData& AssetData)
{
	if (!SimulationController.IsValid())
	{
		return;
	}

	UObject* SelectedAsset = AssetData.GetAsset();
	if (UClass* ResolvedProjectileClass = ResolveProjectileBlueprintClass(AssetData))
	{
		if (ResolvedProjectileClass->IsChildOf(AEnhancedProjectileBase::StaticClass()))
		{
			SelectedProjectileBlueprint = SelectedAsset;
			ProjectileBlueprintStatusText = FText::FromString(FString::Printf(
				TEXT("Using %s from %s."),
				*ResolvedProjectileClass->GetName(),
				*AssetData.GetObjectPathString()));
			SimulationController->SetProjectileClass(ResolvedProjectileClass);
		}
		else
		{
			SelectedProjectileBlueprint.Reset();
			ProjectileBlueprintStatusText = FText::FromString(FString::Printf(
				TEXT("%s resolves to %s, which is not derived from AEnhancedProjectileBase."),
				*AssetData.GetObjectPathString(),
				*ResolvedProjectileClass->GetName()));
			SimulationController->SetProjectileClass(nullptr);
		}
	}
	else
	{
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintClearedStatus", "Projectile Blueprint cleared.");
		SimulationController->SetProjectileClass(nullptr);
	}
	RefreshDetailsViews();
}

FReply SEnhancedProjectileSimulator::HandleClearComparisonDefinitionClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetComparisonDefinition(nullptr);
		RefreshDetailsViews();
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleSaveCurrentScenarioClicked()
{
	if (!SimulationController.IsValid())
	{
		return FReply::Handled();
	}

	SimulationController->CaptureCurrentPreviewLayoutToScenario();
	UEnhancedProjectileSimulationScenario* SourceScenario = SimulationController->GetOrCreateEditableScenario();
	if (!SourceScenario)
	{
		return FReply::Handled();
	}

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	FString PackageName;
	FString AssetName;
	AssetTools.CreateUniqueAssetName(
		TEXT("/Game/EnhancedProjectile/Scenarios/SC_EP_SimulatorScenario"),
		TEXT(""),
		PackageName,
		AssetName);

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		return FReply::Handled();
	}

	UEnhancedProjectileSimulationScenario* NewScenario = DuplicateObject<UEnhancedProjectileSimulationScenario>(
		SourceScenario,
		Package,
		*AssetName);
	if (!NewScenario)
	{
		return FReply::Handled();
	}

	NewScenario->SetFlags(RF_Public | RF_Standalone | RF_Transactional);
	NewScenario->ClearFlags(RF_Transient);
	FAssetRegistryModule::AssetCreated(NewScenario);
	NewScenario->MarkPackageDirty();

	TArray<UPackage*> PackagesToSave;
	PackagesToSave.Add(Package);
	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, /*bCheckDirty=*/ false, /*bPromptToSave=*/ false);

	if (GEditor)
	{
		TArray<UObject*> ObjectsToSync;
		ObjectsToSync.Add(NewScenario);
		GEditor->SyncBrowserToObjects(ObjectsToSync);
	}

	SimulationController->SetScenario(NewScenario);
	ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Saved Scenario: %s."), *NewScenario->GetName()));
	RefreshDetailsViews();
	RefreshStateTreeEditor();
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleAutoFixValidationClicked()
{
	if (!SimulationController.IsValid())
	{
		return FReply::Handled();
	}

	UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition();
	if (!Definition)
	{
		ProjectileBlueprintStatusText = LOCTEXT("AutoFixNoDefinitionStatus", "Auto-Fix skipped because no Definition is selected.");
		return FReply::Handled();
	}

	Definition->Modify();
	int32 FixCount = 0;
	if (Definition->CollisionRadius <= UE_KINDA_SMALL_NUMBER)
	{
		Definition->CollisionRadius = 5.0f;
		++FixCount;
	}
	if (Definition->Movement.InitialSpeed <= UE_KINDA_SMALL_NUMBER)
	{
		Definition->Movement.InitialSpeed = 3000.0f;
		++FixCount;
	}
	if (Definition->Movement.MaxSpeed > UE_KINDA_SMALL_NUMBER && Definition->Movement.MaxSpeed < Definition->Movement.InitialSpeed)
	{
		Definition->Movement.MaxSpeed = Definition->Movement.InitialSpeed;
		++FixCount;
	}
	if (Definition->LifeSeconds <= UE_KINDA_SMALL_NUMBER)
	{
		Definition->LifeSeconds = 6.0f;
		++FixCount;
	}
	if (Definition->Health.bEnableHealth && Definition->Health.MaxHealth <= UE_KINDA_SMALL_NUMBER)
	{
		Definition->Health.MaxHealth = 1.0f;
		++FixCount;
	}
	if (Definition->Health.DepletedPolicy == EEnhancedProjectileHealthDepletedPolicy::Split && Definition->Health.SplitSpawnProfileName == NAME_None && Definition->SpawnProjectiles.Num() > 0)
	{
		for (const TPair<FName, FEnhancedProjectileSpawnInfo>& SpawnEntry : Definition->SpawnProjectiles)
		{
			Definition->Health.SplitSpawnProfileName = SpawnEntry.Key;
			++FixCount;
			break;
		}
	}
	auto AutoFixResponseRules = [Definition, &FixCount](TArray<FEnhancedProjectileResponseRule>& Rules)
	{
		for (FEnhancedProjectileResponseRule& Rule : Rules)
		{
			if (Rule.bSpawnChildren && Rule.SpawnProfileName == NAME_None && Definition->SpawnProjectiles.Num() > 0)
			{
				for (const TPair<FName, FEnhancedProjectileSpawnInfo>& SpawnEntry : Definition->SpawnProjectiles)
				{
					Rule.SpawnProfileName = SpawnEntry.Key;
					++FixCount;
					break;
				}
			}
			if (Rule.bPlayFX && Rule.FXProfileName == NAME_None && Definition->FX.Num() > 0)
			{
				for (const TPair<FName, FEnhancedProjectileFXInfo>& FXEntry : Definition->FX)
				{
					Rule.FXProfileName = FXEntry.Key;
					++FixCount;
					break;
				}
			}
		}
	};
	AutoFixResponseRules(Definition->SurfaceResponses);
	AutoFixResponseRules(Definition->TargetResponses);
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce && Definition->MaxPierceCount <= 0)
	{
		Definition->MaxPierceCount = 3;
		++FixCount;
	}
	if (Definition->ImpactPolicy == EEnhancedProjectileImpactPolicy::Bounce)
	{
		if (!Definition->Movement.bShouldBounce)
		{
			Definition->Movement.bShouldBounce = true;
			++FixCount;
		}
		if (Definition->Movement.Bounciness <= UE_KINDA_SMALL_NUMBER)
		{
			Definition->Movement.Bounciness = 0.6f;
			++FixCount;
		}
	}
	if (!Definition->StateTreeAsset && SimulationController->GetStateTree())
	{
		Definition->StateTreeAsset = SimulationController->GetStateTree();
		++FixCount;
	}

	MarkDefinitionEdited();
	ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Auto-Fix applied %d change(s) to %s."), FixCount, *Definition->GetName()));
	RefreshProjectileGallery();
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleFreezeTrajectoryClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->FreezeCurrentTrajectories();
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleClearFrozenTrajectoryClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->ClearFrozenTrajectories();
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleRunBatchValidationClicked()
{
	if (!SimulationController.IsValid() || !SimulationController->GetDefinition())
	{
		BatchValidationText = LOCTEXT("BatchValidationNoDefinition", "Error: No Projectile Definition selected.");
		return FReply::Handled();
	}

	UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition();
	UEnhancedProjectileDefinition* ComparisonDefinition = SimulationController->GetComparisonDefinition();
	UStateTree* StateTree = SimulationController->GetStateTree();
	UClass* ProjectileClass = SimulationController->GetProjectileClass();

	const EEnhancedProjectileSimulationPreset Presets[] =
	{
		EEnhancedProjectileSimulationPreset::OpenRange,
		EEnhancedProjectileSimulationPreset::WalledArena,
		EEnhancedProjectileSimulationPreset::MovingTarget,
		EEnhancedProjectileSimulationPreset::SocketSource
	};

	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("Definition: %s%s"), *Definition->GetName(), ComparisonDefinition ? *FString::Printf(TEXT(" | B: %s"), *ComparisonDefinition->GetName()) : TEXT("")));

	for (const EEnhancedProjectileSimulationPreset Preset : Presets)
	{
		TSharedRef<FEnhancedProjectileSimulationController> TestController = MakeShared<FEnhancedProjectileSimulationController>();
		TestController->SetDefinition(Definition);
		TestController->SetComparisonDefinition(ComparisonDefinition);
		TestController->SetStateTree(StateTree);
		TestController->SetProjectileClass(ProjectileClass);
		TestController->LoadPreset(Preset);

		for (int32 StepIndex = 0; StepIndex < 180; ++StepIndex)
		{
			TestController->Step();
		}

		const FEnhancedProjectileTrajectoryMetrics AMetrics = BuildTrajectoryMetrics(TestController->GetPreviewProjectiles(), false);
		const FEnhancedProjectileTrajectoryMetrics BMetrics = BuildTrajectoryMetrics(TestController->GetPreviewProjectiles(), true);
		const bool bHasProjectile = AMetrics.Count > 0;
		const bool bMoved = AMetrics.PathDistance > 50.0f || AMetrics.MaxDistanceFromStart > 50.0f;
		const FString Result = !bHasProjectile ? TEXT("FAIL") : (bMoved ? TEXT("PASS") : TEXT("WARN"));

		FString Line = FString::Printf(
			TEXT("%s %s | %s"),
			*GetPresetName(Preset),
			*Result,
			*FormatMetricsLine(TEXT("A"), AMetrics));
		if (ComparisonDefinition)
		{
			Line += FString::Printf(TEXT(" | %s"), *FormatMetricsLine(TEXT("B"), BMetrics));
		}
		Line += FString::Printf(TEXT(" | WorldTicks=%d ManualTicks=%d"), TestController->GetWorldTickCount(), TestController->GetManualProjectileTickCount());
		Lines.Add(Line);
	}

	BatchValidationText = FText::FromString(FString::Join(Lines, TEXT("\n")));
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleExportReportClicked()
{
	if (BatchValidationText.IsEmptyOrWhitespace() || BatchValidationText.EqualTo(LOCTEXT("BatchValidationDefaultStatus", "Batch validation has not run.")))
	{
		HandleRunBatchValidationClicked();
	}

	const FString ReportDirectory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("EnhancedProjectileReports"));
	IFileManager::Get().MakeDirectory(*ReportDirectory, true);

	const FString FileName = FString::Printf(TEXT("EnhancedProjectileReport_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const FString ReportPath = FPaths::Combine(ReportDirectory, FileName);

	TArray<FString> Lines;
	BatchValidationText.ToString().ParseIntoArrayLines(Lines, false);

	FString Csv;
	Csv += TEXT("GeneratedAt,Definition,Comparison,Line\n");
	const FString GeneratedAt = FDateTime::Now().ToIso8601();
	const FString DefinitionName = SimulationController.IsValid() && SimulationController->GetDefinition() ? SimulationController->GetDefinition()->GetName() : TEXT("None");
	const FString ComparisonName = SimulationController.IsValid() && SimulationController->GetComparisonDefinition() ? SimulationController->GetComparisonDefinition()->GetName() : TEXT("None");
	for (const FString& Line : Lines)
	{
		Csv += FString::Printf(
			TEXT("%s,%s,%s,%s\n"),
			*MakeCsvCell(GeneratedAt),
			*MakeCsvCell(DefinitionName),
			*MakeCsvCell(ComparisonName),
			*MakeCsvCell(Line));
	}

	if (FFileHelper::SaveStringToFile(Csv, *ReportPath))
	{
		ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Exported batch validation report: %s"), *ReportPath));
	}
	else
	{
		ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Failed to export batch validation report: %s"), *ReportPath));
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleRefreshGalleryClicked()
{
	RefreshProjectileGallery();
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleCreateRecipeClicked()
{
	if (!SimulationController.IsValid())
	{
		return FReply::Handled();
	}

	const EEnhancedProjectileDesignerTemplate TemplateType = InferDesignerTemplateFromDefinition(SimulationController->GetDefinition());
	UEnhancedProjectileDefinition* NewDefinition = CreateDesignerTemplateAsset(TemplateType, TEXT("/Game/EnhancedProjectile/DesignerRecipes"));
	if (!NewDefinition)
	{
		return FReply::Handled();
	}

	CreateDesignerScenarioForDefinition(*NewDefinition, TemplateType);
	SelectedProjectileBlueprint.Reset();
	ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Created full projectile recipe: %s."), *NewDefinition->GetName()));
	RefreshProjectileGallery();
	RefreshDetailsViews();
	RefreshStateTreeEditor();
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleCreateStraightTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::Straight);
}

FReply SEnhancedProjectileSimulator::HandleCreateHomingTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::Homing);
}

FReply SEnhancedProjectileSimulator::HandleCreateBouncyTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::Bouncy);
}

FReply SEnhancedProjectileSimulator::HandleCreatePierceTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::Pierce);
}

FReply SEnhancedProjectileSimulator::HandleCreateImpactDetonateTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::ImpactDetonate);
}

FReply SEnhancedProjectileSimulator::HandleCreateGrenadeArcTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::GrenadeArc);
}

FReply SEnhancedProjectileSimulator::HandleCreateScatterArrowTemplateClicked()
{
	return CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate::ScatterArrow);
}

FReply SEnhancedProjectileSimulator::CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate TemplateType)
{
	if (!SimulationController.IsValid())
	{
		return FReply::Handled();
	}

	UEnhancedProjectileDefinition* NewDefinition = CreateDesignerTemplateAsset(TemplateType, TEXT("/Game/EnhancedProjectile/DesignerTemplates"));
	if (!NewDefinition)
	{
		return FReply::Handled();
	}

	TArray<UObject*> ObjectsToSync;
	ObjectsToSync.Add(NewDefinition);
	if (GEditor)
	{
		GEditor->SyncBrowserToObjects(ObjectsToSync);
	}

	SimulationController->SetDefinition(NewDefinition);
	SelectedProjectileBlueprint.Reset();
	ProjectileBlueprintStatusText = FText::FromString(FString::Printf(TEXT("Created template Definition: %s."), *NewDefinition->GetName()));
	RefreshProjectileGallery();
	RefreshDetailsViews();
	RefreshStateTreeEditor();
	return FReply::Handled();
}

UEnhancedProjectileDefinition* SEnhancedProjectileSimulator::CreateDesignerTemplateAsset(EEnhancedProjectileDesignerTemplate TemplateType, const FString& AssetRootPath)
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	FString PackageName;
	FString AssetName;
	AssetTools.CreateUniqueAssetName(
		FString::Printf(TEXT("%s/DA_EP_%s"), *AssetRootPath, GetDesignerTemplateName(TemplateType)),
		TEXT(""),
		PackageName,
		AssetName);

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		return nullptr;
	}

	UEnhancedProjectileDefinition* NewDefinition = NewObject<UEnhancedProjectileDefinition>(
		Package,
		UEnhancedProjectileDefinition::StaticClass(),
		*AssetName,
		RF_Public | RF_Standalone | RF_Transactional);
	if (!NewDefinition)
	{
		return nullptr;
	}

	ConfigureDesignerTemplate(*NewDefinition, TemplateType);
	if (TemplateType == EEnhancedProjectileDesignerTemplate::ScatterArrow)
	{
		if (UEnhancedProjectileDefinition* ShardDefinition = CreateDesignerScatterShardAsset(AssetRootPath))
		{
			FEnhancedProjectileSpawnInfo& SpawnInfo = NewDefinition->SpawnProjectiles.Add(FName(TEXT("Shard")));
			SpawnInfo.ProjectileClass = SimulationController.IsValid() && SimulationController->GetProjectileClass()
				? SimulationController->GetProjectileClass()
				: AEnhancedProjectileBase::StaticClass();
			SpawnInfo.ProjectileDefinition = ShardDefinition;
			SpawnInfo.bOverrideInitialSpeed = true;
			SpawnInfo.InitialSpeed = 3200.0f;
			SpawnInfo.bInheritSource = true;
			SpawnInfo.CollisionHandling = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		}
	}
	FAssetRegistryModule::AssetCreated(NewDefinition);
	NewDefinition->MarkPackageDirty();
	return NewDefinition;
}

UEnhancedProjectileDefinition* SEnhancedProjectileSimulator::CreateDesignerScatterShardAsset(const FString& AssetRootPath) const
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	FString PackageName;
	FString AssetName;
	AssetTools.CreateUniqueAssetName(
		FString::Printf(TEXT("%s/DA_EP_ScatterShard"), *AssetRootPath),
		TEXT(""),
		PackageName,
		AssetName);

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		return nullptr;
	}

	UEnhancedProjectileDefinition* ShardDefinition = NewObject<UEnhancedProjectileDefinition>(
		Package,
		UEnhancedProjectileDefinition::StaticClass(),
		*AssetName,
		RF_Public | RF_Standalone | RF_Transactional);
	if (!ShardDefinition)
	{
		return nullptr;
	}

	ConfigureDesignerTemplate(*ShardDefinition, EEnhancedProjectileDesignerTemplate::Straight);
	ShardDefinition->CollisionRadius = 3.0f;
	ShardDefinition->LifeSeconds = 1.35f;
	ShardDefinition->Movement.InitialSpeed = 3200.0f;
	ShardDefinition->Movement.MaxSpeed = 3200.0f;
	ShardDefinition->Movement.bShouldBounce = true;
	ShardDefinition->Movement.Bounciness = 0.55f;
	ShardDefinition->Movement.Friction = 0.10f;
	ShardDefinition->ImpactPolicy = EEnhancedProjectileImpactPolicy::Bounce;

	FAssetRegistryModule::AssetCreated(ShardDefinition);
	ShardDefinition->MarkPackageDirty();
	return ShardDefinition;
}

void SEnhancedProjectileSimulator::CreateDesignerScenarioForDefinition(UEnhancedProjectileDefinition& Definition, EEnhancedProjectileDesignerTemplate TemplateType)
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	FString PackageName;
	FString AssetName;
	AssetTools.CreateUniqueAssetName(
		FString::Printf(TEXT("/Game/EnhancedProjectile/DesignerRecipes/SC_EP_%s"), GetDesignerTemplateName(TemplateType)),
		TEXT(""),
		PackageName,
		AssetName);

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		return;
	}

	UEnhancedProjectileSimulationScenario* NewScenario = NewObject<UEnhancedProjectileSimulationScenario>(
		Package,
		UEnhancedProjectileSimulationScenario::StaticClass(),
		*AssetName,
		RF_Public | RF_Standalone | RF_Transactional);
	if (!NewScenario)
	{
		return;
	}

	NewScenario->Definition = &Definition;
	NewScenario->StateTreeOverride = Definition.StateTreeAsset;
	NewScenario->ProjectileClass = SimulationController.IsValid() ? SimulationController->GetProjectileClass() : nullptr;
	NewScenario->Source.Transform = FTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	NewScenario->Source.bAimAtTarget = true;
	NewScenario->Source.bFireImmediatelyOnReset = true;
	NewScenario->Source.FireIntervalSeconds = 0.0f;

	FEnhancedProjectileSimulationTargetScenario& Target = NewScenario->Targets.AddDefaulted_GetRef();
	Target.Transform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 0.0, 100.0));
	Target.CollisionRadius = 75.0f;

	switch (TemplateType)
	{
	case EEnhancedProjectileDesignerTemplate::Bouncy:
		NewScenario->Source.FireIntervalSeconds = 0.65f;
		{
			FEnhancedProjectileSimulationObstacleScenario& Obstacle = NewScenario->Obstacles.AddDefaulted_GetRef();
			Obstacle.Transform = FTransform(FRotator::ZeroRotator, FVector(1200.0, 0.0, 100.0));
			Obstacle.Extent = FVector(50.0, 450.0, 180.0);
		}
		break;

	case EEnhancedProjectileDesignerTemplate::GrenadeArc:
		NewScenario->Source.Transform.SetLocation(FVector::ZeroVector);
		Target.Transform.SetLocation(FVector(1800.0, 0.0, 80.0));
		{
			FEnhancedProjectileSimulationObstacleScenario& Obstacle = NewScenario->Obstacles.AddDefaulted_GetRef();
			Obstacle.Transform = FTransform(FRotator::ZeroRotator, FVector(900.0, 0.0, 120.0));
			Obstacle.Extent = FVector(40.0, 400.0, 180.0);
		}
		break;

	case EEnhancedProjectileDesignerTemplate::Homing:
		Target.MovementMode = EEnhancedProjectileSimulationTargetMovementMode::PingPong;
		Target.PingPongDistance = 900.0f;
		Target.MovementPeriodSeconds = 2.25f;
		break;

	case EEnhancedProjectileDesignerTemplate::Pierce:
		NewScenario->Source.FireIntervalSeconds = 0.4f;
		Target.CollisionRadius = 120.0f;
		break;

	case EEnhancedProjectileDesignerTemplate::ScatterArrow:
		NewScenario->Source.FireIntervalSeconds = 0.75f;
		Target.Transform.SetLocation(FVector(2300.0, 0.0, 100.0));
		Target.CollisionRadius = 85.0f;
		{
			FEnhancedProjectileSimulationTargetScenario& LeftTarget = NewScenario->Targets.AddDefaulted_GetRef();
			LeftTarget.Transform = FTransform(FRotator::ZeroRotator, FVector(2500.0, -360.0, 100.0));
			LeftTarget.CollisionRadius = 85.0f;

			FEnhancedProjectileSimulationTargetScenario& RightTarget = NewScenario->Targets.AddDefaulted_GetRef();
			RightTarget.Transform = FTransform(FRotator::ZeroRotator, FVector(2500.0, 360.0, 100.0));
			RightTarget.CollisionRadius = 85.0f;

			FEnhancedProjectileSimulationObstacleScenario& Obstacle = NewScenario->Obstacles.AddDefaulted_GetRef();
			Obstacle.Transform = FTransform(FRotator::ZeroRotator, FVector(1200.0, 0.0, 100.0));
			Obstacle.Extent = FVector(42.0, 170.0, 160.0);
		}
		break;

	case EEnhancedProjectileDesignerTemplate::ImpactDetonate:
	case EEnhancedProjectileDesignerTemplate::Straight:
	default:
		break;
	}

	FAssetRegistryModule::AssetCreated(NewScenario);
	NewScenario->MarkPackageDirty();

	TArray<UObject*> ObjectsToSync;
	ObjectsToSync.Add(&Definition);
	ObjectsToSync.Add(NewScenario);
	if (GEditor)
	{
		GEditor->SyncBrowserToObjects(ObjectsToSync);
	}

	if (SimulationController.IsValid())
	{
		SimulationController->SetScenario(NewScenario);
	}
}

void SEnhancedProjectileSimulator::ConfigureDesignerTemplate(UEnhancedProjectileDefinition& Definition, EEnhancedProjectileDesignerTemplate TemplateType) const
{
	Definition.CollisionRadius = 5.0f;
	Definition.LifeSeconds = 6.0f;
	Definition.bAutoArmOnBeginPlay = true;
	Definition.NetworkPolicy = EEnhancedProjectileNetworkPolicy::ServerAuthority;
	Definition.Movement.InitialSpeed = 3000.0f;
	Definition.Movement.MaxSpeed = 3000.0f;
	Definition.Movement.GravityScale = 0.0f;
	Definition.Movement.bRotationFollowsVelocity = true;
	Definition.Movement.bSweepCollision = true;
	Definition.Movement.bShouldBounce = false;
	Definition.Movement.Bounciness = 0.6f;
	Definition.Movement.Friction = 0.2f;
	Definition.Movement.HomingAcceleration = 8000.0f;
	Definition.Movement.MaxSimulationTimeStep = 0.05f;
	Definition.Movement.MaxSimulationIterations = 8;
	Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Stop;
	Definition.MaxPierceCount = 0;

	if (SimulationController.IsValid() && SimulationController->GetStateTree())
	{
		Definition.StateTreeAsset = SimulationController->GetStateTree();
	}

	switch (TemplateType)
	{
	case EEnhancedProjectileDesignerTemplate::Homing:
		Definition.LifeSeconds = 8.0f;
		Definition.Movement.InitialSpeed = 1800.0f;
		Definition.Movement.MaxSpeed = 3200.0f;
		Definition.Movement.HomingAcceleration = 12000.0f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Detonate;
		break;

	case EEnhancedProjectileDesignerTemplate::Bouncy:
		Definition.LifeSeconds = 7.0f;
		Definition.Movement.InitialSpeed = 1900.0f;
		Definition.Movement.MaxSpeed = 2600.0f;
		Definition.Movement.GravityScale = 1.0f;
		Definition.Movement.bShouldBounce = true;
		Definition.Movement.Bounciness = 0.75f;
		Definition.Movement.Friction = 0.12f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Bounce;
		break;

	case EEnhancedProjectileDesignerTemplate::Pierce:
		Definition.LifeSeconds = 5.0f;
		Definition.Movement.InitialSpeed = 3600.0f;
		Definition.Movement.MaxSpeed = 3600.0f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Pierce;
		Definition.MaxPierceCount = 3;
		break;

	case EEnhancedProjectileDesignerTemplate::ImpactDetonate:
		Definition.LifeSeconds = 4.0f;
		Definition.Movement.InitialSpeed = 2600.0f;
		Definition.Movement.MaxSpeed = 2600.0f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Detonate;
		break;

	case EEnhancedProjectileDesignerTemplate::GrenadeArc:
		Definition.LifeSeconds = 6.0f;
		Definition.Movement.InitialSpeed = 1450.0f;
		Definition.Movement.MaxSpeed = 2200.0f;
		Definition.Movement.GravityScale = 1.0f;
		Definition.Movement.bShouldBounce = true;
		Definition.Movement.Bounciness = 0.35f;
		Definition.Movement.Friction = 0.45f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Detonate;
		break;

	case EEnhancedProjectileDesignerTemplate::ScatterArrow:
		Definition.CollisionRadius = 4.0f;
		Definition.LifeSeconds = 4.0f;
		Definition.Movement.InitialSpeed = 3600.0f;
		Definition.Movement.MaxSpeed = 3600.0f;
		Definition.ImpactPolicy = EEnhancedProjectileImpactPolicy::Detonate;
		Definition.SurfaceResponses.Reset();
		{
			FEnhancedProjectileResponseRule& Rule = Definition.SurfaceResponses.AddDefaulted_GetRef();
			Rule.RuleName = TEXT("ScatterOnImpact");
			Rule.bMatchIfQueryEmpty = true;
			Rule.bSpawnChildren = true;
			Rule.SpawnProfileName = TEXT("Shard");
			Rule.SpawnCount = 7;
			Rule.SpawnSpreadAngleDegrees = 52.0f;
		}
		break;

	case EEnhancedProjectileDesignerTemplate::Straight:
	default:
		break;
	}
}

void SEnhancedProjectileSimulator::MarkDefinitionEdited(bool bResetSimulation)
{
	if (!SimulationController.IsValid())
	{
		return;
	}

	if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
	{
		Definition->MarkPackageDirty();
	}

	if (bResetSimulation)
	{
		SimulationController->NotifyEditableAssetChanged();
	}

	RefreshDetailsViews();
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::ApplyStateTreeRecipeText(const FString& RecipeName, const FString& RecipeText, EEnhancedProjectileImpactPolicy SuggestedImpactPolicy)
{
	if (SimulationController.IsValid())
	{
		if (UEnhancedProjectileDefinition* Definition = SimulationController->GetDefinition())
		{
			Definition->Modify();
			Definition->ImpactPolicy = SuggestedImpactPolicy;
			if (SuggestedImpactPolicy == EEnhancedProjectileImpactPolicy::Bounce)
			{
				Definition->Movement.bShouldBounce = true;
				Definition->Movement.Bounciness = FMath::Max(Definition->Movement.Bounciness, 0.6f);
			}
			else if (SuggestedImpactPolicy == EEnhancedProjectileImpactPolicy::Pierce)
			{
				Definition->MaxPierceCount = FMath::Max(Definition->MaxPierceCount, 3);
			}
			MarkDefinitionEdited();
		}
	}

	StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Unknown;
	StateTreeCompileStatusText = FText::FromString(FString::Printf(TEXT("%s recipe\n%s"), *RecipeName, *RecipeText));
}

void SEnhancedProjectileSimulator::RefreshStateTreeEditor()
{
	if (!StateTreeEditorContainer.IsValid())
	{
		return;
	}

	UStateTree* StateTree = SimulationController.IsValid() ? SimulationController->GetStateTree() : nullptr;
	if (!StateTree)
	{
		LastCompileStatusStateTree.Reset();
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Unknown;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileNoAssetStatus", "No StateTree selected.");

		if (ActiveStateTreeViewModel.IsValid())
		{
			ActiveStateTreeViewModel->GetOnSelectionChanged().RemoveAll(this);
			ActiveStateTreeViewModel.Reset();
		}
		if (StateTreeSelectionDetailsView.IsValid())
		{
			StateTreeSelectionDetailsView->SetObject(nullptr);
		}
		if (StateTreeAssetDetailsView.IsValid())
		{
			StateTreeAssetDetailsView->SetObject(nullptr);
		}
		StateTreeEditorContainer->SetContent(
			SNew(STextBlock)
			.AutoWrapText(true)
			.Text(LOCTEXT("NoStateTreeForEmbeddedEditor", "Select a StateTree to edit it here.")));
		return;
	}

	if (LastCompileStatusStateTree.Get() != StateTree)
	{
		LastCompileStatusStateTree = StateTree;
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Unknown;
		StateTreeCompileStatusText = FText::Format(
			LOCTEXT("StateTreeCompilePendingStatus", "{0} selected. Press Compile, or edit details to auto-compile."),
			FText::FromString(StateTree->GetName()));
	}

	UStateTreeEditingSubsystem* EditingSubsystem = GEditor ? GEditor->GetEditorSubsystem<UStateTreeEditingSubsystem>() : nullptr;
	if (!EditingSubsystem)
	{
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Failed;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileNoSubsystemStatus", "StateTree editing subsystem is not available.");

		if (StateTreeSelectionDetailsView.IsValid())
		{
			StateTreeSelectionDetailsView->SetObject(nullptr);
		}
		if (StateTreeAssetDetailsView.IsValid())
		{
			StateTreeAssetDetailsView->SetObject(nullptr);
		}
		StateTreeEditorContainer->SetContent(
			SNew(STextBlock)
			.AutoWrapText(true)
			.Text(LOCTEXT("NoStateTreeEditingSubsystem", "StateTree editing subsystem is not available.")));
		return;
	}

	TSharedRef<FStateTreeViewModel> ViewModel = EditingSubsystem->FindOrAddViewModel(StateTree);
	if (ActiveStateTreeViewModel != ViewModel)
	{
		if (ActiveStateTreeViewModel.IsValid())
		{
			ActiveStateTreeViewModel->GetOnSelectionChanged().RemoveAll(this);
		}

		ActiveStateTreeViewModel = ViewModel;
		ActiveStateTreeViewModel->GetOnSelectionChanged().AddSP(this, &SEnhancedProjectileSimulator::HandleStateTreeSelectionChanged);
	}

	StateTreeEditorContainer->SetContent(UStateTreeEditingSubsystem::GetStateTreeView(ViewModel, StateTreeCommandList.ToSharedRef()));

	if (StateTreeAssetDetailsView.IsValid())
	{
		StateTreeAssetDetailsView->SetObject(StateTree->EditorData);
	}

	TArray<TWeakObjectPtr<UStateTreeState>> SelectedStates;
	ViewModel->GetSelectedStates(SelectedStates);
	HandleStateTreeSelectionChanged(SelectedStates);
}

void SEnhancedProjectileSimulator::RefreshDetailsViews()
{
	if (ScenarioDetailsView.IsValid())
	{
		ScenarioDetailsView->SetObject(SimulationController.IsValid() ? SimulationController->GetScenario() : nullptr);
	}

	if (DefinitionDetailsView.IsValid())
	{
		DefinitionDetailsView->SetObject(SimulationController.IsValid() ? SimulationController->GetDefinition() : nullptr);
	}

	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::RefreshWorldOutliner(bool bForceRefresh)
{
	if (bForceRefresh)
	{
		NextWorldOutlinerRefreshTime = 0.0;
	}

	if (!bForceRefresh && !WorldOutlinerListView.IsValid())
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> PreviewActors;
	if (SimulationController.IsValid())
	{
		PreviewActors.Reserve(SimulationController->GetLiveProjectileCount() + 8);
		SimulationController->GetPreviewWorldActors(PreviewActors);
	}

	PreviewActors.RemoveAll([](const TWeakObjectPtr<AActor>& ActorPtr)
	{
		const AActor* Actor = ActorPtr.Get();
		return !Actor || Actor->IsActorBeingDestroyed();
	});

	PreviewActors.Sort([](const TWeakObjectPtr<AActor>& Left, const TWeakObjectPtr<AActor>& Right)
	{
		const AActor* LeftActor = Left.Get();
		const AActor* RightActor = Right.Get();
		if (!LeftActor || !RightActor)
		{
			return LeftActor != nullptr;
		}

		const bool bLeftProjectile = LeftActor->IsA<AEnhancedProjectileBase>();
		const bool bRightProjectile = RightActor->IsA<AEnhancedProjectileBase>();
		if (bLeftProjectile != bRightProjectile)
		{
			return bLeftProjectile;
		}

		return GetActorDisplayString(LeftActor) < GetActorDisplayString(RightActor);
	});

	const FString SearchText = WorldOutlinerSearchText.ToString();
	if (!SearchText.IsEmpty())
	{
		PreviewActors.RemoveAll([&SearchText](const TWeakObjectPtr<AActor>& ActorPtr)
		{
			const AActor* Actor = ActorPtr.Get();
			return !Actor || !BuildActorSearchText(Actor).Contains(SearchText, ESearchCase::IgnoreCase);
		});
	}

	const uint32 NewSignature = HashCombine(BuildActorListSignature(PreviewActors), GetTypeHash(SearchText));
	if (!bForceRefresh && NewSignature == LastWorldOutlinerSignature)
	{
		return;
	}
	LastWorldOutlinerSignature = NewSignature;

	AActor* ActorToSelect = SelectedWorldActor.Get();
	if (!ActorToSelect && SimulationController.IsValid())
	{
		ActorToSelect = SimulationController->GetDebugProjectile();
	}

	WorldOutlinerItems.Reset();
	TSharedPtr<FEnhancedProjectileWorldOutlinerItem> ItemToSelect;
	for (const TWeakObjectPtr<AActor>& ActorPtr : PreviewActors)
	{
		TSharedPtr<FEnhancedProjectileWorldOutlinerItem> NewItem = MakeShared<FEnhancedProjectileWorldOutlinerItem>();
		NewItem->Actor = ActorPtr;
		WorldOutlinerItems.Add(NewItem);

		if (ActorPtr.Get() == ActorToSelect)
		{
			ItemToSelect = NewItem;
		}
	}

	if (!ItemToSelect.IsValid() && WorldOutlinerItems.Num() > 0)
	{
		ItemToSelect = WorldOutlinerItems[0];
	}

	if (WorldOutlinerListView.IsValid())
	{
		TGuardValue<bool> SelectionGuard(bUpdatingWorldSelection, true);
		WorldOutlinerListView->RequestListRefresh();
		WorldOutlinerListView->ClearSelection();
		if (ItemToSelect.IsValid())
		{
			WorldOutlinerListView->SetSelection(ItemToSelect);
			WorldOutlinerListView->RequestScrollIntoView(ItemToSelect);
		}
	}

	SelectedWorldActor = ItemToSelect.IsValid() ? ItemToSelect->Actor.Get() : nullptr;
	if (PreviewViewport.IsValid())
	{
		PreviewViewport->SetSelectedActor(SelectedWorldActor.Get());
	}
	RefreshActorDetailsView();
}

void SEnhancedProjectileSimulator::RefreshActorDetailsView()
{
	if (!ActorDetailsView.IsValid())
	{
		return;
	}

	if (!SelectedWorldActor.IsValid() || SelectedWorldActor->IsActorBeingDestroyed())
	{
		SelectedWorldActor.Reset();
		if (bActorDetailsViewHasObject)
		{
			LastActorDetailsObject.Reset();
			ActorDetailsView->SetObject(nullptr);
			bActorDetailsViewHasObject = false;
		}
		return;
	}

	if (LastActorDetailsObject.Get() == SelectedWorldActor.Get())
	{
		return;
	}

	LastActorDetailsObject = SelectedWorldActor.Get();
	ActorDetailsView->SetObject(SelectedWorldActor.Get());
	bActorDetailsViewHasObject = true;
}

void SEnhancedProjectileSimulator::HandleDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	HandleDefinitionDetailsChanged(PropertyChangedEvent);
}

void SEnhancedProjectileSimulator::HandleScenarioDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	if (SimulationController.IsValid())
	{
		SimulationController->ResetProjectileSimulation();
	}
	RefreshStateTreeEditor();
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::HandleDefinitionDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	if (SimulationController.IsValid())
	{
		SimulationController->NotifyEditableAssetChanged();
	}
	RefreshStateTreeEditor();
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::HandleActorDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	if (SimulationController.IsValid() && SelectedWorldActor.IsValid())
	{
		SimulationController->ApplyPreviewActorTransform(SelectedWorldActor.Get(), SelectedWorldActor->GetActorTransform());
		LastObservedSelectedActorTransform = SelectedWorldActor->GetActorTransform();
		bHasLastObservedSelectedActorTransform = true;
		if (PreviewViewport.IsValid())
		{
			PreviewViewport->InvalidatePreview();
		}
	}
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::HandleWorldOutlinerSearchTextChanged(const FText& InSearchText)
{
	WorldOutlinerSearchText = InSearchText;
	RefreshWorldOutliner(true);
}

void SEnhancedProjectileSimulator::HandleWorldOutlinerSelectionChanged(TSharedPtr<FEnhancedProjectileWorldOutlinerItem> Item, ESelectInfo::Type SelectInfo)
{
	if (bUpdatingWorldSelection)
	{
		return;
	}

	SelectWorldActor(Item.IsValid() ? Item->Actor.Get() : nullptr, /*bUpdateViewport=*/ true, /*bScrollIntoView=*/ false);
}

FReply SEnhancedProjectileSimulator::HandleWorldOutlinerKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	(void)MyGeometry;

	if (InKeyEvent.GetKey() == EKeys::Delete || InKeyEvent.GetKey() == EKeys::BackSpace)
	{
		return DeleteSelectedWorldActor();
	}

	if (InKeyEvent.GetKey() == EKeys::Z && InKeyEvent.IsControlDown())
	{
		return UndoWorldOutlinerTransaction();
	}

	return FReply::Unhandled();
}

FReply SEnhancedProjectileSimulator::DeleteSelectedWorldActor()
{
	if (!SimulationController.IsValid() || !SelectedWorldActor.IsValid())
	{
		return FReply::Unhandled();
	}

	AActor* ActorToDelete = SelectedWorldActor.Get();
	if (!SimulationController->CanDeletePreviewActor(ActorToDelete))
	{
		return FReply::Unhandled();
	}

	const FScopedTransaction Transaction(LOCTEXT("DeletePreviewWorldActorTransaction", "Delete EnhancedProjectile preview actor"));
	if (!SimulationController->DeletePreviewActor(ActorToDelete))
	{
		return FReply::Unhandled();
	}

	SelectWorldActor(nullptr, /*bUpdateViewport=*/ true, /*bScrollIntoView=*/ false);
	RefreshWorldOutliner(true);
	if (PreviewViewport.IsValid())
	{
		PreviewViewport->InvalidatePreview();
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::UndoWorldOutlinerTransaction()
{
	if (!GEditor)
	{
		return FReply::Unhandled();
	}

	GEditor->UndoTransaction();
	if (SimulationController.IsValid())
	{
		SimulationController->SynchronizePreviewWorldActorTracking();
	}
	RefreshWorldOutliner(true);
	if (PreviewViewport.IsValid())
	{
		PreviewViewport->InvalidatePreview();
	}
	return FReply::Handled();
}

void SEnhancedProjectileSimulator::HandleViewportActorSelected(AActor* InActor)
{
	SelectWorldActor(InActor, /*bUpdateViewport=*/ false, /*bScrollIntoView=*/ true);
}

void SEnhancedProjectileSimulator::SelectWorldActor(AActor* InActor, bool bUpdateViewport, bool bScrollIntoView)
{
	SelectedWorldActor = InActor;
	bHasLastObservedSelectedActorTransform = InActor != nullptr;
	LastObservedSelectedActorTransform = InActor ? InActor->GetActorTransform() : FTransform::Identity;
	if (bUpdateViewport && PreviewViewport.IsValid())
	{
		PreviewViewport->SetSelectedActor(InActor);
	}

	if (WorldOutlinerListView.IsValid())
	{
		TSharedPtr<FEnhancedProjectileWorldOutlinerItem> ItemToSelect;
		for (const TSharedPtr<FEnhancedProjectileWorldOutlinerItem>& Item : WorldOutlinerItems)
		{
			if (Item.IsValid() && Item->Actor.Get() == InActor)
			{
				ItemToSelect = Item;
				break;
			}
		}

		TGuardValue<bool> SelectionGuard(bUpdatingWorldSelection, true);
		WorldOutlinerListView->ClearSelection();
		if (ItemToSelect.IsValid())
		{
			WorldOutlinerListView->SetSelection(ItemToSelect);
			if (bScrollIntoView)
			{
				WorldOutlinerListView->RequestScrollIntoView(ItemToSelect);
			}
		}
	}

	RefreshActorDetailsView();
}

void SEnhancedProjectileSimulator::HandleStateTreeSelectionChanged(const TArray<TWeakObjectPtr<UStateTreeState>>& SelectedStates)
{
	if (!StateTreeSelectionDetailsView.IsValid())
	{
		return;
	}

	TArray<UObject*> SelectedObjects;
	SelectedObjects.Reserve(SelectedStates.Num());
	for (const TWeakObjectPtr<UStateTreeState>& WeakState : SelectedStates)
	{
		if (UStateTreeState* State = WeakState.Get())
		{
			SelectedObjects.Add(State);
		}
	}

	StateTreeSelectionDetailsView->SetObjects(SelectedObjects);
}

void SEnhancedProjectileSimulator::HandleStateTreeSelectionDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	TSet<UStateTreeState*> ChangedStates;
	if (StateTreeSelectionDetailsView.IsValid())
	{
		const TArray<TWeakObjectPtr<UObject>>& SelectedObjects = StateTreeSelectionDetailsView->GetSelectedObjects();
		for (const TWeakObjectPtr<UObject>& WeakObject : SelectedObjects)
		{
			if (UStateTreeState* State = Cast<UStateTreeState>(WeakObject.Get()))
			{
				ChangedStates.Add(State);
			}
		}
	}

	ApplyStateTreeAssetEdit(PropertyChangedEvent, ChangedStates);
}

void SEnhancedProjectileSimulator::HandleStateTreeAssetDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	ApplyStateTreeAssetEdit(PropertyChangedEvent, TSet<UStateTreeState*>());
}

void SEnhancedProjectileSimulator::ApplyStateTreeAssetEdit(const FPropertyChangedEvent& PropertyChangedEvent, const TSet<UStateTreeState*>& ChangedStates)
{
	if (!SimulationController.IsValid())
	{
		return;
	}

	UStateTree* StateTree = SimulationController->GetStateTree();
	if (!StateTree)
	{
		return;
	}

	UStateTreeEditingSubsystem::ValidateStateTree(StateTree);

	if (ActiveStateTreeViewModel.IsValid())
	{
		if (ChangedStates.Num() > 0)
		{
			ActiveStateTreeViewModel->NotifyStatesChangedExternally(ChangedStates, PropertyChangedEvent);
		}
		else
		{
			ActiveStateTreeViewModel->NotifyAssetChangedExternally();
		}
	}

	StateTree->MarkPackageDirty();

	CompileStateTreeForSimulator(TEXT("Auto compile after Simulator edit"), /*bResetSimulationAfterCompile=*/ true);
}

bool SEnhancedProjectileSimulator::CompileStateTreeForSimulator(const TCHAR* CompileContext, bool bResetSimulationAfterCompile)
{
	if (!SimulationController.IsValid())
	{
		return false;
	}

	UStateTree* StateTree = SimulationController->GetStateTree();
	if (!StateTree)
	{
		LastCompileStatusStateTree.Reset();
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Unknown;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileNoAsset", "No StateTree selected.");
		return false;
	}

	LastCompileStatusStateTree = StateTree;

	if (!GEditor)
	{
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Failed;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileNoEditor", "Cannot compile StateTree because GEditor is not available.");
		return false;
	}

	if (GEditor->IsPlaySessionInProgress())
	{
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Failed;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileBlockedByPIE", "Cannot compile StateTree while a Play In Editor session is running.");
		return false;
	}

	UStateTreeEditingSubsystem* EditingSubsystem = GEditor->GetEditorSubsystem<UStateTreeEditingSubsystem>();
	if (!EditingSubsystem)
	{
		StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Failed;
		StateTreeCompileStatusText = LOCTEXT("StateTreeCompileMissingSubsystem", "Cannot compile StateTree because the StateTree editing subsystem is not available.");
		return false;
	}

	const uint32 PreCompileHash = UStateTreeEditingSubsystem::CalculateStateTreeHash(StateTree);
	const bool bWasOutOfDate = StateTree->LastCompiledEditorDataHash != PreCompileHash;

	UStateTreeEditingSubsystem::ValidateStateTree(StateTree);
	FStateTreeCompilerLog Log;
	const bool bCompileSucceeded = UStateTreeEditingSubsystem::CompileStateTree(StateTree, Log);

	const TArray<TSharedRef<FTokenizedMessage>> Messages = Log.ToTokenizedMessages();
	int32 ErrorCount = 0;
	int32 WarningCount = 0;
	TArray<FString> MessageLines;
	for (const TSharedRef<FTokenizedMessage>& Message : Messages)
	{
		switch (Message->GetSeverity())
		{
		case EMessageSeverity::Error:
			++ErrorCount;
			break;
		case EMessageSeverity::PerformanceWarning:
		case EMessageSeverity::Warning:
			++WarningCount;
			break;
		default:
			break;
		}

		if (MessageLines.Num() < 6)
		{
			MessageLines.Add(FormatCompilerMessageLine(Message));
		}
	}

	if (Messages.Num() > MessageLines.Num())
	{
		MessageLines.Add(FString::Printf(TEXT("... %d more message(s). See Output Log for full details."), Messages.Num() - MessageLines.Num()));
	}

	const FString Context = CompileContext ? FString(CompileContext) : FString(TEXT("Compile"));
	const FString TimeText = FDateTime::Now().ToString(TEXT("%H:%M:%S"));
	FString Summary = FString::Printf(
		TEXT("%s: StateTree '%s' %s at %s. Errors: %d, Warnings: %d."),
		*Context,
		*StateTree->GetName(),
		bCompileSucceeded ? TEXT("compiled") : TEXT("failed to compile"),
		*TimeText,
		ErrorCount,
		WarningCount);

	if (MessageLines.Num() > 0)
	{
		Summary += TEXT("\n");
		Summary += FString::Join(MessageLines, TEXT("\n"));
	}
	else if (bCompileSucceeded)
	{
		Summary += TEXT(" No compiler messages.");
	}
	else
	{
		Summary += TEXT(" Check Output Log for details.");
	}

	StateTreeCompileStatus = bCompileSucceeded
		? EEnhancedProjectileStateTreeCompileStatus::Succeeded
		: EEnhancedProjectileStateTreeCompileStatus::Failed;
	StateTreeCompileStatusText = FText::FromString(Summary);

	if (!bCompileSucceeded)
	{
		Log.DumpToLog(LogEnhancedProjectileSimulator);
		UE_LOG(LogEnhancedProjectileSimulator, Warning, TEXT("StateTree compile failed in Simulator: %s"), *GetPathNameSafe(StateTree));
	}
	else if (bWasOutOfDate)
	{
		StateTree->MarkPackageDirty();
	}

	if (bResetSimulationAfterCompile)
	{
		SimulationController->NotifyEditableAssetChanged();
	}

	return bCompileSucceeded;
}

FReply SEnhancedProjectileSimulator::HandlePlayPauseClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->TogglePlay();
	}
	RefreshWorldOutliner(true);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleStepClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->Step();
	}
	RefreshWorldOutliner(true);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleResetClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->ResetProjectileSimulation();
	}
	RefreshWorldOutliner(true);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleLoadReturnSampleClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->LoadReturnToSourceSample();
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintReturnSampleStatus", "ReturnToSource sample uses the native EnhancedProjectileBase class.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleLoadOpenRangePresetClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->LoadPreset(EEnhancedProjectileSimulationPreset::OpenRange);
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintPresetStatus", "Preset uses the selected projectile class or the native base class.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleLoadWalledArenaPresetClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->LoadPreset(EEnhancedProjectileSimulationPreset::WalledArena);
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintWalledPresetStatus", "Walled arena preset loaded.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleLoadMovingTargetPresetClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->LoadPreset(EEnhancedProjectileSimulationPreset::MovingTarget);
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintMovingPresetStatus", "Moving target preset loaded.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleLoadSocketSourcePresetClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->LoadPreset(EEnhancedProjectileSimulationPreset::SocketSource);
		SelectedProjectileBlueprint.Reset();
		ProjectileBlueprintStatusText = LOCTEXT("ProjectileBlueprintSocketPresetStatus", "Socket source preset loaded. Assign meshes and socket names in Scenario Details.");
		RefreshDetailsViews();
		RefreshStateTreeEditor();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleUseLauncherSourceClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetSourceType(EEnhancedProjectileSimulationSourceType::LauncherActor);
		RefreshDetailsViews();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleUseCharacterSourceClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->SetSourceType(EEnhancedProjectileSimulationSourceType::Character);
		RefreshDetailsViews();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleAddWallClicked()
{
	if (SimulationController.IsValid())
	{
		AActor* NewWallActor = SimulationController->AddWallObstacle();
		RefreshDetailsViews();
		RefreshWorldOutliner(true);
		if (NewWallActor)
		{
			SelectWorldActor(NewWallActor, /*bUpdateViewport=*/ true, /*bScrollIntoView=*/ true);
		}
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleClearWorldProjectilesClicked()
{
	if (SimulationController.IsValid())
	{
		SimulationController->DestroyAllProjectilesInPreviewWorld();
		RefreshWorldOutliner(true);
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleOpenStandaloneStateTreeClicked()
{
	if (GEditor && SimulationController.IsValid())
	{
		if (UStateTree* StateTree = SimulationController->GetStateTree())
		{
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(StateTree);
		}
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleCompileStateTreeClicked()
{
	CompileStateTreeForSimulator(TEXT("Manual compile"), /*bResetSimulationAfterCompile=*/ true);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleSaveStateTreeClicked()
{
	if (SimulationController.IsValid())
	{
		if (UStateTree* StateTree = SimulationController->GetStateTree())
		{
			CompileStateTreeForSimulator(TEXT("Compile before save"), /*bResetSimulationAfterCompile=*/ false);
			const TArray<UPackage*> PackagesToSave { StateTree->GetOutermost() };
			FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, /*bCheckDirty=*/ true, /*bPromptToSave=*/ false);
		}
	}
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleRefreshWorldOutlinerClicked()
{
	RefreshWorldOutliner(true);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleApplyImpactStateTreeRecipeClicked()
{
	ApplyStateTreeRecipeText(
		TEXT("Impact Detonate"),
		TEXT("Suggested StateTree flow:\n1. OnEnter: ArmProjectile\n2. Tick: Move/Track target as needed\n3. OnImpact: DetonateProjectile\n4. OnDetonated: DestroyProjectile"),
		EEnhancedProjectileImpactPolicy::Detonate);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleApplyHomingStateTreeRecipeClicked()
{
	ApplyStateTreeRecipeText(
		TEXT("Homing"),
		TEXT("Suggested StateTree flow:\n1. OnEnter: AcquireTarget\n2. Tick: SetHomingTarget and apply velocity\n3. OnImpact or DistanceLimit: DetonateProjectile\n4. OnTargetLost: Stop or self-destruct"),
		EEnhancedProjectileImpactPolicy::Detonate);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleApplyReturnStateTreeRecipeClicked()
{
	ApplyStateTreeRecipeText(
		TEXT("Return To Source"),
		TEXT("Suggested StateTree flow:\n1. OnEnter: Cache source transform\n2. Travel out until time or distance threshold\n3. Turn toward cached source\n4. OnSourceReached: DestroyProjectile"),
		EEnhancedProjectileImpactPolicy::Stop);
	return FReply::Handled();
}

FReply SEnhancedProjectileSimulator::HandleApplyClusterStateTreeRecipeClicked()
{
	ApplyStateTreeRecipeText(
		TEXT("Cluster"),
		TEXT("Suggested StateTree flow:\n1. OnEnter: ArmProjectile and start fuse\n2. During fuse: SpawnProjectilePeriodically or on timer window\n3. Impact/Distance: SpawnProjectileBurst or fan-out shard spawn tasks\n4. FuseComplete: DetonateProjectile\n5. Cleanup: DestroyProjectile"),
		EEnhancedProjectileImpactPolicy::Detonate);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
