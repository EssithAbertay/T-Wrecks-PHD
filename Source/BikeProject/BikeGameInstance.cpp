// Fill out your copyright notice in the Description page of Project Settings.

#include "BikeGameInstance.h"

#include "BikeProject.h"
#include "HAL/FileManager.h" 
#include "Engine/Engine.h" 

#include "Async/Async.h"

void UBikeGameInstance::Init()
{
	Super::Init();

	UE_LOG(LogTemp, Warning, TEXT("Game Instance Init"));

	Circumference = 2100;
	PhysicalSpeed = -1.f;
	MobileSpeed = -1.f;

	SensorEnabled = false;
	MobileEnabled = false;
	MobileState = -1;

	MobileTask = nullptr;
	PhysicalTask = nullptr;

	AverageGameCadence = 0;
	// deprecated saving logic, now handled in subsystem
	//// Only load game stats if the load .sav file exists
	//const FString SaveSlotName = FString(TEXT("PlayerSaveSlot"));

	//// Checks for save data, if it exists then it loads the maximum power in the save and sets tutorial state to false (player has already done tutorial)
	//if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	//{
	//	class UBikeProjectSaveGame* LoadInstance = Cast<UBikeProjectSaveGame>(UGameplayStatics::CreateSaveGameObject(UBikeProjectSaveGame::StaticClass()));
	//	LoadInstance = Cast<UBikeProjectSaveGame>(UGameplayStatics::LoadGameFromSlot(LoadInstance->SaveSlotName, LoadInstance->UserIndex));
	//	PlayerStats = LoadInstance->SaveStats;
	//	TutorialState = false;
	//}
	//// Else set tutorial state to true
	//else
	//{
	//	TutorialState = true;
	//}


}

void UBikeGameInstance::Shutdown()
{
	StopPhysicalTask();
	StopMobileTask();

	StopBluetoothTask();
}

void UBikeGameInstance::SetPhysicalSpeed(float NewSpeed)
{
	switch (DeviceType)
	{
	case 1:
		PhysicalSpeed = NewSpeed * Circumference / 1000.f;
		break;
	case 2:
		PhysicalSpeed = NewSpeed * 60.f;
		break;
	case 3:
		PhysicalSpeed = NewSpeed;
		break;
	default:
		break;
	}
}

void UBikeGameInstance::SetMobileSpeed(float NewSpeed)
{
	MobileSpeed = NewSpeed;
}

float UBikeGameInstance::GetSpeed()
{
	if (SensorEnabled) return PhysicalSpeed;
	else return MobileSpeed;
}

float UBikeGameInstance::GetPhysicalSpeed() const
{
	return PhysicalSpeed;
}

float UBikeGameInstance::GetMobileSpeed() const
{
	return MobileSpeed;
}

void UBikeGameInstance::SetCircumference(float newCircumference)
{
	Circumference = newCircumference;
}

FPlayerStats UBikeGameInstance::GetPlayerStats() const
{
	return PlayerStats;
}

void UBikeGameInstance::SetPlayerStats(FPlayerStats Stats)
{
	PlayerStats = Stats;
}

void UBikeGameInstance::SetHighScore(int NewScore)
{
	PlayerStats.HighScore = FMath::Max(PlayerStats.HighScore, NewScore); // set the highscore as the higher score between the two.
}

int UBikeGameInstance::GetHighScore() const
{
	return PlayerStats.HighScore;
}

void UBikeGameInstance::ResetHighScore()
{
	PlayerStats.HighScore = 0;
}

// this gets replaced with saving in the subsystem
//void UBikeGameInstance::SavePlayerStats()
//{
//	if (UBikeProjectSaveGame* SaveGameInstance = Cast<UBikeProjectSaveGame>(UGameplayStatics::CreateSaveGameObject(UBikeProjectSaveGame::StaticClass())))
//	{
//		// Set data on the savegame object.
//		SaveGameInstance->SaveStats = PlayerStats;
//
//		// Save the data immediately.
//		if (UGameplayStatics::SaveGameToSlot(SaveGameInstance, SaveGameInstance->SaveSlotName, SaveGameInstance->UserIndex))
//		{
//			// Save succeeded.
//			TutorialState = false;
//		}
//	}
//}

void UBikeGameInstance::SetMaxPower(float NewMaxPower)
{
	PlayerStats.PlayerMaxBluetoothPower = NewMaxPower;

	// Deprecated
	//PlayerStats.PlayerMaxPower[GetConnectedState()] = newMaxPower;	
}

float UBikeGameInstance::GetMaxPower() const
{
	return PlayerStats.PlayerMaxBluetoothPower <= 0 ? DefaultMaxPower : PlayerStats.PlayerMaxBluetoothPower;
	// Deprecated
	//return PlayerStats.PlayerMaxPower[GetConnectedState()];
}

