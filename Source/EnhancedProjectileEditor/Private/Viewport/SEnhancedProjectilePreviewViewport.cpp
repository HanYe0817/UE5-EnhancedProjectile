// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

#include "Viewport/SEnhancedProjectilePreviewViewport.h"

#include "AdvancedPreviewScene.h"
#include "EditorViewportClient.h"
#include "Engine/EngineBaseTypes.h"
#include "EngineUtils.h"
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDebugTypes.h"
#include "EnhancedProjectileSimulationScenario.h"
#include "Framework/Commands/UIAction.h"
#include "InputCoreTypes.h"
#include "PrimitiveDrawInterface.h"
#include "PrimitiveDrawingUtils.h"
#include "Simulation/EnhancedProjectileSimulationController.h"
#include "Styling/AppStyle.h"
#include "ToolMenu.h"
#include "ToolMenuSection.h"
#include "ToolMenus.h"
#include "UnrealWidgetFwd.h"
#include "ViewportToolbar/UnrealEdViewportToolbar.h"
#include "ViewportToolbar/UnrealEdViewportToolbarContext.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EnhancedProjectilePreviewViewport"

namespace
{
bool IsEnhancedProjectileViewModeSupported(EViewModeIndex InViewModeIndex)
{
	switch (InViewModeIndex)
	{
	case VMI_Lit:
	case VMI_Unlit:
	case VMI_BrushWireframe:
	case VMI_Lit_Wireframe:
	case VMI_LightingOnly:
	case VMI_CollisionPawn:
	case VMI_CollisionVisibility:
		return true;
	default:
		return false;
	}
}

bool DoesEnhancedProjectileViewModeMenuShowSection(UE::UnrealEd::EHidableViewModeMenuSections)
{
	return false;
}

FBox GetSafeActorBounds(const AActor* Actor)
{
	if (!Actor)
	{
		return FBox(ForceInit);
	}

	FBox Bounds = Actor->GetComponentsBoundingBox(/*bNonColliding=*/ true);
	if (!Bounds.IsValid)
	{
		const FVector Location = Actor->GetActorLocation();
		Bounds = FBox(Location - FVector(50.0), Location + FVector(50.0));
	}
	return Bounds;
}

FText GetActorLabelText(const AActor* Actor)
{
	if (!Actor)
	{
		return LOCTEXT("NoActorSelected", "No actor selected");
	}

#if WITH_EDITOR
	return FText::FromString(Actor->GetActorLabel());
#else
	return FText::FromString(Actor->GetName());
#endif
}

void DrawActorBounds(FPrimitiveDrawInterface* PDI, const AActor* Actor, const FLinearColor& Color, float Thickness)
{
	const FBox Bounds = GetSafeActorBounds(Actor);
	if (Bounds.IsValid)
	{
		DrawWireBox(PDI, Bounds.ExpandBy(8.0), Color, SDPG_Foreground, Thickness);
	}
}

FLinearColor GetTrajectorySegmentColor(const FEnhancedProjectilePreviewProjectile& PreviewProjectile, const FEnhancedProjectileTrajectoryPoint& Point)
{
	if (Point.bHasImpacted)
	{
		return PreviewProjectile.bComparisonProjectile ? FLinearColor(1.0f, 0.25f, 0.85f) : FLinearColor(1.0f, 0.35f, 0.05f);
	}
	if (!Point.bIsArmed)
	{
		return PreviewProjectile.bComparisonProjectile ? FLinearColor(0.45f, 0.35f, 0.75f) : FLinearColor(0.45f, 0.45f, 0.45f);
	}
	return PreviewProjectile.bComparisonProjectile ? FLinearColor(0.85f, 0.2f, 1.0f) : FLinearColor(0.05f, 0.8f, 1.0f);
}

FVector GetSafePerpendicular(const FVector& Axis)
{
	const FVector FirstTry = FVector::CrossProduct(Axis, FVector::UpVector);
	if (!FirstTry.IsNearlyZero())
	{
		return FirstTry.GetSafeNormal();
	}
	return FVector::CrossProduct(Axis, FVector::RightVector).GetSafeNormal();
}

void DrawDirectionalArrow(FPrimitiveDrawInterface* PDI, const FVector& Start, const FVector& End, const FLinearColor& Color, float Thickness)
{
	const FVector Direction = (End - Start).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		return;
	}

	PDI->DrawLine(Start, End, Color, SDPG_Foreground, Thickness);

	const FVector Side = GetSafePerpendicular(Direction);
	const FVector Up = FVector::CrossProduct(Side, Direction).GetSafeNormal();
	const float HeadLength = 52.0f;
	const float HeadWidth = 28.0f;
	const FVector HeadBase = End - Direction * HeadLength;
	PDI->DrawLine(End, HeadBase + Side * HeadWidth, Color, SDPG_Foreground, Thickness);
	PDI->DrawLine(End, HeadBase - Side * HeadWidth, Color, SDPG_Foreground, Thickness);
	PDI->DrawLine(End, HeadBase + Up * HeadWidth, Color, SDPG_Foreground, Thickness);
	PDI->DrawLine(End, HeadBase - Up * HeadWidth, Color, SDPG_Foreground, Thickness);
}

