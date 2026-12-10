// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "BikePhysicalInput.h"
#include "BikeMobileInput.h"
#include "BikeProjectStatsStruct.h"



// Includes for bluetooth input
#include "BikeBluetoothInput.h"
#include "BikeBluetoothConnections.h"

#include "BikeGameInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FBluetoothDeviceScanned, FString, BluetoothDeviceID, EBluetoothConnectionDevice, BluetoothConnectionDevice, FString, DeviceAddress);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBluetoothInputPressed, EBluetoothInputs, Input);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBluetoothInputReleased, EBluetoothInputs, Input);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBluetoothInputHeld, EBluetoothInputs, Input);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBluetoothDeviceStateChanged, EBluetoothConnectionDevice, Device, EBluetoothConnectionState, State);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBluetoothPowerChanged, int, Power);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBluetoothHeartrateChanged, int, Heartrate);





UCLASS()
class BIKEPROJECT_API UBikeGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	UFUNCTION()
	virtual void Init() override;
	virtual void Shutdown() override;

	UFUNCTION()
	void SetPhysicalSpeed(float NewSpeed);
	UFUNCTION()
	void SetMobileSpeed(float NewSpeed);
	UFUNCTION(BlueprintCallable)
	float GetSpeed();
	UFUNCTION(BlueprintCallable)
	float GetPhysicalSpeed() const;
	UFUNCTION(BlueprintCallable)
	float GetMobileSpeed() const;

	UFUNCTION()
	void SetCircumference(float newCircumference);

	UFUNCTION(BlueprintCallable)
	FPlayerStats GetPlayerStats() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerStats(FPlayerStats Stats);

	// will compare current high score with the included parameter, and if the paramaeter score is higher will replace
	UFUNCTION(BlueprintCallable)
	void SetHighScore(int NewScore);

	UFUNCTION(BlueprintCallable)
	int GetHighScore() const;

	UFUNCTION(BlueprintCallable)
	void ResetHighScore();


	//UFUNCTION(BlueprintCallable) // replaced with subsystem
	//void SavePlayerStats();
	UFUNCTION(BlueprintCallable)
	void SetMaxPower(float newMaxPower);
	UFUNCTION(BlueprintCallable)
	float GetMaxPower() const;

	UFUNCTION(BlueprintCallable)
	void UpdateCurrency(int Amount);
	UFUNCTION(BlueprintCallable)
	int GetCurrency() const;
	UFUNCTION(BlueprintCallable)
	void UpdateCostumeIndex(int Index, int Value);
	UFUNCTION(BlueprintCallable)
	int GetCostumeValue(int Index) const;
	UFUNCTION(BlueprintCallable)
	int GetCostumeEquipped() const;

	UFUNCTION(BlueprintCallable)
	void IncDistTravelled(float Distance);
	UFUNCTION(BlueprintCallable)
	void IncBossChunks();
	UFUNCTION(BlueprintCallable)
	void IncMainGMCount();
	UFUNCTION(BlueprintCallable)
	void IncEndlessGMCount();
	UFUNCTION(BlueprintCallable)
	void IncStagesComplete();

	UFUNCTION(BlueprintCallable)
	bool GetTutorialState() const;

	UFUNCTION(BlueprintCallable)
	void StartPhysicalTask(bool LoadDevice);
	UFUNCTION(BlueprintCallable)
	void StopPhysicalTask();
	UFUNCTION(BlueprintCallable)
	void StartMobileTask();
	UFUNCTION(BlueprintCallable)
	void StopMobileTask();

	UFUNCTION(BlueprintCallable)
	int GetConnectedState() const;
	UFUNCTION()
	void SetSensorEnabled(bool NewValue);
	UFUNCTION(BlueprintCallable)
	bool GetSensorEnabled() const;
	UFUNCTION()
	void SetMobileEnabled(bool NewValue);
	UFUNCTION(BlueprintCallable)
	bool GetMobileEnabled() const;
	UFUNCTION(BlueprintCallable)
	void SetMobileState(int NewValue);
	UFUNCTION(BlueprintCallable)
	int GetMobileState() const;
	UFUNCTION(BlueprintCallable)
	void SetMobileMessage(int NewValue);
	UFUNCTION(BlueprintCallable)
	int GetMobileMessage() const;
	UFUNCTION(BlueprintCallable)
	void SetDeviceType(int NewValue);
	UFUNCTION(BlueprintCallable)
	int GetDeviceType() const;
	UFUNCTION()
	void SetDeviceAddress(FString NewValue);
	UFUNCTION(BlueprintCallable)
	FString GetDeviceAddress() const;


	// Setting in game

	UFUNCTION(BlueprintCallable)
	bool GetIsPlaying() const;

	UFUNCTION(BlueprintCallable)
	void SetIsPlaying(bool InGame);


	// Functions for starting and ending the bluetooth thread and related, will be called from within the SMconnections blueprint, I know I hate it too
	UFUNCTION(BlueprintCallable)
	void StartBluetoothTask();
	UFUNCTION(BlueprintCallable)
	void StopBluetoothTask();


	UFUNCTION(BlueprintCallable)
	void SetDesiredConnection(int connectionValue);
	UFUNCTION()
	int GetDesiredConnection() const;

	UFUNCTION(BlueprintCallable)
	float GetBluetoothPower() const;
	UFUNCTION(BlueprintCallable)
	void SetBluetoothPower(float BTPower);

	UFUNCTION(BlueprintCallable)
	float GetAverageBluetoothGamePower() const;


	UFUNCTION(BlueprintCallable)
	void MakeConnectionRequest(EBluetoothConnectionDevice DeviceToConnect, const FString& RequestedConnectionAddress);

	UFUNCTION(BlueprintCallable)
	void MakeScanStartStopRequest(bool bStartScan); // true to request a scan start, false to request a scan stop


	UFUNCTION(BlueprintCallable)
	void MakeGearChangeRequest(bool bGearUp); // true to request a gear up, false to request a gear down

	UFUNCTION(BlueprintCallable)
	void SetCurrentGear(int NewGear); // used for defaulting gear value


	UFUNCTION(BlueprintCallable)
	int GetCurrentGear() const;

	UFUNCTION(BlueprintCallable)
	int GetPreviousGear() const;

	UFUNCTION(BlueprintCallable)
	int GetMaxGear() const;

	// heartrate

	UFUNCTION(BlueprintCallable)
	int GetHeartRate() const;

	// don't see why this is needed in bp
	void SetHeartRate(int NewHeartRate);

	UFUNCTION(BlueprintCallable)
	void BroadcastNewDevice(FString BluetoothDeviceId, EBluetoothConnectionDevice BluetoothConnectionDevice, FString BluetoothDeviceAddress);

	UFUNCTION(BlueprintCallable)
	int32 GetControllerState() const;
	UFUNCTION(BlueprintCallable)
	void SetControllerState(int32 NewControllerState);

	UFUNCTION(BlueprintCallable)
	bool IsInputPressed(EBluetoothInputs Input) const;

	// device state
	void BroadcastBluetoothDeviceStateChange(EBluetoothConnectionDevice Device, EBluetoothConnectionState State);

	// signals

	UPROPERTY(BlueprintAssignable)
	FBluetoothDeviceScanned BluetoothDeviceSignal;	

	UPROPERTY(BlueprintAssignable)
	FBluetoothInputPressed BluetoothInputPressedSignal;

	UPROPERTY(BlueprintAssignable)
	FBluetoothInputReleased BluetoothInputReleasedSignal;

	UPROPERTY(BlueprintAssignable)
	FBluetoothInputHeld BluetoothInputHeldSignal;

	UPROPERTY(BlueprintAssignable)
	FBluetoothPowerChanged BluetoothPowerChangedSignal;

	UPROPERTY(BlueprintAssignable)
	FBluetoothHeartrateChanged HeartrateChangedSignal;

	UPROPERTY(BlueprintAssignable)
	FBluetoothDeviceStateChanged BluetoothDeviceStateChangedSignal;


	// input management

	UFUNCTION(BlueprintCallable)
	void BroadcastBluetoothInput(EBluetoothInputEvent InputEvent ,EBluetoothInputs input);

	UFUNCTION(BlueprintCallable)
	EBluetoothConnectionState GetFrameConnectionState() const;

	UFUNCTION(BlueprintCallable)
	EBluetoothConnectionState GetTrainerConnectionState() const;

	UFUNCTION(BlueprintCallable)
	EBluetoothConnectionState GetHRConnectionState() const;

	UFUNCTION(BlueprintCallable)
	bool GetBluetoothConnectionsProcessed() const; // returns true if bluetooth connections have been made, used for checking if we've already gone through the connections page

	UFUNCTION(BlueprintCallable)
	void SetBluetoothConnectionsProcessed(bool Processed); // set true after connections processed, this isn't saved to file as must be done every time game is played

	UFUNCTION(BlueprintCallable)
	EMenuTransition GetNextMenuTransition() const; // returns what menu page to load in transistion

	UFUNCTION(BlueprintCallable)
	void SetNextMenuTransition(EMenuTransition MenuToLoad); // set what menu page to load on next transition

	UFUNCTION(BlueprintCallable)
	bool GetAllDevicesConnected() const; // returns true if trainer, frame, and hr monitor have been connected

	UFUNCTION(BlueprintCallable)
	FString GetConnectedFrameName() const; // returns frame name if connected otherwise N/A

	UFUNCTION(BlueprintCallable)
	FString GetConnectedTrainerName() const; // returns trainer name if connected otherwise N/A

	UFUNCTION(BlueprintCallable)
	FString GetConnectedHRMonitorName() const; // returns hr monitor name if connected otherwise N/A

	UFUNCTION(BlueprintCallable)
	FString GetConnectedFrameAddress() const; // returns frame Address if connected otherwise N/A

	UFUNCTION(BlueprintCallable)
	FString GetConnectedTrainerAddress() const; // returns trainer Address if connected otherwise N/A

	UFUNCTION(BlueprintCallable)
	FString GetConnectedHRMonitorAddress() const; // returns hr monitor Address if connected otherwise N/A


	// Cadence Getters
	UFUNCTION(BlueprintCallable)
	float GetCurrentCadence() const;

	UFUNCTION(BlueprintCallable)
	void SetCurrentCadence(float Cadence);

	UFUNCTION(BlueprintCallable)
	float GetAverageGameCadence() const;

	UFUNCTION(BlueprintCallable)
	void ResetAverageGameCadence();

	UFUNCTION(BlueprintCallable)
	float GetMaxCadence() const;
	
	UFUNCTION(BlueprintCallable)
	void SetMaxCadence(float Cadence);

	UFUNCTION(BlueprintCallable)
	float GetCadencePercent() const; // find the percent difference between the average and max cadence


	UFUNCTION(BlueprintCallable)
	float CalculateMaxPower(float StageMaxPower) const;


	UFUNCTION(BlueprintCallable)
	void ReconnectToDevice(EBluetoothConnectionDevice Device); // will reconnect to the device passed in, assumes device is still available, will need to test with what happens when it's not