void UBikeGameInstance::UpdateCurrency(int Amount)
{
	PlayerStats.TotalCurrency += Amount;
}

int UBikeGameInstance::GetCurrency() const
{
	return PlayerStats.TotalCurrency;
}

void UBikeGameInstance::UpdateCostumeIndex(int Index, int Value)
{
	PlayerStats.CostumeStatus[Index] = Value;
}

int UBikeGameInstance::GetCostumeValue(int Index) const
{
	return PlayerStats.CostumeStatus[Index];
}

int UBikeGameInstance::GetCostumeEquipped() const
{
	int Index = 0;
	for (const int &i : PlayerStats.CostumeStatus)
	{
		if (i == 2) return Index;
		Index++;
	}
	return 0;
}

void UBikeGameInstance::IncDistTravelled(float Distance)
{
	PlayerStats.TotalDistanceRan += Distance;
}

void UBikeGameInstance::IncBossChunks()
{
	PlayerStats.BossChunks++;
}

void UBikeGameInstance::IncMainGMCount()
{
	PlayerStats.MainGameModeCount++;
}

void UBikeGameInstance::IncEndlessGMCount()
{
	PlayerStats.EndlessGameModeCount++;
}

void UBikeGameInstance::IncStagesComplete()
{
	PlayerStats.StagesComplete++;
}

bool UBikeGameInstance::GetTutorialState() const
{
	return TutorialState;
}

void UBikeGameInstance::StartPhysicalTask(bool LoadDevice)
{
	PhysicalTask = new BikePhysicalInput(this, LoadDevice);
}

void UBikeGameInstance::StopPhysicalTask()
{
	SensorEnabled = false;
	if (PhysicalTask != nullptr) delete PhysicalTask;
	PhysicalTask = nullptr;
}

void UBikeGameInstance::StartMobileTask()
{
	MobileTask = new BikeMobileInput(this);
}

void UBikeGameInstance::StopMobileTask()
{
	MobileState = -1;
	MobileSpeed = -1.f;
	if (MobileTask != nullptr) delete MobileTask;
	MobileTask = nullptr;
}

int UBikeGameInstance::GetConnectedState() const
{
	if (SensorEnabled) return 2;
	else if (MobileEnabled) return 1;
	else return 0;
}

void UBikeGameInstance::SetSensorEnabled(bool NewValue)
{
	SensorEnabled = NewValue;
}

bool UBikeGameInstance::GetSensorEnabled() const
{
	return SensorEnabled;
}

void UBikeGameInstance::SetMobileEnabled(bool NewValue)
{
	MobileEnabled = NewValue;
}

bool UBikeGameInstance::GetMobileEnabled() const
{
	return MobileEnabled;
}

void UBikeGameInstance::SetMobileState(int NewValue)
{
	MobileState = NewValue;
	MobileSpeed = 0.f;
	MobileMessage = 0.f;
}

int UBikeGameInstance::GetMobileState() const
{
	return MobileState;
}

void UBikeGameInstance::SetMobileMessage(int NewValue)
{
	MobileMessage = NewValue;
}

int UBikeGameInstance::GetMobileMessage() const
{
	return MobileMessage;
}

void UBikeGameInstance::SetDeviceType(int NewValue)
{
	DeviceType = NewValue;
}

int UBikeGameInstance::GetDeviceType() const
{
	return DeviceType;
}

void UBikeGameInstance::SetDeviceAddress(FString NewValue)
{
	DeviceAddress = NewValue;
}

FString UBikeGameInstance::GetDeviceAddress() const
{
	return DeviceAddress;
}

bool UBikeGameInstance::GetIsPlaying() const
{
	return IsPlaying;
}

void UBikeGameInstance::SetIsPlaying(bool InGame)
{
	IsPlaying = InGame;
}

void UBikeGameInstance::StartBluetoothTask()
{
	UE_LOG(LogTemp, Warning, TEXT("Beginning bluetooth task!"));
	UE_LOG(LogTemp, Warning, TEXT("Attempting to create thread"));

	BluetoothTask = new BikeBluetoothInput(this);
}

void UBikeGameInstance::StopBluetoothTask()
{
	if (BluetoothTask != nullptr) delete BluetoothTask;
	BluetoothTask = nullptr;
}

void UBikeGameInstance::SetDesiredConnection(int connectionValue)
{
	desiredConnection = connectionValue;
}

int UBikeGameInstance::GetDesiredConnection() const
{
	return desiredConnection;
}

float UBikeGameInstance::GetBluetoothPower() const
{
	return BluetoothPower;
}