void DrawSourceRing(FPrimitiveDrawInterface* PDI, const FVector& Center, const FVector& Forward, const FVector& Up, float Radius, const FLinearColor& Color, float Thickness)
{
	const FVector RingX = GetSafePerpendicular(Forward);
	const FVector RingY = FVector::CrossProduct(Forward, RingX).GetSafeNormal();
	DrawCircle(PDI, Center, RingX, RingY, Color, Radius, 48, SDPG_Foreground, Thickness, 0.0f, false);
	PDI->DrawLine(Center - RingX * Radius, Center + RingX * Radius, Color, SDPG_Foreground, Thickness * 0.75f);
	PDI->DrawLine(Center - Up * Radius, Center + Up * Radius, Color, SDPG_Foreground, Thickness * 0.75f);
}

void DrawLauncherSourceVisualization(FPrimitiveDrawInterface* PDI, const FEnhancedProjectileSimulationController& Controller, bool bSelected)
{
	const UEnhancedProjectileSimulationScenario* Scenario = Controller.GetScenario();
	if (!Scenario)
	{
		return;
	}

	const FEnhancedProjectileSimulationSourceScenario& Source = Scenario->Source;
	const FTransform SourceTransform = Controller.GetPreviewSourceTransform();
	const FVector Origin = SourceTransform.GetLocation();
	const FVector Forward = SourceTransform.GetUnitAxis(EAxis::X).GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		return;
	}

	const FVector Right = SourceTransform.GetUnitAxis(EAxis::Y).GetSafeNormal();
	const FVector Up = SourceTransform.GetUnitAxis(EAxis::Z).GetSafeNormal();
	const float BarrelLength = FMath::Max(Source.LauncherBarrelLength, 24.0f);
	const float MuzzleRadius = FMath::Max(Source.LauncherMuzzleRadius, 8.0f);
	const float DirectionLength = FMath::Max(Source.LauncherDirectionPreviewLength, BarrelLength + 120.0f);
	const FLinearColor MainColor = bSelected ? FLinearColor(1.0f, 0.88f, 0.18f) : FLinearColor(0.1f, 0.85f, 1.0f);
	const FLinearColor AccentColor = bSelected ? FLinearColor(1.0f, 0.55f, 0.08f) : FLinearColor(0.25f, 1.0f, 0.65f);
	const FVector Breech = Origin - Forward * BarrelLength;
	const FVector End = Origin + Forward * DirectionLength;

	PDI->DrawLine(Breech + Right * MuzzleRadius, Origin + Right * MuzzleRadius, MainColor, SDPG_Foreground, 3.0f);
	PDI->DrawLine(Breech - Right * MuzzleRadius, Origin - Right * MuzzleRadius, MainColor, SDPG_Foreground, 3.0f);
	PDI->DrawLine(Breech + Up * MuzzleRadius * 0.6f, Origin + Up * MuzzleRadius * 0.6f, MainColor, SDPG_Foreground, 2.0f);
	PDI->DrawLine(Breech - Up * MuzzleRadius * 0.6f, Origin - Up * MuzzleRadius * 0.6f, MainColor, SDPG_Foreground, 2.0f);
	DrawSourceRing(PDI, Breech, Forward, Up, MuzzleRadius * 1.1f, FLinearColor(MainColor.R, MainColor.G, MainColor.B, 0.7f), 1.5f);
	DrawSourceRing(PDI, Origin, Forward, Up, MuzzleRadius, AccentColor, 2.5f);
	DrawDirectionalArrow(PDI, Origin, End, AccentColor, bSelected ? 3.5f : 2.5f);

	const float ConeAngle = FMath::Clamp(Source.LauncherConeAngleDegrees, 0.0f, 120.0f);
	if (ConeAngle > UE_KINDA_SMALL_NUMBER)
	{
		const float ConeLength = FMath::Min(DirectionLength, 650.0f);
		const float ConeRadius = FMath::Tan(FMath::DegreesToRadians(ConeAngle * 0.5f)) * ConeLength;
		const FVector ConeEnd = Origin + Forward * ConeLength;
		const FLinearColor ConeColor(AccentColor.R, AccentColor.G, AccentColor.B, 0.35f);
		PDI->DrawLine(Origin, ConeEnd + Right * ConeRadius, ConeColor, SDPG_Foreground, 1.0f);
		PDI->DrawLine(Origin, ConeEnd - Right * ConeRadius, ConeColor, SDPG_Foreground, 1.0f);
		PDI->DrawLine(Origin, ConeEnd + Up * ConeRadius, ConeColor, SDPG_Foreground, 1.0f);
		PDI->DrawLine(Origin, ConeEnd - Up * ConeRadius, ConeColor, SDPG_Foreground, 1.0f);
		DrawCircle(PDI, ConeEnd, Right, Up, ConeColor, ConeRadius, 48, SDPG_Foreground, 1.0f, 0.0f, false);
	}

	for (int32 TickIndex = 1; TickIndex <= 4; ++TickIndex)
	{
		const float Alpha = static_cast<float>(TickIndex) / 5.0f;
		const FVector TickCenter = Origin + Forward * DirectionLength * Alpha;
		const float TickSize = MuzzleRadius * FMath::Lerp(0.65f, 1.25f, Alpha);
		PDI->DrawLine(TickCenter - Right * TickSize, TickCenter + Right * TickSize, MainColor, SDPG_Foreground, 1.0f);
	}
}

