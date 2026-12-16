// Fill out your copyright notice in the Description page of Project Settings.

#include "BikeProjectPlayerController.h"

#include "BikeCharacter.h"
#include "BikeGameInstance.h"

ABikeProjectPlayerController::ABikeProjectPlayerController()
{
	// Sets the starting values for non bike input to current time, so the first input isn't very long
	TimeStartLeft = FPlatformTime::Seconds();
	TimeStartRight = FPlatformTime::Seconds();
	// Reserves memory for the pedal array
	PedalTimes.Reserve(ARRAYMAXSIZE + 1);

	// Default variables
	PowerLevelCurrent = 0;
	PowerLevelTarget = 0;
	PowerAlpha = 0;

	MovePauseBlocked = false;
	MoveUIBlocked = false;

	//PlayerHealth = 8;
	CurrencyCount = 0;
	CurrencyBase = 5;
	CurrencyMultPos = 0.1f;
	CurrencyMultRevive = 0.2f;
	CurrencyMultDead = 0.8f;

	PlayerMoveEnum = PME_Normal;
}

void ABikeProjectPlayerController::BeginPlay()
{
    Super::BeginPlay();
    SetInputMode(FInputModeGameOnly());

	ABikeCharacter* PawnInstanceRef = Cast<ABikeCharacter>(GetPawn());
	SetViewTarget(PawnInstanceRef);
	PowerLevelMax = PawnInstanceRef->GetRawPower(EPowerLevels::MAXIMUM);

	// setting up the ble input 
	UBikeGameInstance* GameInstanceRef = Cast<UBikeGameInstance>(GetGameInstance());

	if (GameInstanceRef)
	{
		GameInstanceRef->BluetoothInputPressedSignal.AddDynamic(this,&ABikeProjectPlayerController::HandleInputPressed);
	}

	// set current gear to default
	CurrentGear = DefaultGear;
	GameInstanceRef->SetCurrentGear(CurrentGear);
}

// Called every frame
void ABikeProjectPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ABikeCharacter* PawnInstanceRef = Cast<ABikeCharacter>(GetPawn());
	UBikeGameInstance* GameInstanceRef = Cast<UBikeGameInstance>(GetGameInstance());

	switch (PlayerMoveEnum)
	{
	case PME_BossCharge:
		if (PowerLevelMax < PowerLevelTarget) PowerLevelMax = PowerLevelTarget;
	case PME_Normal:
		//GEngine->AddOnScreenDebugMessage(-1, DeltaTime, FColor::Green, TEXT("In Normal"), true);
	case PME_BossDodge:
	case PME_BossCooldown:

		float TempPower;

		PowerLevelBP = GameInstanceRef->GetBluetoothPower(); // CHANGED FROM GET SPEED! MOVE BACK LATER

		if (PowerLevelKB > PowerLevelBP)
		{
			PowerLevelKB -= 5 * DeltaTime;

			TempPower = PowerLevelKB;
		}
		else {
			TempPower = PowerLevelBP;
		}

		if (IsBraking)
		{
			float BrakePower = TempPower;

			float BrakeToApply = 0;

			// when a brake is held, we want to go down "1" lane, so need to work out the maths on that. So like if current power is 200 and then lane down starts at 100 - 150, we want to go to 125 (or somehwere in the middle idk)

			int CurrLane = PawnInstanceRef->GetPowerLane();

			// we need to get the lane that the player "should be in" as otherwise the player will jump around like mad

			if (PawnInstanceRef->GetRawPower(EPowerLevels::UPPER) < BrakePower) // if should be in lane 2
			{
				CurrLane = 2;
			}
			else if (PawnInstanceRef->GetRawPower(EPowerLevels::MIDDLE) < BrakePower) // if should be in lane 1
			{
				CurrLane = 1;
			}

			if (CurrLane == 2) // if in the third lane
			{
				if (NumberOfBrakesHeld == 2) // if holding both brakes
				{
					int TargetPower = (PawnInstanceRef->GetRawPower(EPowerLevels::LOWER) + PawnInstanceRef->GetRawPower(EPowerLevels::MIDDLE)) / 2; // returns middle power / 2, giving us halfway into left lane, WRONG,
					BrakeToApply = BrakePower - TargetPower;
					UE_LOG(LogTemp, Warning, TEXT("2 BRAKES LANE 2"));
				}
				else
				{
					int TargetPower = (PawnInstanceRef->GetRawPower(EPowerLevels::MIDDLE) + PawnInstanceRef->GetRawPower(EPowerLevels::UPPER)) / 2; // returns upper power / 2, giving us halfway into left lane
					BrakeToApply = BrakePower - TargetPower;
					UE_LOG(LogTemp, Warning, TEXT("1 BRAKES LANE 2"));
				}
			}
			else if (CurrLane == 1) // if in the middle lane
			{
				int TargetPower = (PawnInstanceRef->GetRawPower(EPowerLevels::LOWER) + PawnInstanceRef->GetRawPower(EPowerLevels::MIDDLE)) / 2; // returns middle power / 2, giving us halfway into left lane
				BrakeToApply = BrakePower - TargetPower;
				UE_LOG(LogTemp, Warning, TEXT("any BRAKES LANE 1"));
			}
			else// when in the left/first lane, we cant go down any lanes, so just apply a flat reduction?
			{
				UE_LOG(LogTemp, Warning, TEXT("any BRAKES LANE 0"));
			}

			TempPower -= BrakeToApply;
		}
		// TODO Store PowerLevelBP as the telemetry that's saved, use TempPower as the value used in gameplay!


		PowerTransition(DeltaTime, TempPower);

		break;
	case PME_BossAttack:
		
		PowerTransition(DeltaTime, PowerLevelAuto);
		break;
	case PME_SlowDown:

		PowerLevelAuto -= PowerLevelAuto * 0.95f * DeltaTime;
		PowerTransition(DeltaTime, PowerLevelAuto);
		break;
	default:
		break;
	}

	//GEngine->AddOnScreenDebugMessage(-1, DeltaTime, FColor::Green, TEXT("Power: ") + FString::SanitizeFloat(PowerLevel), true);
	PawnInstanceRef->SetCurrentPower(PowerLevel);

	if (!MovePauseBlocked && !MoveUIBlocked && !GetWorld()->IsPaused()) PawnInstanceRef->Movement(DeltaTime);
	else PawnInstanceRef->ZeroPrevMov();
}