void UBikeGameInstance::SetBluetoothPower(float BTPower)
{
	BluetoothPower = BTPower;
	BluetoothPowerChangedSignal.Broadcast(BTPower);

	// after setting current btpower, check if we are currently playing, if so then we want to use it to average the btpower!
	if (IsPlaying)
	{
		// TODO: Account for boss sprint!
		TotalBluetoothPower += BTPower;
		BluetoothPowerCount++;
		AverageGameBluetoothPower = TotalBluetoothPower / BluetoothPowerCount;
	}
}

float UBikeGameInstance::GetAverageBluetoothGamePower() const
{
	return AverageGameBluetoothPower;
}

void UBikeGameInstance::MakeConnectionRequest(EBluetoothConnectionDevice DeviceToConnect, const FString& RequestedConnectionAddress)
{
	UE_LOG(LogTemp, Warning, TEXT("Connection Request %s | Device Type %d"), *RequestedConnectionAddress, static_cast<int32>(DeviceToConnect))

	BluetoothTask->RequestConnection(RequestedConnectionAddress, DeviceToConnect);
}

void UBikeGameInstance::MakeScanStartStopRequest(bool bStartScan)
{
	if (bStartScan)
	{
		UE_LOG(LogTemp, Warning, TEXT("Requesting Scan Start"));

		BluetoothTask->RequestScanStart();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Requesting Scan Stop"));

		BluetoothTask->RequestScanStop();
	}
}

void UBikeGameInstance::MakeGearChangeRequest(bool bGearUp)
{
	// this could be better
	if (bGearUp)
	{
		if (CurrentGear == MaxGear) // can't exceed max gear (12 by default)
		{
			return;
		}
		PreviousGear = CurrentGear;
		CurrentGear++;	
	}
	else
	{
		if (CurrentGear == 1) // can't go below minimum gear (1 by default)
		{
			return;
		}
		PreviousGear = CurrentGear;
		CurrentGear--;
	}

	if (BluetoothTask == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("BluetoothInput is nullptr"));
		return;
	}
	
	BluetoothTask->RequestGearChange(CurrentGear);
}

void UBikeGameInstance::SetCurrentGear(int NewGear)
{
	CurrentGear = NewGear;
	if (BluetoothTask == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("BluetoothInput is nullptr"));
		return;
	}
	BluetoothTask->RequestGearChange(CurrentGear);
}

int UBikeGameInstance::GetCurrentGear() const
{
	return CurrentGear;
}

int UBikeGameInstance::GetPreviousGear() const
{
	return PreviousGear;
}

int UBikeGameInstance::GetMaxGear() const
{
	return MaxGear;
}

int UBikeGameInstance::GetHeartRate() const
{
	return HeartRate;
}

void UBikeGameInstance::SetHeartRate(int NewHeartRate)
{
	HeartRate = NewHeartRate;
	HeartrateChangedSignal.Broadcast(NewHeartRate);
}

void UBikeGameInstance::BroadcastNewDevice(FString BluetoothDeviceId, EBluetoothConnectionDevice BluetoothConnectionDevice, FString BluetoothDeviceAddress)
{
	// I don't like the async being here, it should be where it's called from imo
	AsyncTask(ENamedThreads::GameThread, [this, BluetoothDeviceId, BluetoothConnectionDevice, BluetoothDeviceAddress]()
	{
		BluetoothDeviceSignal.Broadcast(BluetoothDeviceId, BluetoothConnectionDevice, BluetoothDeviceAddress);
	});
}

int32 UBikeGameInstance::GetControllerState() const
{
	return ControllerState;
}

void UBikeGameInstance::SetControllerState(int32 NewControllerState)
{
	ControllerState = NewControllerState;
}

bool UBikeGameInstance::IsInputPressed(EBluetoothInputs Input) const
{
	const int32 Mask = 1u << static_cast<uint8>(Input);

	return (ControllerState & Mask) != 0;
}

void UBikeGameInstance::BroadcastBluetoothDeviceStateChange(EBluetoothConnectionDevice Device, EBluetoothConnectionState State)
{
	BluetoothDeviceStateChangedSignal.Broadcast(Device, State);
}

void UBikeGameInstance::BroadcastBluetoothInput(EBluetoothInputEvent InputEvent, EBluetoothInputs Input)
{
	AsyncTask(ENamedThreads::GameThread, [this, InputEvent, Input]()
		{
			switch (InputEvent)
			{
			case EBluetoothInputEvent::PRESSED:
				BluetoothInputPressedSignal.Broadcast(Input);
				break;
			case EBluetoothInputEvent::HELD:
				BluetoothInputHeldSignal.Broadcast(Input);
				break;
			case EBluetoothInputEvent::RELEASED:
				BluetoothInputReleasedSignal.Broadcast(Input);
				break;
			default:
				break;
			}
			
		});
}

