#pragma once

#include "CoreMinimal.h"
#include "BikeBluetoothConnections.generated.h"

UENUM(BlueprintType)
enum class EBluetoothConnectionDevice : uint8
{
	FRAME UMETA(DisplayName = "Square Frame"),
	TRAINER UMETA(DisplayName = "Trainer"),
	HEARTRATE UMETA(DisplayName = "HeartRate Sensor")
};

UENUM(BlueprintType)
enum class EBluetoothConnectionState : uint8
{
	UNCONNECTED UMETA(DisplayName = "Unconnected"),
	DISCONNECTED UMETA(DisplayName = "Disconnected"),
	QUEUED UMETA(DisplayName = "Queued"),
	CONNECTED UMETA(DisplayName = "Connected"),
	CONNECTING UMETA(DisplayName = "Connecting"),
	FAIL UMETA(DisplayName = "Failed"),
};

UENUM(BlueprintType)
enum class EBluetoothInputs : uint8
{
	LFRONTSHIFT = 0 UMETA(DisplayName = "Left Front Shift"),
	LBACKSHIFT = 1 UMETA(DisplayName = "Left Back Shift"),
	//2
	//3
	//4
	//5
	//6
	//7
	LEFTA = 8 UMETA(DisplayName = "Left Arrow"),
	UPA = 9 UMETA(DisplayName = "Up Arrow"),
	RIGHTA = 10 UMETA(DisplayName = "Right Arrow"),
	DOWNA = 11 UMETA(DisplayName = "Down Arrow"),
	SQUARE = 12 UMETA(DisplayName = "Square Button"),
	CROSS = 13 UMETA(DisplayName = "Cross Button"),
	LBRAKE = 14 UMETA(DisplayName = "Left Brake"),
	LINSIDESHIFT = 15 UMETA(DisplayName = "Left Inside Shift"),
	RFRONTSHIFT = 16 UMETA(DisplayName = "Right Front Shift"),
	RBACKSHIFT = 17 UMETA(DisplayName = "Right Back Shift"),
	//18
	//19
	//20
	//21
	//22
	//23
	ABUT = 24 UMETA(DisplayName = "A Button"),
	YBUT = 25 UMETA(DisplayName = "Y Button"),
	ZBUT = 26 UMETA(DisplayName = "Z Button"),
	BBUT = 27 UMETA(DisplayName = "B Button"),
	TRIANGLE = 28 UMETA(DisplayName = "Triangle Button"),
	CIRCLE = 29 UMETA(DisplayName = "Circle Button"), 
	RBRAKE = 30 UMETA(DisplayName = "Right Brake"),
	RINSIDESHIFT = 31 UMETA(DisplayName = "Right Inside Shift")
};


UENUM(BlueprintType)
enum class EBluetoothInputEvent : uint8
{
	PRESSED UMETA(DisplayName = "Input Pressed"),
	HELD UMETA(DisplayName = "Input Held"),
	RELEASED UMETA(DisplayName = "Input Releasesd")
};

UENUM(BlueprintType)
enum class EMenuTransition : uint8
{
	BLUETOOTHCONNECTION UMETA(DisplayName = "Bluetooth connection page"),
	PEDALTOSTART UMETA(DisplayName = "Pedal to start page"),
	MAINMENU UMETA(DisplayName = "Main menu")
};

USTRUCT(BlueprintType)
struct FBluetoothDeviceDetailsStruct
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EBluetoothConnectionState ConnectionState = EBluetoothConnectionState::UNCONNECTED;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ID;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Address;
};

USTRUCT(BlueprintType)
struct FBluetoothConnectionRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Address;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EBluetoothConnectionDevice DeviceType;
};
