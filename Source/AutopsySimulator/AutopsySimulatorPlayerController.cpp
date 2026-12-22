// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "AutopsySimulatorPlayerController.h"
#include "ClinicHUD.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "AutopsySimulatorCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "AutopsySimulator.h"
#include "Widgets/Input/SVirtualJoystick.h"

AAutopsySimulatorPlayerController::AAutopsySimulatorPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AAutopsySimulatorCameraManager::StaticClass();
}

void AAutopsySimulatorPlayerController::BeginPlay()
{
	Super::BeginPlay();
    if (IsLocalPlayerController() && GetWorld()->GetMapName().EndsWith(TEXT("L_Night"))) ClientSetHUD(AClinicHUD::StaticClass());

	
	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogAutopsySimulator, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AAutopsySimulatorPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
	
}

bool AAutopsySimulatorPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}


#include "InputKeyEventArgs.h"
bool AAutopsySimulatorPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (auto* H=Cast<AClinicHUD>(GetHUD()); H && H->MenuInput(Params.Key,Params.Event)) return true;
    return Super::InputKey(Params);
}