EBluetoothConnectionState UBikeGameInstance::GetFrameConnectionState() const
{
	return BluetoothTask->GetFrameConnectionState();
}

EBluetoothConnectionState UBikeGameInstance::GetTrainerConnectionState() const
{
	return BluetoothTask->GetTrainerConnectionState();
}

EBluetoothConnectionState UBikeGameInstance::GetHRConnectionState() const
{
	return BluetoothTask->GetHRConnectionState();
}

bool UBikeGameInstance::GetBluetoothConnectionsProcessed() const
{
	return BluetoothConnectionsProcessed;
}

void UBikeGameInstance::SetBluetoothConnectionsProcessed(bool Processed)
{
	BluetoothConnectionsProcessed = Processed;
}

EMenuTransition UBikeGameInstance::GetNextMenuTransition() const
{
	return NextMenuTransition;
}

void UBikeGameInstance::SetNextMenuTransition(EMenuTransition MenuToLoad)
{
	NextMenuTransition = MenuToLoad;
}

bool UBikeGameInstance::GetAllDevicesConnected() const
{
	return (BluetoothTask->GetFrameConnectionState() == EBluetoothConnectionState::CONNECTED && BluetoothTask->GetTrainerConnectionState() == EBluetoothConnectionState::CONNECTED && BluetoothTask->GetHRConnectionState() == EBluetoothConnectionState::CONNECTED);
}

FString UBikeGameInstance::GetConnectedFrameName() const
{
	return BluetoothTask->GetConnectedFrameName();
}

FString UBikeGameInstance::GetConnectedTrainerName() const
{
	return BluetoothTask->GetConnectedTrainerName();
}

FString UBikeGameInstance::GetConnectedHRMonitorName() const
{
	return BluetoothTask->GetConnectedHRMonitorName();
}

FString UBikeGameInstance::GetConnectedFrameAddress() const
{
	return BluetoothTask->GetConnectedFrameAddress();
}

FString UBikeGameInstance::GetConnectedTrainerAddress() const
{
	return BluetoothTask->GetConnectedTrainerAddress();
}

FString UBikeGameInstance::GetConnectedHRMonitorAddress() const
{
	return BluetoothTask->GetConnectedHRMonitorAddress();
}

float UBikeGameInstance::GetCurrentCadence() const
{
	return CurrentCadence;
}

void UBikeGameInstance::SetCurrentCadence(float Cadence)
{
	CurrentCadence = Cadence;

	// after setting current cadence, check if we are currently playing, if so then we want to use it to average the cadence!
	if (IsPlaying)
	{
		// Update maximum cadence if it's bigger
		if (Cadence > MaxCadence)
		{
			MaxCadence = Cadence;
		}

		// TODO: Account for boss sprint!
		TotalCadence += Cadence;
		PlayingCadenceCount++;
		AverageGameCadence = TotalCadence / PlayingCadenceCount;
	}
}

float UBikeGameInstance::GetAverageGameCadence() const
{
	return AverageGameCadence;
}

void UBikeGameInstance::ResetAverageGameCadence() 
{
	AverageGameCadence = 0.f;
	PlayingCadenceCount = 0;
	TotalCadence = 0.f;
}

float UBikeGameInstance::GetMaxCadence() const
{
	return MaxCadence;
}

void UBikeGameInstance::SetMaxCadence(float Cadence)
{
	MaxCadence = Cadence;
}

float UBikeGameInstance::GetCadencePercent() const
{
	if (AverageGameCadence <= 0)
		return 0.0f;

	return (MaxCadence / AverageGameCadence) * 100;
}

float UBikeGameInstance::CalculateMaxPower(float StageMaxPower) const
{
	constexpr float MaxPowerWeight = 0.4f;

	const float CadencePower = GetCadencePercent();
	const float AverageBTPower = AverageGameBluetoothPower;

	const float CalculatedMaxPower = StageMaxPower * MaxPowerWeight;

	UE_LOG(LogTemp, Log,
		TEXT("MAX POWER DEBUG | StageMaxPower: %f W | Weight: %f | Cadence Power: %f | Average BT Power: %f W | Calculated Max Power: %f W"),
		StageMaxPower,
		MaxPowerWeight,
		CadencePower,
		AverageBTPower,
		CalculatedMaxPower
	);

	return CalculatedMaxPower;
}

void UBikeGameInstance::ReconnectToDevice(EBluetoothConnectionDevice Device)
{
	// TODO: make sure this scans and finds if that device is still available!!!!!
	BluetoothTask->RequestDeviceReconnection(Device);
}