// Called to bind functionality to input
void ABikeProjectPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Set up "movement" bindings.
	InputComponent->BindAction("PedalLeftButton", IE_Pressed, this, &ABikeProjectPlayerController::PedalLeftStart);
	InputComponent->BindAction("PedalRightButton", IE_Pressed, this, &ABikeProjectPlayerController::PedalRightStart);
}

float ABikeProjectPlayerController::GetPowerLevel() const
{
	return PowerLevel;
}

float ABikeProjectPlayerController::GetPowerLevelMax() const
{
	return PowerLevelMax;
}

// Sets time for left input and calls AddTime
void ABikeProjectPlayerController::PedalLeftStart()
{
	TimeStartLeft = FPlatformTime::Seconds();
	AddTime();
}

// Sets time for right input and calls AddTime
void ABikeProjectPlayerController::PedalRightStart()
{
	TimeStartRight = FPlatformTime::Seconds();
	AddTime();
}

// Finds the absolute difference between the two inputs and adds to the PedalTimes array
// Calls CalculateBPM
void ABikeProjectPlayerController::AddTime()
{
	double TimeValue = abs(TimeStartLeft - TimeStartRight);

	// Adds the value to the array and checks to make sure the array is ARRAYMAXSIZE long
	PedalTimes.Add(TimeValue);
	if (PedalTimes.Num() > ARRAYMAXSIZE) PedalTimes.RemoveAt(0);

	CalculateBPM();
}

// Calculates the PowerLevel
void ABikeProjectPlayerController::CalculateBPM()
{
	RPM = 0;
	for (auto& Time : PedalTimes)
	{
		RPM += Time;
	}
	// Length of one beat
	RPM = RPM / PedalTimes.Num();
	// Beats-per-second
	RPM = 1 / RPM;
	// Beats-per-minute
	RPM *= 60;

	// Scale to other devices
	PowerLevelKB = RPM / 40;
	PowerLevelKB *= 10; //adjusting kb input to work better with higher power values
}

void ABikeProjectPlayerController::PowerTransition(float DeltaTime, float NewPower)
{
	if (PowerLevelTarget != NewPower)
	{
		PowerLevelCurrent = PowerLevelTarget;
		PowerLevelTarget = NewPower;
		PowerAlpha = 0;
	}

	PowerAlpha += DeltaTime / PowerInterp;
	PowerAlpha = FMath::Clamp(PowerAlpha, 0.f, 1.f);
	PowerLevel = FMath::Lerp(PowerLevelCurrent, PowerLevelTarget, PowerAlpha);

	//PowerLevel = NewPower;
}

bool ABikeProjectPlayerController::GetMovePauseBlocked() const
{
	return MovePauseBlocked;
}

void ABikeProjectPlayerController::SetMovePauseBlocked(bool Blocking)
{
	MovePauseBlocked = Blocking;
}

bool ABikeProjectPlayerController::GetMoveUIBlocked() const
{
	return MoveUIBlocked;
}

void ABikeProjectPlayerController::SetMoveUIBlocked(bool Blocking)
{
	if (Blocking) PowerLevelKB = 0;
	MoveUIBlocked = Blocking;
}

//void ABikeProjectPlayerController::IncPlayerHealth_Implementation(bool MaxHealth)
//{
//	if (MaxHealth) PlayerHealth = 8;
//	else if (PlayerHealth < 8) PlayerHealth++;
//}

