// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"

class AActor;
class FEnhancedProjectilePreviewViewportClient;
class FEnhancedProjectileSimulationController;

DECLARE_DELEGATE_OneParam(FOnEnhancedProjectilePreviewActorSelected, AActor*);

class SEnhancedProjectilePreviewViewport : public SEditorViewport
{
	friend class FEnhancedProjectilePreviewViewportClient;

public:
	SLATE_BEGIN_ARGS(SEnhancedProjectilePreviewViewport) {}
		SLATE_ARGUMENT(TSharedPtr<FEnhancedProjectileSimulationController>, SimulationController)
		SLATE_EVENT(FOnEnhancedProjectilePreviewActorSelected, OnActorSelected)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetSelectedActor(AActor* InActor);
	AActor* GetSelectedActor() const;
	void FocusSelectedActor();
	void FocusAllPreviewActors();
	void ToggleGrid();
	void ToggleCollision();
	void ToggleTrajectory();
	void ToggleActorBounds();
	void ToggleSelectionOverlay();
	void InvalidatePreview();
	bool IsTrajectoryVisible() const { return bShowTrajectory; }
	bool AreActorBoundsVisible() const { return bShowActorBounds; }
	bool IsGridVisible() const;
	bool IsCollisionVisible() const;
	bool IsSelectionOverlayVisible() const { return bShowSelectionOverlay; }

protected:
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
	virtual TSharedPtr<SWidget> BuildViewportToolbar() override;
	virtual void PopulateViewportOverlays(TSharedRef<SOverlay> Overlay) override;
	virtual void OnFocusViewportToSelection() override;

private:
	FText GetViewportOverlayText() const;
	void NotifyActorSelected(AActor* InActor);

	TSharedPtr<FEnhancedProjectileSimulationController> SimulationController;
	TSharedPtr<FEnhancedProjectilePreviewViewportClient> PreviewViewportClient;
	FOnEnhancedProjectilePreviewActorSelected OnActorSelected;
	TWeakObjectPtr<AActor> SelectedActor;
	bool bShowTrajectory = true;
	bool bShowActorBounds = true;
	bool bShowSelectionOverlay = true;
};
