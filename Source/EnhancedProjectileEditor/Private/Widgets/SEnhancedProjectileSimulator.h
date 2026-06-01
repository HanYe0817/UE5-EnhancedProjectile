// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Docking/TabManager.h"
#include "Input/Events.h"
#include "Types/SlateEnums.h"
#include "Widgets/SCompoundWidget.h"

class AActor;
class FEnhancedProjectileSimulationController;
class FStateTreeViewModel;
class FUICommandList;
class FWorkspaceItem;
class IDetailsView;
class SDockTab;
class SEnhancedProjectilePreviewViewport;
class SBox;
class STableViewBase;
class UEnhancedProjectileDefinition;
class UEnhancedProjectileSimulationScenario;
class UStateTree;
class UStateTreeState;
struct FSlateBrush;
struct FAssetData;
struct FPropertyChangedEvent;
class ITableRow;
enum class EEnhancedProjectileImpactPolicy : uint8;
template <typename ItemType> class SListView;

struct FEnhancedProjectileWorldOutlinerItem
{
	TWeakObjectPtr<AActor> Actor;
};

struct FEnhancedProjectileGalleryItem
{
	FString AssetName;
	FString ObjectPath;
	FString Summary;
};

enum class EEnhancedProjectileStateTreeCompileStatus : uint8
{
	Unknown,
	Succeeded,
	Failed
};

enum class EEnhancedProjectileDesignerTemplate : uint8
{
	Straight,
	Homing,
	Bouncy,
	Pierce,
	ImpactDetonate,
	GrenadeArc,
	ScatterArrow
};