//void ABikeProjectPlayerController::PlayerHit_Implementation(bool OffScreen)
//{
//	PlayerHealth--;
//}
//
//int ABikeProjectPlayerController::GetPlayerHealth() const
//{
//	return PlayerHealth;
//}

void ABikeProjectPlayerController::ResetCurrency()
{
	CurrencyCount = 0;
}

void ABikeProjectPlayerController::SetCurrency_Implementation(bool PositiveChange, int Multiplier)
{
	if (PositiveChange)
	{
		CurrencyCount += CurrencyBase * Multiplier + CurrencyCount * CurrencyMultPos;
	}
	else CurrencyCount -= CurrencyCount * CurrencyMultRevive;
}

int ABikeProjectPlayerController::GetCurrency() const
{
	return CurrencyCount;
}

void ABikeProjectPlayerController::SetMoveEnum_Implementation(EPlayerMove NewState, float DeltaTime)
{
	PlayerMoveEnum = NewState;
	ABikeCharacter* PawnInstanceRef = Cast<ABikeCharacter>(GetPawn());

	switch (PlayerMoveEnum)
	{
	case PME_Normal:
		SetViewTargetWithBlend(PawnInstanceRef, 1.0f);
		PawnInstanceRef->SetLaneBlocked(false);
		break;
	case PME_BossCharge:
		PawnInstanceRef->ChangePowerLane(1, DeltaTime);
		PawnInstanceRef->SetLaneBlocked(true);
		break;
	case PME_BossDodge:
		SetViewTargetWithBlend(PawnInstanceRef, 1.0f);
		PawnInstanceRef->SetLaneBlocked(false);
		break;
	case PME_BossAttack:
		PowerLevelAuto = PowerLevelTarget;
		PawnInstanceRef->ChangePowerLane(1, DeltaTime);
		PawnInstanceRef->SetLaneBlocked(true);
		break;
	case PME_BossCooldown:
		PowerLevelAuto = PowerLevelTarget;
		PawnInstanceRef->ChangePowerLane(1, DeltaTime);
		PawnInstanceRef->SetLaneBlocked(true);
		break;
	case PME_SlowDown:
		SetViewTargetWithBlend(PawnInstanceRef, 1.0f);
		PawnInstanceRef->SetLaneBlocked(true);
		break;
	default:
		break;
	}
}

EPlayerMove ABikeProjectPlayerController::GetMoveEnum() const
{
	return PlayerMoveEnum;
}

void ABikeProjectPlayerController::HandleInputPressed(EBluetoothInputs Input)
{
	UBikeGameInstance* GameInstanceRef = Cast<UBikeGameInstance>(GetGameInstance());

	switch (Input)
	{
	case EBluetoothInputs::LFRONTSHIFT:
		GameInstanceRef->MakeGearChangeRequest(false);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	case EBluetoothInputs::LBACKSHIFT:
		GameInstanceRef->MakeGearChangeRequest(false);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	case EBluetoothInputs::LEFTA:
		break;
	case EBluetoothInputs::UPA:
		break;
	case EBluetoothInputs::RIGHTA:
		break;
	case EBluetoothInputs::DOWNA:
		break;
	case EBluetoothInputs::SQUARE:
		break;
	case EBluetoothInputs::CROSS:
		break;
	case EBluetoothInputs::LBRAKE:
		break;
	case EBluetoothInputs::LINSIDESHIFT:
		GameInstanceRef->MakeGearChangeRequest(false);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	case EBluetoothInputs::RFRONTSHIFT:
		GameInstanceRef->MakeGearChangeRequest(true);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	case EBluetoothInputs::RBACKSHIFT:
		GameInstanceRef->MakeGearChangeRequest(true);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	case EBluetoothInputs::ABUT:
		break;
	case EBluetoothInputs::YBUT:
		break;
	case EBluetoothInputs::ZBUT:
		break;
	case EBluetoothInputs::BBUT:
		break;
	case EBluetoothInputs::TRIANGLE:
		break;
	case EBluetoothInputs::CIRCLE:
		break;
	case EBluetoothInputs::RBRAKE:
		break;
	case EBluetoothInputs::RINSIDESHIFT:
		GameInstanceRef->MakeGearChangeRequest(true);
		SetGear(GameInstanceRef->GetCurrentGear());
		break;
	default:
		break;
	}
}

void ABikeProjectPlayerController::SetGear_Implementation(int NewGear)
{
	CurrentGear = NewGear;
}

int ABikeProjectPlayerController::GetDefaultGear() const
{
	return DefaultGear;
}

void ABikeProjectPlayerController::ChangePowerInterp(float Change)
{
	PowerInterp += Change;
}


float ABikeProjectPlayerController::GetPowerInterp()
{
	return PowerInterp;
}