void DrawCharacterSourceVisualization(FPrimitiveDrawInterface* PDI, const FEnhancedProjectileSimulationController& Controller, bool bSelected)
{
	const FTransform SourceTransform = Controller.GetPreviewSourceTransform();
	const FVector Origin = SourceTransform.GetLocation();
	const FVector Forward = SourceTransform.GetUnitAxis(EAxis::X).GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		return;
	}

	const FVector Right = SourceTransform.GetUnitAxis(EAxis::Y).GetSafeNormal();
	const FVector Up = SourceTransform.GetUnitAxis(EAxis::Z).GetSafeNormal();
	const FLinearColor Color = bSelected ? FLinearColor(1.0f, 0.86f, 0.18f) : FLinearColor(0.2f, 0.95f, 0.55f);
	DrawSourceRing(PDI, Origin, Forward, Up, 18.0f, Color, bSelected ? 2.5f : 1.5f);
	DrawDirectionalArrow(PDI, Origin, Origin + Forward * 240.0f, Color, bSelected ? 2.5f : 1.5f);
	PDI->DrawLine(Origin - Right * 28.0f, Origin + Right * 28.0f, Color, SDPG_Foreground, 1.25f);
	PDI->DrawLine(Origin - Up * 28.0f, Origin + Up * 28.0f, Color, SDPG_Foreground, 1.25f);
}

TSharedPtr<SEnhancedProjectilePreviewViewport> GetEnhancedProjectileViewportFromMenu(UToolMenu* Menu)
{
	if (const UUnrealEdViewportToolbarContext* EditorViewportContext = Menu->FindContext<UUnrealEdViewportToolbarContext>())
	{
		if (TSharedPtr<SEditorViewport> EditorViewport = EditorViewportContext->Viewport.Pin())
		{
			return StaticCastSharedPtr<SEnhancedProjectilePreviewViewport>(EditorViewport);
		}
	}
	return nullptr;
}