private:
	TArray<unsigned short> EventTimes;
	TArray<unsigned short> RevolutionCounts;
	UPROPERTY()
	float Circumference;

	BikePhysicalInput* PhysicalTask;
	BikeMobileInput* MobileTask;
	UPROPERTY(BlueprintGetter = GetPhysicalSpeed)
	float PhysicalSpeed;
	UPROPERTY(BlueprintGetter = GetDeviceType)
	int DeviceType;
	UPROPERTY(BlueprintGetter = GetMobileMessage)
	int MobileMessage;
	UPROPERTY(BlueprintGetter = GetMobileSpeed)
	float MobileSpeed;
	UPROPERTY(BlueprintGetter = GetDeviceAddress)
	FString DeviceAddress;

	UPROPERTY(BlueprintGetter = GetPlayerStats, BlueprintSetter = SetPlayerStats)
	FPlayerStats PlayerStats;
	UPROPERTY(BlueprintGetter = GetTutorialState)
	bool TutorialState;
	UPROPERTY(BlueprintGetter = GetSensorEnabled)
	bool SensorEnabled;
	UPROPERTY(BlueprintGetter = GetMobileEnabled)
	bool MobileEnabled;
	UPROPERTY(BlueprintSetter = SetMobileState, BlueprintGetter = GetMobileState)
	int MobileState;


	// Bluetooth task variables and things :p

	UPROPERTY(BlueprintSetter = SetIsPlaying, BlueprintGetter = GetIsPlaying)
	bool IsPlaying = false; // used for when literally playing or not, TODO: USE A GAMEMODE OR CONTROLLER CHECK INSTEAD 


	BikeBluetoothInput* BluetoothTask = nullptr;


	UPROPERTY(BlueprintSetter = SetDesiredConnection)
	int desiredConnection = -1;


	UPROPERTY(BlueprintSetter = SetBluetoothConnectionsProcessed, BlueprintGetter = GetBluetoothConnectionsProcessed)
	bool BluetoothConnectionsProcessed = false;


	UPROPERTY(BlueprintSetter = SetNextMenuTransition, BlueprintGetter = GetNextMenuTransition)
	EMenuTransition NextMenuTransition = EMenuTransition::BLUETOOTHCONNECTION; // defaults to bluetooth connection

	// power
	UPROPERTY(BlueprintGetter = GetBluetoothPower, BlueprintSetter = SetBluetoothPower)
	float BluetoothPower;
	float DefaultMaxPower = 100;

	// controller
	UPROPERTY(BlueprintGetter = GetControllerState, BlueprintSetter = SetControllerState)
	int32 ControllerState;

	// Gears
	UPROPERTY(BlueprintGetter = GetCurrentGear)
	int CurrentGear;
	UPROPERTY(BlueprintGetter = GetPreviousGear)
	int PreviousGear;

	UPROPERTY(BlueprintGetter = GetMaxGear)
	int MaxGear = 12;

	// heartrate
	UPROPERTY(BlueprintGetter = GetHeartRate)
	int HeartRate;

	// Cadence
	// current cadence is what we receive from device 
	UPROPERTY(BlueprintGetter = GetCurrentCadence, BlueprintSetter = SetCurrentCadence)
	float CurrentCadence;

	// average cadence is calculated during regular gameplay, i.e. not during the boss sprint
	UPROPERTY(BlueprintGetter = GetAverageGameCadence)
	float AverageGameCadence;

	// max cadence is taken at any time, realistically it will always be during the boss sprint but no harm in just taking at any time
	// TODO: ask Gordon about this
	UPROPERTY(BlueprintGetter = GetMaxCadence, BlueprintSetter = SetMaxCadence)
	float MaxCadence;

	double TotalCadence = 0.0;
	int32 PlayingCadenceCount = 0;

	// average power is calculated during regular gameplay, i.e. not during the boss sprint
	UPROPERTY(BlueprintGetter = GetAverageBluetoothGamePower)
	float AverageGameBluetoothPower;
	double TotalBluetoothPower = 0.0;
	int32 BluetoothPowerCount = 0;
};