class SEnhancedProjectileSimulator : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEnhancedProjectileSimulator) {}
		SLATE_ARGUMENT(TSharedPtr<SDockTab>, OwnerTab)
	SLATE_END_ARGS()

	~SEnhancedProjectileSimulator();

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	TSharedRef<SWidget> MakeToolbar();
	TSharedRef<SWidget> MakeWindowMenuBar();
	TSharedRef<SWidget> MakeAssetsPanel();
	TSharedRef<SWidget> MakeScenarioDetailsPanel();
	TSharedRef<SWidget> MakeDefinitionDetailsPanel();
	TSharedRef<SWidget> MakeStateTreePanel();
	TSharedRef<SWidget> MakeStateTreeSelectionDetailsPanel();
	TSharedRef<SWidget> MakeStateTreeAssetDetailsPanel();
	TSharedRef<SWidget> MakeWorldOutlinerPanel();
	TSharedRef<SWidget> MakeActorDetailsPanel();

	void RegisterTabSpawners();
	void UnregisterTabSpawners();
	TSharedRef<FTabManager::FLayout> MakeDefaultLayout() const;
	void RestoreLayout(const TSharedRef<FTabManager::FLayout>& Layout);
	void PopulateWindowMenu(FMenuBuilder& MenuBuilder);
	void RestoreDefaultLayout();
	void HandlePersistLayout(const TSharedRef<FTabManager::FLayout>& Layout) const;

	TSharedRef<SDockTab> SpawnAssetsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnViewportTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnScenarioDetailsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnDefinitionDetailsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnStateTreeTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnStateTreeSelectionDetailsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnStateTreeAssetDetailsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnWorldOutlinerTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnActorDetailsTab(const FSpawnTabArgs& Args);

	FString GetScenarioObjectPath() const;
	FString GetDefinitionObjectPath() const;
	FString GetComparisonDefinitionObjectPath() const;
	FString GetStateTreeObjectPath() const;
	FString GetProjectileBlueprintObjectPath() const;
	FText GetPlayPauseText() const;
	const FSlateBrush* GetPlayPauseIcon() const;
	FText GetStatusText() const;
	FText GetProjectileBlueprintStatusText() const;
	FText GetDesignerValidationText() const;
	FSlateColor GetDesignerValidationColor() const;
	FText GetComparisonMetricsText() const;
	FText GetBatchValidationText() const;
	FText GetGallerySummaryText() const;
	FText GetSourceSetupText() const;
	FText GetStateTreeCompileStatusText() const;
	const FSlateBrush* GetStateTreeCompileStatusIcon() const;
	FText GetWorldOutlinerSummaryText() const;
	bool CanCompileStateTree() const;

	TSharedRef<ITableRow> GenerateWorldOutlinerRow(TSharedPtr<FEnhancedProjectileWorldOutlinerItem> Item, const TSharedRef<STableViewBase>& OwnerTable) const;
	TSharedRef<ITableRow> GenerateProjectileGalleryRow(TSharedPtr<FEnhancedProjectileGalleryItem> Item, const TSharedRef<STableViewBase>& OwnerTable) const;
	UClass* ResolveProjectileBlueprintClass(const FAssetData& AssetData) const;
	bool ShouldFilterProjectileBlueprint(const FAssetData& AssetData) const;
	void RefreshProjectileGallery();
	void HandleProjectileGallerySelectionChanged(TSharedPtr<FEnhancedProjectileGalleryItem> Item, ESelectInfo::Type SelectInfo);
	void HandleScenarioChanged(const FAssetData& AssetData);
	void HandleDefinitionChanged(const FAssetData& AssetData);
	void HandleComparisonDefinitionChanged(const FAssetData& AssetData);
	void HandleStateTreeChanged(const FAssetData& AssetData);
	void HandleProjectileBlueprintChanged(const FAssetData& AssetData);
	FReply HandleClearComparisonDefinitionClicked();
	FReply HandleSaveCurrentScenarioClicked();
	FReply HandleAutoFixValidationClicked();
	FReply HandleFreezeTrajectoryClicked();
	FReply HandleClearFrozenTrajectoryClicked();
	FReply HandleRunBatchValidationClicked();
	FReply HandleExportReportClicked();
	FReply HandleRefreshGalleryClicked();
	FReply HandleCreateRecipeClicked();
	FReply HandleCreateStraightTemplateClicked();
	FReply HandleCreateHomingTemplateClicked();
	FReply HandleCreateBouncyTemplateClicked();
	FReply HandleCreatePierceTemplateClicked();
	FReply HandleCreateImpactDetonateTemplateClicked();
	FReply HandleCreateGrenadeArcTemplateClicked();
	FReply HandleCreateScatterArrowTemplateClicked();
	FReply CreateDesignerTemplateDefinition(EEnhancedProjectileDesignerTemplate TemplateType);
	UEnhancedProjectileDefinition* CreateDesignerTemplateAsset(EEnhancedProjectileDesignerTemplate TemplateType, const FString& AssetRootPath);
	UEnhancedProjectileDefinition* CreateDesignerScatterShardAsset(const FString& AssetRootPath) const;
	void CreateDesignerScenarioForDefinition(UEnhancedProjectileDefinition& Definition, EEnhancedProjectileDesignerTemplate TemplateType);
	void ConfigureDesignerTemplate(UEnhancedProjectileDefinition& Definition, EEnhancedProjectileDesignerTemplate TemplateType) const;
	void MarkDefinitionEdited(bool bResetSimulation = true);
	void ApplyStateTreeRecipeText(const FString& RecipeName, const FString& RecipeText, EEnhancedProjectileImpactPolicy SuggestedImpactPolicy);
	void RefreshStateTreeEditor();
	void RefreshDetailsViews();
	void RefreshWorldOutliner(bool bForceRefresh = false);
	void RefreshActorDetailsView();
	void HandleDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void HandleScenarioDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void HandleDefinitionDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void HandleActorDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void HandleWorldOutlinerSearchTextChanged(const FText& InSearchText);
	void HandleWorldOutlinerSelectionChanged(TSharedPtr<FEnhancedProjectileWorldOutlinerItem> Item, ESelectInfo::Type SelectInfo);
	FReply HandleWorldOutlinerKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent);
	FReply DeleteSelectedWorldActor();
	FReply UndoWorldOutlinerTransaction();
	void HandleViewportActorSelected(AActor* InActor);
	void SelectWorldActor(AActor* InActor, bool bUpdateViewport, bool bScrollIntoView);
	void HandleStateTreeSelectionChanged(const TArray<TWeakObjectPtr<UStateTreeState>>& SelectedStates);
	void HandleStateTreeSelectionDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void HandleStateTreeAssetDetailsChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void ApplyStateTreeAssetEdit(const FPropertyChangedEvent& PropertyChangedEvent, const TSet<UStateTreeState*>& ChangedStates);
	bool CompileStateTreeForSimulator(const TCHAR* CompileContext, bool bResetSimulationAfterCompile);

	FReply HandlePlayPauseClicked();
	FReply HandleStepClicked();
	FReply HandleResetClicked();
	FReply HandleLoadReturnSampleClicked();
	FReply HandleLoadOpenRangePresetClicked();
	FReply HandleLoadWalledArenaPresetClicked();
	FReply HandleLoadMovingTargetPresetClicked();
	FReply HandleLoadSocketSourcePresetClicked();
	FReply HandleUseLauncherSourceClicked();
	FReply HandleUseCharacterSourceClicked();
	FReply HandleAddWallClicked();
	FReply HandleClearWorldProjectilesClicked();
	FReply HandleOpenStandaloneStateTreeClicked();
	FReply HandleCompileStateTreeClicked();
	FReply HandleSaveStateTreeClicked();
	FReply HandleRefreshWorldOutlinerClicked();
	FReply HandleApplyImpactStateTreeRecipeClicked();
	FReply HandleApplyHomingStateTreeRecipeClicked();
	FReply HandleApplyReturnStateTreeRecipeClicked();
	FReply HandleApplyClusterStateTreeRecipeClicked();

	TSharedPtr<FEnhancedProjectileSimulationController> SimulationController;
	TSharedPtr<SEnhancedProjectilePreviewViewport> PreviewViewport;
	TSharedPtr<SDockTab> OwnerTab;
	TSharedPtr<SDockTab> FallbackOwnerTab;
	TSharedPtr<FTabManager> SimulatorTabManager;
	TSharedPtr<FWorkspaceItem> SimulatorWorkspaceRoot;
	TSharedPtr<FWorkspaceItem> SimulatorWorkspaceGroup;
	TSharedPtr<SBox> DockAreaContainer;
	TSharedPtr<SBox> StateTreeEditorContainer;
	TSharedPtr<FUICommandList> StateTreeCommandList;
	TSharedPtr<IDetailsView> ScenarioDetailsView;
	TSharedPtr<IDetailsView> DefinitionDetailsView;
	TSharedPtr<IDetailsView> StateTreeSelectionDetailsView;
	TSharedPtr<IDetailsView> StateTreeAssetDetailsView;
	TSharedPtr<IDetailsView> ActorDetailsView;
	TSharedPtr<SListView<TSharedPtr<FEnhancedProjectileWorldOutlinerItem>>> WorldOutlinerListView;
	TSharedPtr<SListView<TSharedPtr<FEnhancedProjectileGalleryItem>>> ProjectileGalleryListView;
	TSharedPtr<FStateTreeViewModel> ActiveStateTreeViewModel;
	TArray<TSharedPtr<FEnhancedProjectileWorldOutlinerItem>> WorldOutlinerItems;
	TArray<TSharedPtr<FEnhancedProjectileGalleryItem>> ProjectileGalleryItems;
	TWeakObjectPtr<UObject> SelectedProjectileBlueprint;
	TWeakObjectPtr<AActor> SelectedWorldActor;
	TWeakObjectPtr<AActor> LastActorDetailsObject;
	FTransform LastObservedSelectedActorTransform = FTransform::Identity;
	TWeakObjectPtr<UStateTree> LastCompileStatusStateTree;
	FText ProjectileBlueprintStatusText;
	FText StateTreeCompileStatusText;
	FText BatchValidationText;
	FText WorldOutlinerSearchText;
	EEnhancedProjectileStateTreeCompileStatus StateTreeCompileStatus = EEnhancedProjectileStateTreeCompileStatus::Unknown;
	uint32 LastWorldOutlinerSignature = 0;
	double NextWorldOutlinerRefreshTime = 0.0;
	bool bUpdatingWorldSelection = false;
	bool bActorDetailsViewHasObject = false;
	bool bHasLastObservedSelectedActorTransform = false;
};