void FillEnhancedProjectileShowSubmenu(UToolMenu* Menu)
{
	const TWeakPtr<SEnhancedProjectilePreviewViewport> WeakViewport = GetEnhancedProjectileViewportFromMenu(Menu);

	FToolMenuSection& PreviewSection = Menu->FindOrAddSection(
		"EnhancedProjectilePreview",
		LOCTEXT("EnhancedProjectilePreviewShowSection", "Enhanced Projectile"));

	PreviewSection.AddMenuEntry(
		"ShowGrid",
		LOCTEXT("ShowGridLabel", "Grid"),
		LOCTEXT("ShowGridTooltip", "Toggles the preview viewport grid."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "EditorViewport.LocationGridSnap"),
		FUIAction(
			FExecuteAction::CreateLambda([WeakViewport]()
			{
				if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
				{
					Viewport->ToggleGrid();
				}
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([WeakViewport]()
			{
				const TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin();
				return Viewport.IsValid() && Viewport->IsGridVisible();
			})),
		EUserInterfaceActionType::ToggleButton);

	PreviewSection.AddMenuEntry(
		"ShowCollision",
		LOCTEXT("ShowCollisionLabel", "Collision"),
		LOCTEXT("ShowCollisionTooltip", "Toggles collision visualization in the preview viewport."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "EditorViewport.CollisionPawn"),
		FUIAction(
			FExecuteAction::CreateLambda([WeakViewport]()
			{
				if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
				{
					Viewport->ToggleCollision();
				}
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([WeakViewport]()
			{
				const TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin();
				return Viewport.IsValid() && Viewport->IsCollisionVisible();
			})),
		EUserInterfaceActionType::ToggleButton);

	PreviewSection.AddMenuEntry(
		"ShowTrajectory",
		LOCTEXT("ShowTrajectoryLabel", "Trajectory"),
		LOCTEXT("ShowTrajectoryTooltip", "Toggles EnhancedProjectile trajectory, velocity, and source guide rendering."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "EditorViewport.Visualizers"),
		FUIAction(
			FExecuteAction::CreateLambda([WeakViewport]()
			{
				if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
				{
					Viewport->ToggleTrajectory();
				}
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([WeakViewport]()
			{
				const TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin();
				return Viewport.IsValid() && Viewport->IsTrajectoryVisible();
			})),
		EUserInterfaceActionType::ToggleButton);

	PreviewSection.AddMenuEntry(
		"ShowActorBounds",
		LOCTEXT("ShowActorBoundsLabel", "Actor Bounds"),
		LOCTEXT("ShowActorBoundsTooltip", "Toggles preview actor bounds rendering."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "AssetEditor.ToggleShowBounds"),
		FUIAction(
			FExecuteAction::CreateLambda([WeakViewport]()
			{
				if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
				{
					Viewport->ToggleActorBounds();
				}
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([WeakViewport]()
			{
				const TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin();
				return Viewport.IsValid() && Viewport->AreActorBoundsVisible();
			})),
		EUserInterfaceActionType::ToggleButton);

	PreviewSection.AddMenuEntry(
		"ShowSelectionOverlay",
		LOCTEXT("ShowSelectionOverlayLabel", "Selection Overlay"),
		LOCTEXT("ShowSelectionOverlayTooltip", "Toggles the compact selection and projectile status overlay."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.VisibleHighlightIcon16x"),
		FUIAction(
			FExecuteAction::CreateLambda([WeakViewport]()
			{
				if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
				{
					Viewport->ToggleSelectionOverlay();
				}
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([WeakViewport]()
			{
				const TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin();
				return Viewport.IsValid() && Viewport->IsSelectionOverlayVisible();
			})),
		EUserInterfaceActionType::ToggleButton);

	FToolMenuSection& FramingSection = Menu->FindOrAddSection(
		"EnhancedProjectileFraming",
		LOCTEXT("EnhancedProjectileFramingSection", "Framing"));

	FramingSection.AddMenuEntry(
		"FrameSelectedProjectileActor",
		LOCTEXT("FrameSelectedProjectileActorLabel", "Frame Selected"),
		LOCTEXT("FrameSelectedProjectileActorTooltip", "Frames the selected preview actor. Shortcut: F"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.FrameActor"),
		FUIAction(FExecuteAction::CreateLambda([WeakViewport]()
		{
			if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
			{
				Viewport->FocusSelectedActor();
			}
		})));

	FramingSection.AddMenuEntry(
		"FrameAllProjectileActors",
		LOCTEXT("FrameAllProjectileActorsLabel", "Frame All"),
		LOCTEXT("FrameAllProjectileActorsTooltip", "Frames every actor in the EnhancedProjectile preview world. Shortcut: Ctrl+A"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.FrameActor"),
		FUIAction(FExecuteAction::CreateLambda([WeakViewport]()
		{
			if (TSharedPtr<SEnhancedProjectilePreviewViewport> Viewport = WeakViewport.Pin())
			{
				Viewport->FocusAllPreviewActors();
			}
		})));

	UE::UnrealEd::AddDefaultShowFlags(Menu);
}
}

class FEnhancedProjectilePreviewViewportClient : public FEditorViewportClient
{
public:
	FEnhancedProjectilePreviewViewportClient(
		FAdvancedPreviewScene& InPreviewScene,
		const TSharedRef<SEnhancedProjectilePreviewViewport>& InViewport,
		const TSharedPtr<FEnhancedProjectileSimulationController>& InSimulationController)
		: FEditorViewportClient(nullptr, &InPreviewScene, InViewport)
		, WeakViewport(InViewport)
		, WeakSimulationController(InSimulationController)
	{
		SetViewLocation(FVector(-450.0, -650.0, 350.0));
		SetViewRotation(FRotator(-25.0, 45.0, 0.0));
		SetViewMode(VMI_Lit);
		SetViewportType(LVT_Perspective);
		SetRealtime(false);
		EngineShowFlags.SetGrid(true);
		EngineShowFlags.SetSelectionOutline(true);
		EngineShowFlags.SetBounds(false);
		EngineShowFlags.SetCollision(false);
	}

	virtual void Tick(float DeltaSeconds) override
	{
		FEditorViewportClient::Tick(DeltaSeconds);

		const TSharedPtr<FEnhancedProjectileSimulationController> Controller = WeakSimulationController.Pin();
		const bool bShouldRealtime = Controller.IsValid() && Controller->IsPlaying();
		if (IsRealtime() != bShouldRealtime)
		{
			SetRealtime(bShouldRealtime);
		}
	}

	virtual void SetWidgetMode(UE::Widget::EWidgetMode NewMode) override
	{
		if (CanSetWidgetMode(NewMode))
		{
			WidgetMode = NewMode;
			FEditorViewportClient::SetWidgetMode(NewMode);
			Invalidate();
		}
	}

	virtual bool CanSetWidgetMode(UE::Widget::EWidgetMode NewMode) const override
	{
		return NewMode == UE::Widget::WM_None
			|| NewMode == UE::Widget::WM_Translate
			|| NewMode == UE::Widget::WM_Rotate
			|| NewMode == UE::Widget::WM_TranslateRotateZ
			|| NewMode == UE::Widget::WM_Scale;
	}

	virtual UE::Widget::EWidgetMode GetWidgetMode() const override
	{
		const TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin();
		const TSharedPtr<FEnhancedProjectileSimulationController> Controller = WeakSimulationController.Pin();
		if (!ViewportWidget.IsValid() || !Controller.IsValid() || !Controller->CanEditPreviewActorTransform(ViewportWidget->GetSelectedActor()))
		{
			return UE::Widget::WM_None;
		}
		return WidgetMode;
	}

	virtual FVector GetWidgetLocation() const override
	{
		if (const TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin())
		{
			if (const AActor* Actor = ViewportWidget->GetSelectedActor())
			{
				return Actor->GetActorLocation();
			}
		}
		return FEditorViewportClient::GetWidgetLocation();
	}

	virtual FMatrix GetWidgetCoordSystem() const override
	{
		if (WidgetCoordSystem == COORD_World)
		{
			return FMatrix::Identity;
		}

		if (const TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin())
		{
			if (const AActor* Actor = ViewportWidget->GetSelectedActor())
			{
				return FRotationMatrix(Actor->GetActorRotation());
			}
		}
		return FMatrix::Identity;
	}

	virtual void SetWidgetCoordSystemSpace(ECoordSystem NewCoordSystem) override
	{
		WidgetCoordSystem = NewCoordSystem == COORD_World ? COORD_World : COORD_Local;
	}

	virtual ECoordSystem GetWidgetCoordSystemSpace() const override
	{
		return WidgetCoordSystem;
	}

	virtual bool InputWidgetDelta(FViewport* InViewport, EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale) override
	{
		const TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin();
		const TSharedPtr<FEnhancedProjectileSimulationController> Controller = WeakSimulationController.Pin();
		AActor* Actor = ViewportWidget.IsValid() ? ViewportWidget->GetSelectedActor() : nullptr;
		if (!ViewportWidget.IsValid() || !Controller.IsValid() || !Controller->CanEditPreviewActorTransform(Actor))
		{
			return false;
		}

		const bool bHasTranslation = !Drag.IsNearlyZero();
		const bool bHasRotation = !Rot.IsNearlyZero();
		const bool bHasScale = !Scale.IsNearlyZero();
		if (!bHasTranslation && !bHasRotation && !bHasScale)
		{
			return false;
		}
		if (bHasRotation && InViewport && InViewport->KeyState(EKeys::RightMouseButton) && !Controller->IsPreviewLauncherSourceActor(Actor))
		{
			return false;
		}

		FTransform NewTransform = Actor->GetActorTransform();
		if (bHasTranslation)
		{
			NewTransform.AddToTranslation(Drag);
		}
		if (bHasRotation)
		{
			NewTransform.ConcatenateRotation(Rot.Quaternion());
			NewTransform.NormalizeRotation();
		}
		if (bHasScale)
		{
			const FVector NewScale = (NewTransform.GetScale3D() + Scale).ComponentMax(FVector(0.01));
			NewTransform.SetScale3D(NewScale);
		}

		Controller->ApplyPreviewActorTransform(Actor, NewTransform);
		Invalidate();
		return true;
	}

	virtual void ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY) override
	{
		if (Key == EKeys::LeftMouseButton && (Event == IE_Pressed || Event == IE_Released))
		{
			if (HActor* ActorHitProxy = HitProxyCast<HActor>(HitProxy))
			{
				if (AActor* Actor = ActorHitProxy->Actor.Get())
				{
					if (TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin())
					{
						ViewportWidget->NotifyActorSelected(Actor);
					}
					return;
				}
			}

			if (TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin())
			{
				ViewportWidget->NotifyActorSelected(nullptr);
			}
			return;
		}

		FEditorViewportClient::ProcessClick(View, HitProxy, Key, Event, HitX, HitY);
	}

	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override
	{
		if (EventArgs.Event == IE_Pressed)
		{
			if (TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin())
			{
				const bool bRightMouseButtonDown = EventArgs.Viewport && EventArgs.Viewport->KeyState(EKeys::RightMouseButton);
				if (EventArgs.Key == EKeys::F)
				{
					ViewportWidget->FocusSelectedActor();
					return true;
				}
				if (EventArgs.Key == EKeys::A && EventArgs.Viewport && EventArgs.Viewport->KeyState(EKeys::LeftControl))
				{
					ViewportWidget->FocusAllPreviewActors();
					return true;
				}
				if (EventArgs.Key == EKeys::G)
				{
					ViewportWidget->ToggleGrid();
					return true;
				}
				if (EventArgs.Key == EKeys::C)
				{
					ViewportWidget->ToggleCollision();
					return true;
				}
				if (EventArgs.Key == EKeys::T)
				{
					ViewportWidget->ToggleTrajectory();
					return true;
				}
				if (!bRightMouseButtonDown && EventArgs.Key == EKeys::W)
				{
					SetWidgetMode(UE::Widget::WM_Translate);
					return true;
				}
				if (!bRightMouseButtonDown && EventArgs.Key == EKeys::E)
				{
					SetWidgetMode(UE::Widget::WM_Rotate);
					return true;
				}
				if (!bRightMouseButtonDown && EventArgs.Key == EKeys::R)
				{
					SetWidgetMode(UE::Widget::WM_Scale);
					return true;
				}
			}
		}

		return FEditorViewportClient::InputKey(EventArgs);
	}

	virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override
	{
		FEditorViewportClient::Draw(View, PDI);

		const TSharedPtr<SEnhancedProjectilePreviewViewport> ViewportWidget = WeakViewport.Pin();
		const TSharedPtr<FEnhancedProjectileSimulationController> Controller = WeakSimulationController.Pin();
		if (!ViewportWidget.IsValid() || !Controller.IsValid())
		{
			return;
		}

		if (ViewportWidget->IsTrajectoryVisible())
		{
			for (const FEnhancedProjectileFrozenTrajectory& FrozenTrajectory : Controller->GetFrozenTrajectories())
			{
				for (int32 Index = 1; Index < FrozenTrajectory.Points.Num(); ++Index)
				{
					PDI->DrawLine(
						FrozenTrajectory.Points[Index - 1].Location,
						FrozenTrajectory.Points[Index].Location,
						FrozenTrajectory.bComparisonTrajectory ? FLinearColor(0.9f, 0.45f, 1.0f, 0.45f) : FLinearColor(0.25f, 0.8f, 1.0f, 0.45f),
						SDPG_Foreground,
						1.0f);
				}
			}

			for (const FEnhancedProjectilePreviewProjectile& PreviewProjectile : Controller->GetPreviewProjectiles())
			{
				for (int32 Index = 1; Index < PreviewProjectile.TrajectoryPoints.Num(); ++Index)
				{
					const FEnhancedProjectileTrajectoryPoint& CurrentPoint = PreviewProjectile.TrajectoryPoints[Index];
					PDI->DrawLine(
						PreviewProjectile.TrajectoryPoints[Index - 1].Location,
						CurrentPoint.Location,
						GetTrajectorySegmentColor(PreviewProjectile, CurrentPoint),
						SDPG_Foreground,
						PreviewProjectile.bComparisonProjectile ? 1.5f : 2.5f);

					if (CurrentPoint.bHasImpacted)
					{
						const FVector MarkerExtent(18.0f, 18.0f, 18.0f);
						const FLinearColor MarkerColor = PreviewProjectile.bComparisonProjectile ? FLinearColor(1.0f, 0.25f, 0.85f) : FLinearColor(1.0f, 0.35f, 0.05f);
						PDI->DrawLine(CurrentPoint.Location - FVector(MarkerExtent.X, 0.0f, 0.0f), CurrentPoint.Location + FVector(MarkerExtent.X, 0.0f, 0.0f), MarkerColor, SDPG_Foreground, 1.5f);
						PDI->DrawLine(CurrentPoint.Location - FVector(0.0f, MarkerExtent.Y, 0.0f), CurrentPoint.Location + FVector(0.0f, MarkerExtent.Y, 0.0f), MarkerColor, SDPG_Foreground, 1.5f);
						PDI->DrawLine(CurrentPoint.Location - FVector(0.0f, 0.0f, MarkerExtent.Z), CurrentPoint.Location + FVector(0.0f, 0.0f, MarkerExtent.Z), MarkerColor, SDPG_Foreground, 1.5f);
					}
				}

				if (const AEnhancedProjectileBase* Projectile = PreviewProjectile.Actor.Get())
				{
					const FEnhancedProjectileDebugSnapshot Snapshot = Projectile->GetDebugSnapshot();
					const FVector Start = Snapshot.Transform.GetLocation();
					const FVector End = Start + Snapshot.Movement.Velocity.GetClampedToMaxSize(300.0f);
					PDI->DrawLine(Start, End, PreviewProjectile.bComparisonProjectile ? FLinearColor(1.0f, 0.1f, 1.0f) : FLinearColor::Green, SDPG_Foreground, 2.0f);

					if (Snapshot.bHasSourceTransform)
					{
						PDI->DrawLine(Start, Snapshot.SourceTransform.GetLocation(), FLinearColor::Blue, SDPG_Foreground, 1.0f);
					}

					if (Snapshot.bHealthEnabled)
					{
						const float HealthAlpha = Snapshot.MaxHealth > UE_KINDA_SMALL_NUMBER
							? FMath::Clamp(Snapshot.CurrentHealth / Snapshot.MaxHealth, 0.0f, 1.0f)
							: (Snapshot.bHealthDepleted ? 0.0f : 1.0f);
						const FVector BarLeft = Start + FVector(0.0f, -44.0f, 58.0f);
						const FVector BarRight = Start + FVector(0.0f, 44.0f, 58.0f);
						const FVector BarFill = FMath::Lerp(BarLeft, BarRight, HealthAlpha);
						PDI->DrawLine(BarLeft, BarRight, FLinearColor(0.75f, 0.05f, 0.05f), SDPG_Foreground, 3.0f);
						PDI->DrawLine(BarLeft, BarFill, Snapshot.bHealthDepleted ? FLinearColor::Red : FLinearColor(0.1f, 0.9f, 0.25f), SDPG_Foreground, 4.0f);
					}
				}
			}
		}

		if (const UEnhancedProjectileSimulationScenario* Scenario = Controller->GetScenario())
		{
			const bool bSelectedSource = Controller->CanEditPreviewActorTransform(ViewportWidget->GetSelectedActor());
			if (Scenario->Source.SourceType == EEnhancedProjectileSimulationSourceType::LauncherActor)
			{
				DrawLauncherSourceVisualization(PDI, *Controller, bSelectedSource);
			}
			else
			{
				DrawCharacterSourceVisualization(PDI, *Controller, bSelectedSource);
			}
		}

		TArray<TWeakObjectPtr<AActor>> PreviewActors;
		Controller->GetPreviewWorldActors(PreviewActors);
		if (ViewportWidget->AreActorBoundsVisible())
		{
			for (const TWeakObjectPtr<AActor>& ActorPtr : PreviewActors)
			{
				const AActor* Actor = ActorPtr.Get();
				if (Actor && Actor != ViewportWidget->GetSelectedActor())
				{
					DrawActorBounds(PDI, Actor, FLinearColor(0.1f, 0.5f, 1.0f, 0.35f), 0.5f);
				}
			}
		}

		if (const AActor* SelectedActor = ViewportWidget->GetSelectedActor())
		{
			DrawActorBounds(PDI, SelectedActor, FLinearColor::Yellow, 2.5f);
		}
	}

	void ToggleGrid()
	{
		EngineShowFlags.SetGrid(!EngineShowFlags.Grid);
		Invalidate();
	}

	void ToggleCollision()
	{
		EngineShowFlags.SetCollision(!EngineShowFlags.Collision);
		SetViewMode(EngineShowFlags.Collision ? VMI_CollisionPawn : VMI_Lit);
		Invalidate();
	}

	bool IsGridVisible() const
	{
		return EngineShowFlags.Grid;
	}

	bool IsCollisionVisible() const
	{
		return EngineShowFlags.Collision;
	}

	void FocusActor(AActor* Actor, bool bInstant = false)
	{
		const FBox Bounds = GetSafeActorBounds(Actor);
		if (Bounds.IsValid)
		{
			FocusViewportOnBox(Bounds.ExpandBy(160.0), bInstant);
			Invalidate();
		}
	}

	void FocusActors(const TArray<TWeakObjectPtr<AActor>>& Actors, bool bInstant = false)
	{
		FBox CombinedBounds(ForceInit);
		for (const TWeakObjectPtr<AActor>& ActorPtr : Actors)
		{
			const FBox Bounds = GetSafeActorBounds(ActorPtr.Get());
			if (Bounds.IsValid)
			{
				CombinedBounds += Bounds;
			}
		}

		if (CombinedBounds.IsValid)
		{
			FocusViewportOnBox(CombinedBounds.ExpandBy(240.0), bInstant);
			Invalidate();
		}
	}

private:
	TWeakPtr<SEnhancedProjectilePreviewViewport> WeakViewport;
	TWeakPtr<FEnhancedProjectileSimulationController> WeakSimulationController;
	UE::Widget::EWidgetMode WidgetMode = UE::Widget::WM_Translate;
	ECoordSystem WidgetCoordSystem = COORD_Local;
};

void SEnhancedProjectilePreviewViewport::Construct(const FArguments& InArgs)
{
	SimulationController = InArgs._SimulationController;
	OnActorSelected = InArgs._OnActorSelected;
	SEditorViewport::Construct(SEditorViewport::FArguments());
}

TSharedRef<FEditorViewportClient> SEnhancedProjectilePreviewViewport::MakeEditorViewportClient()
{
	check(SimulationController.IsValid());
	const TSharedRef<SEnhancedProjectilePreviewViewport> ThisRef = StaticCastSharedRef<SEnhancedProjectilePreviewViewport>(SharedThis(this));
	PreviewViewportClient = MakeShared<FEnhancedProjectilePreviewViewportClient>(
		SimulationController->GetPreviewScene(),
		ThisRef,
		SimulationController);
	return PreviewViewportClient.ToSharedRef();
}

TSharedPtr<SWidget> SEnhancedProjectilePreviewViewport::BuildViewportToolbar()
{
	const FName ViewportToolbarName = TEXT("EnhancedProjectileSimulator.ViewportToolbar");
	if (!UToolMenus::Get()->IsMenuRegistered(ViewportToolbarName))
	{
		UToolMenu* const ViewportToolbarMenu = UToolMenus::Get()->RegisterMenu(
			ViewportToolbarName,
			NAME_None,
			EMultiBoxType::SlimHorizontalToolBar);
		ViewportToolbarMenu->StyleName = "ViewportToolbar";
		ViewportToolbarMenu->bSeparateSections = false;

		FToolMenuSection& LeftSection = ViewportToolbarMenu->AddSection("Left");
		LeftSection.AddEntry(UE::UnrealEd::CreateTransformsSubmenu());
		LeftSection.AddEntry(UE::UnrealEd::CreateSnappingSubmenu());

		FToolMenuSection& RightSection = ViewportToolbarMenu->AddSection("Right");
		RightSection.Alignment = EToolMenuSectionAlign::Last;

		RightSection.AddEntry(UE::UnrealEd::CreateCameraSubmenu(UE::UnrealEd::FViewportCameraMenuOptions().ShowAll()));

		if (!UToolMenus::Get()->IsMenuRegistered(TEXT("UnrealEd.ViewportToolbar.View")))
		{
			UToolMenus::Get()->RegisterMenu(TEXT("UnrealEd.ViewportToolbar.View"));
		}
		if (!UToolMenus::Get()->IsMenuRegistered(TEXT("EnhancedProjectileSimulator.ViewportToolbar.ViewModes")))
		{
			UToolMenus::Get()->RegisterMenu(
				TEXT("EnhancedProjectileSimulator.ViewportToolbar.ViewModes"),
				TEXT("UnrealEd.ViewportToolbar.View"));
		}
		RightSection.AddEntry(UE::UnrealEd::CreateViewModesSubmenu());
		RightSection.AddEntry(UE::UnrealEd::CreateShowSubmenu(FNewToolMenuDelegate::CreateStatic(&FillEnhancedProjectileShowSubmenu)));
		RightSection.AddEntry(UE::UnrealEd::CreatePerformanceAndScalabilitySubmenu());
	}

	FToolMenuContext ViewportToolbarContext;
	ViewportToolbarContext.AppendCommandList(GetCommandList());

	UUnrealEdViewportToolbarContext* const ContextObject = UE::UnrealEd::CreateViewportToolbarDefaultContext(SharedThis(this));
	ContextObject->IsViewModeSupported = UE::UnrealEd::IsViewModeSupportedDelegate::CreateStatic(&IsEnhancedProjectileViewModeSupported);
	ContextObject->DoesViewModeMenuShowSection =
		UE::UnrealEd::DoesViewModeMenuShowSectionDelegate::CreateStatic(&DoesEnhancedProjectileViewModeMenuShowSection);
	ViewportToolbarContext.AddObject(ContextObject);

	return UToolMenus::Get()->GenerateWidget(ViewportToolbarName, ViewportToolbarContext);
}

void SEnhancedProjectilePreviewViewport::PopulateViewportOverlays(TSharedRef<SOverlay> Overlay)
{
	Overlay->AddSlot()
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Bottom)
	.Padding(8.0f)
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(8.0f, 4.0f))
		.Visibility_Lambda([this]()
		{
			return bShowSelectionOverlay ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SNew(STextBlock)
			.Text(this, &SEnhancedProjectilePreviewViewport::GetViewportOverlayText)
			.ColorAndOpacity(FSlateColor::UseForeground())
		]
	];
}

void SEnhancedProjectilePreviewViewport::SetSelectedActor(AActor* InActor)
{
	SelectedActor = InActor;
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->Invalidate();
	}
	Invalidate();
}

AActor* SEnhancedProjectilePreviewViewport::GetSelectedActor() const
{
	return SelectedActor.Get();
}

void SEnhancedProjectilePreviewViewport::FocusSelectedActor()
{
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->FocusActor(SelectedActor.Get());
	}
}

void SEnhancedProjectilePreviewViewport::FocusAllPreviewActors()
{
	if (!SimulationController.IsValid() || !PreviewViewportClient.IsValid())
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> PreviewActors;
	SimulationController->GetPreviewWorldActors(PreviewActors);
	PreviewViewportClient->FocusActors(PreviewActors);
}

void SEnhancedProjectilePreviewViewport::ToggleGrid()
{
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->ToggleGrid();
	}
}

void SEnhancedProjectilePreviewViewport::ToggleCollision()
{
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->ToggleCollision();
	}
}

void SEnhancedProjectilePreviewViewport::ToggleTrajectory()
{
	bShowTrajectory = !bShowTrajectory;
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->Invalidate();
	}
	Invalidate();
}

void SEnhancedProjectilePreviewViewport::ToggleActorBounds()
{
	bShowActorBounds = !bShowActorBounds;
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->Invalidate();
	}
	Invalidate();
}

void SEnhancedProjectilePreviewViewport::ToggleSelectionOverlay()
{
	bShowSelectionOverlay = !bShowSelectionOverlay;
	Invalidate();
}

void SEnhancedProjectilePreviewViewport::InvalidatePreview()
{
	if (PreviewViewportClient.IsValid())
	{
		PreviewViewportClient->Invalidate();
	}
	Invalidate();
}

bool SEnhancedProjectilePreviewViewport::IsGridVisible() const
{
	return PreviewViewportClient.IsValid() && PreviewViewportClient->IsGridVisible();
}

bool SEnhancedProjectilePreviewViewport::IsCollisionVisible() const
{
	return PreviewViewportClient.IsValid() && PreviewViewportClient->IsCollisionVisible();
}

void SEnhancedProjectilePreviewViewport::OnFocusViewportToSelection()
{
	FocusSelectedActor();
}

FText SEnhancedProjectilePreviewViewport::GetViewportOverlayText() const
{
	const int32 LiveCount = SimulationController.IsValid() ? SimulationController->GetLiveProjectileCount() : 0;
	const int32 SpawnedCount = SimulationController.IsValid() ? SimulationController->GetSpawnedProjectileCount() : 0;
	return FText::Format(
		LOCTEXT("ViewportOverlayFormat", "Selected: {0} | Live: {1} | Spawned: {2} | A cyan/orange, B magenta | F: frame, G: grid, C: collision, T: trajectory"),
		GetActorLabelText(SelectedActor.Get()),
		FText::AsNumber(LiveCount),
		FText::AsNumber(SpawnedCount));
}

void SEnhancedProjectilePreviewViewport::NotifyActorSelected(AActor* InActor)
{
	SetSelectedActor(InActor);
	OnActorSelected.ExecuteIfBound(InActor);
}

#undef LOCTEXT_NAMESPACE
