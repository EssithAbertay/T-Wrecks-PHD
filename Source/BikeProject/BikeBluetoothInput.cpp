// Fill out your copyright notice in the Description page of Project Settings.


#include "BikeBluetoothInput.h"

#include "Misc/Paths.h" 

#include "Engine/Engine.h" 

#include "BikeGameInstance.h"
#include "BikeLoginInstanceSubsystem.h"

#include <string>

BikeBluetoothInput::BikeBluetoothInput(UBikeGameInstance* BikeInstanceRef)
{
    GameInstanceRef = BikeInstanceRef;
	LoginSubsystemRef = BikeInstanceRef->GetSubsystem<UBikeLoginInstanceSubsystem>();
	bRunThread = true;
    UE_LOG(LogTemp, Warning, TEXT("Constructor of bluetooth task thread"));
    RunnableThread = FRunnableThread::Create(this, TEXT("Bluetooth Task"), 0, TPri_BelowNormal);
}

BikeBluetoothInput::~BikeBluetoothInput()
{
    UE_LOG(LogTemp, Warning, TEXT("Deconstructor of bluetooth task thread"));

	//if (peripheral.is_connected())
	//{
	//	peripheral.disconnect();
	//	UE_LOG(LogTemp, Warning, TEXT("BLE device disconnected"));
	//}

	Stop();


	if (RunnableThread != nullptr)
	{
		RunnableThread->WaitForCompletion();

		delete RunnableThread;
		RunnableThread = nullptr;
	}
}

void BikeBluetoothInput::ReceivePowerNotification(SimpleBLE::ByteArray payload)
{
	FString HexData;
	int16 Power;
	int16 Speed;

	for (uint8 Byte : payload) // process the data we have recieved
	{
		HexData += FString::Printf(TEXT("%02X"), Byte);
	}
	

	if (FTMSPresent) // if ftms is present the bits we scan are different to when using PMS
	{
		if (payload.size() < 2) // if the data doesn't contain the flags for whatever reason
		{
			return;
		}

		uint16_t flags = uint16(payload[0]) | (uint16(payload[1]) << 8);
			
		//UE_LOG(LogTemp, Warning, TEXT("FTMS Data: %s"), *HexData);
		//UE_LOG(LogTemp, Warning, TEXT("Flags: %u"), flags);

		//UE_LOG(LogTemp, Warning, TEXT("Bit 0 More Data/Instant Speed (not present if 1): %d"), (flags >> 0) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 1 Average Speed : %d"), (flags >> 1) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 2 Instantaneous Cadence (not present if 1): %d"), (flags >> 2) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 3 Average Cadence: %d"), (flags >> 3) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 4 Total Distance: %d"), (flags >> 4) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 5 Resistance Level: %d"), (flags >> 5) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 6 Instantaneous Power: %d"), (flags >> 6) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 7 Average Power: %d"), (flags >> 7) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 8 Expended Energy: %d"), (flags >> 8) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 9 Heart Rate: %d"), (flags >> 9) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 10 Metabolic Equivalent: %d"), (flags >> 10) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 11 Elapsed Time: %d"), (flags >> 11) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 12 Remaining Time: %d"), (flags >> 12) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 13 Reserved for Future Use: %d"), (flags >> 13) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 14 Reserved for Future Use: %d"), (flags >> 14) & 1);
		//UE_LOG(LogTemp, Warning, TEXT("Bit 15 Reserved for Future Use: %d"), (flags >> 15) & 1);

		//UE_LOG(LogTemp, Warning, TEXT("FlagsHex: 0x%04X"), flags);
		if (!(flags & (1 << 6))){
			return; // bit 6 of flags indicates whether power is present
		}

		size_t offset = 2; // skips the first 2 bytes as these are our flags

		// for any thing that is present, we need to add to the offset so that we read the correct data from FTMS

		if (!(flags & (1 << 0))){
			Speed = static_cast<int16>((uint16(payload[offset]) | (uint16(payload[offset + 1]) << 8)));
			offset += 2; // Speed
		}

		if (flags & (1 << 1)) {
			offset += 2;    // Average speed
		}

		if (flags & (1 << 2)){	
			//Cadence = static_cast<int16>((uint16(payload[offset] | (uint16(payload[offset + 1]) << 8))));
			offset += 2;    // Instant Cadence
		}

		if (flags & (1 << 3)) { 
			offset += 2;  // Average cadence
		}   

		if (flags & (1 << 4)) {
			offset += 3;    // Total distance
		}

		if (flags & (1 << 5)) {
			offset += 2;    // Resistance
		}

		if (offset + 2 > payload.size())
			return;

		if (flags & (1 << 6)) {		
			Power = static_cast<int16>((uint16(payload[offset]) | (uint16(payload[offset + 1]) << 8)));
			offset += 2;    // Instantaneous Power
		}

		//UE_LOG(LogTemp, Warning, TEXT("POWER: %d"), Power);
		//UE_LOG(LogTemp, Warning, TEXT("SPEED: %d km/h"), Speed/100);

		// Shouldn't be hard to read speed here as well if you want to!
	}
	else // read power from PMS
	{
		uint16 Flags = uint16(payload[0]) | (uint16(payload[1]) << 8);
		FString flagData = FString::Printf(TEXT("%04X"), Flags); // should really invesitgate these further but not required

		Power = static_cast<int16>(uint16(payload[2]) | (uint16(payload[3]) << 8)); // these are always the power flags

	}


	//UE_LOG(LogTemp, Warning, TEXT("%d watts"), Power);


	AsyncTask(ENamedThreads::GameThread, [this, Power]()
	{
		GameInstanceRef->SetBluetoothPower(Power);
	});
}

void BikeBluetoothInput::ReceieveCadenceNotification(SimpleBLE::ByteArray payload)
{
	FString HexData;

	for (uint8 Byte : payload) // process the data we have recieved
	{
		HexData += FString::Printf(TEXT("%02X"), Byte);
	}

	UE_LOG(LogTemp, Warning, TEXT("CADENCE Data: %s"), *HexData);

	if (payload.size() < 1) // didn't get the data so just return!
		return;

	uint8 flags = payload[0]; // the first byte of data here is the flags, tells us if wheel data and crank data is present, we're mainly interested in the crank data

	int offset = 1; // skip the flags

	// Wheel data present, bit 0
	if (flags & (1 << 0))
	{
		//uint32 wheelRevs =payload[offset] |(payload[offset + 1] << 8) |(payload[offset + 2] << 16) |(payload[offset + 3] << 24);
		//offset += 4;
		//uint16 wheelTime =payload[offset] |(payload[offset + 1] << 8);
		//offset += 2;

		offset += 6;
	}

	// Crank data present, bit 1
	if (flags & (1 << 1))
	{
		// get data from payload
		uint16 CrankRevolutions = payload[offset] | (payload[offset + 1] << 8);
		offset += 2;
		uint16 CrankTime = payload[offset] | (payload[offset + 1] << 8);

		// TODO: SEND TO INSTANCE AND STORE THE DATA IN H REATHER THAN REDFINING EVERY CALL (NOT EXPENSIVE BUT NOT CHEAP)

		// calculate cadence
		uint16 CrankRevoultionsSinceLast = 0;
		uint16 CrankTimeSinceLast = 0;
		float Cadence = 0.0f;

		if (PreviousCSCDataPresent)
		{
			CrankRevoultionsSinceLast = CrankRevolutions - PreviousCrankRevolutions;
			CrankTimeSinceLast = CrankTime - PreviousCrankTime;

			if (CrankTimeSinceLast > 0)
			{
				Cadence = (static_cast<float>(CrankRevoultionsSinceLast) * 60.0f * 1024.0f) / static_cast<float>(CrankTimeSinceLast);		
			}
		}
		else
		{
			PreviousCSCDataPresent = true;
			UE_LOG(LogTemp, Warning, TEXT("Initialising Cadence"));
		}
		UE_LOG(LogTemp, Warning, TEXT("Crank Revs: %d, Crank Time: %d, Cadence: %f rpm"), CrankRevolutions, CrankTime, Cadence);

		PreviousCrankRevolutions = CrankRevolutions;
		PreviousCrankTime = CrankTime;
	

		AsyncTask(ENamedThreads::GameThread, [this, Cadence]()
		{
			GameInstanceRef->SetCurrentCadence(Cadence);
		});
	}
}

void BikeBluetoothInput::ReceiveControllerNotification(SimpleBLE::ByteArray payload)
{	
	PreviousControllerData = ControllerData;

	ControllerData =
		(static_cast<uint32>(payload[3]) << 24) |
		(static_cast<uint32>(payload[4]) << 16) |
		(static_cast<uint32>(payload[5]) << 8) |
		(static_cast<uint32>(payload[6]));

	// processing the data, if it was
	// Check all 32 bits, when checking we 

	for (int32 Bit = 0; Bit < 32; Bit++)
	{
		uint32 Mask = (1u << Bit);

		bool pressed = (ControllerData & Mask) != 0;
		bool wasPressed = (PreviousControllerData & Mask) != 0;

		if (!wasPressed && pressed ) // pressed this tick
		{
			// send pressed signal
			//UE_LOG(LogTemp, Warning, TEXT("Input %d ACTIVE"), Bit);

			AsyncTask(ENamedThreads::GameThread, [this, Bit]()
			{
				GameInstanceRef->BroadcastBluetoothInput(EBluetoothInputEvent::PRESSED, EBluetoothInputs(Bit));		
			});
		}
		else if (wasPressed && pressed) // held this tick
		{
			// send held signal
			AsyncTask(ENamedThreads::GameThread, [this, Bit]()
			{
				GameInstanceRef->BroadcastBluetoothInput(EBluetoothInputEvent::HELD, EBluetoothInputs(Bit));
			});

		}
		else if (wasPressed && !pressed) // let go this tick
		{
			// send released signal
			AsyncTask(ENamedThreads::GameThread, [this, Bit]()
			{
				GameInstanceRef->BroadcastBluetoothInput(EBluetoothInputEvent::RELEASED, EBluetoothInputs(Bit));
			});
		}
		else // not pressed at all
		{
			// don't do anything, will be handled in let go this tick
		}
	}

	uint32 NewControllerData = ControllerData;
	// tell it on game thread for safety
	AsyncTask(ENamedThreads::GameThread, [this, NewControllerData]()
	{
		GameInstanceRef->SetControllerState(NewControllerData);
	});
}

void BikeBluetoothInput::ReceieveHeartRateNotification(SimpleBLE::ByteArray payload)
{
	if (payload.size() < 2)
		return;

	int HeartRate = payload[1];
	
	AsyncTask(ENamedThreads::GameThread, [this, HeartRate]()
	{
			GameInstanceRef->SetHeartRate(HeartRate);
	});

	//FString RawData;

	//for (uint8 Byte : payload)
	//{
	//	RawData += FString::Printf(TEXT("%02X "), static_cast<uint8>(Byte));
	//}

	//UE_LOG(LogTemp, Warning, TEXT("HR Raw Data: %s"), *RawData);
}

bool BikeBluetoothInput::ConnectToPeripheral(SimpleBLE::Peripheral* PeripheralToConnect, const FString& PeripheralAddress)
{
	auto It = ClassifiedPeripherals.find(TCHAR_TO_UTF8(*PeripheralAddress));

	if (It != ClassifiedPeripherals.end())
	{
		*PeripheralToConnect = It->second;
	}

	FString DeviceID = UTF8_TO_TCHAR(PeripheralToConnect->identifier().c_str());

	UE_LOG(LogTemp, Warning, TEXT("Connecting to peripheral: %s"), *DeviceID);

	// handle timeouts
	try
	{
		PeripheralToConnect->connect();
		UE_LOG(LogTemp, Warning, TEXT("Connected!"));

	}
	catch (const std::exception& e)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to connect to peripheral! Exception: %s"),UTF8_TO_TCHAR(e.what()));	
		
		return false;
	}

	for (SimpleBLE::Service& service : PeripheralToConnect->services())
		{
			for (auto& characteristic : service.characteristics())
			{
				const bool bCanRead = characteristic.can_read();
				const bool bCanNotify = characteristic.can_notify();
				const bool bCanIndicate = characteristic.can_indicate();
				const bool bCanWriteCommand = characteristic.can_write_command();
				const bool bCanWriteRequest = characteristic.can_write_request();

				const FString ServiceUUID =
					UTF8_TO_TCHAR(service.uuid().c_str());
		
				const FString CharacteristicUUID =
					UTF8_TO_TCHAR(characteristic.uuid().c_str());
		
				UE_LOG(
					LogTemp,
					Warning,
					TEXT("Service: %s | Characteristic: %s | Read: %s | Notify: %s | Indicate: %s | Write Command: %s | Write Request: %s"),
					*ServiceUUID,
					*CharacteristicUUID,
					bCanRead ? TEXT("Yes") : TEXT("No"),
					bCanNotify ? TEXT("Yes") : TEXT("No"),
					bCanIndicate ? TEXT("Yes") : TEXT("No"),
					bCanWriteCommand ? TEXT("Yes") : TEXT("No"),
					bCanWriteRequest ? TEXT("Yes") : TEXT("No")
				);
			}
	}

	return true;
}

EBluetoothConnectionState BikeBluetoothInput::GetFrameConnectionState() const
{
	return FrameDetails.ConnectionState;
}

EBluetoothConnectionState BikeBluetoothInput::GetTrainerConnectionState() const
{
	return TrainerDetails.ConnectionState;
}

EBluetoothConnectionState BikeBluetoothInput::GetHRConnectionState() const
{
	return HRDetails.ConnectionState;
}

// These functions all return some actual data about a connected peripheral, as such we need to be more careful with them, making sure nothing is currently connecting is important for this. ALSO THIS SUCKS JUST SAVE THIS DATA SEPERATLY SO YOU DON'T HAVE TO CALL EVERY TIME GOD ALEXANDER YOU IDIOT

FString BikeBluetoothInput::GetConnectedFrameName() const
{
	return FrameDetails.ID;
}

FString BikeBluetoothInput::GetConnectedTrainerName() const
{
	return TrainerDetails.ID;
}

FString BikeBluetoothInput::GetConnectedHRMonitorName() const
{
	return HRDetails.ID;
}

FString BikeBluetoothInput::GetConnectedFrameAddress() const
{
	return FrameDetails.Address;
}

FString BikeBluetoothInput::GetConnectedTrainerAddress() const
{
	return TrainerDetails.Address;
}

FString BikeBluetoothInput::GetConnectedHRMonitorAddress() const
{
	return HRDetails.Address;
}

void BikeBluetoothInput::RequestConnection(const FString& p_RequestedConnectionAddress, EBluetoothConnectionDevice p_RequestedDevice)
{
	 FBluetoothConnectionRequest Request;
	 Request.Address = p_RequestedConnectionAddress;
	 Request.DeviceType = p_RequestedDevice;

	//device specific stuff, check if it's a valid connection then set the connection state
	if (!CheckDeviceConnectingOrDuplicate(p_RequestedDevice, p_RequestedConnectionAddress))
	{
		UpdateDeviceState(p_RequestedDevice, EBluetoothConnectionState::QUEUED);

		// Added request to queue
		ConnectionRequestQueue.Enqueue(Request);
		UE_LOG(LogTemp, Warning, TEXT("Request recieved and added to queue"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to enqueue this device"));
	}
}

// i wonder if these two functions could be the same quite easily
void BikeBluetoothInput::HandleNotificationSetup(SimpleBLE::Peripheral* PeripheralToConnect, const std::string& RequestedConnectionServiceUUID, const std::string& RequestedConnectionCharacteristicUUID, std::function<void(SimpleBLE::ByteArray)> Callback)
{
	PeripheralToConnect->notify(RequestedConnectionServiceUUID, RequestedConnectionCharacteristicUUID, [Callback](SimpleBLE::ByteArray payload) {Callback(payload);});
}

void BikeBluetoothInput::RequestScanStart()
{
	RequestedScanStart = true;
}

void BikeBluetoothInput::RequestScanStop()
{
	RequestedScanStop = true;
}

void BikeBluetoothInput::RequestGearChange(int NewGear)
{
	NewResistance = (MaximumResistnace / GameInstanceRef->GetMaxGear()) * NewGear;
	
	if (NewResistance != 0)
	{
		int IncrementFix = NewResistance % ResistanceIncrement;
		NewResistance -= IncrementFix;
	}
		
	RequestedGearChange = true;
}

void BikeBluetoothInput::HandleFTMSSetup()
{
	// FTMS setup, we want to read the resistance max, increment, and current, and set up how it can be changed!

	// we rewrite the FTMS UUID so much that it should really be stored as a variable 

	// THESE ARE RESISTANCE UUIDS
	std::string ServiceUUID ="00001826-0000-1000-8000-00805f9b34fb";
	std::string CharacteristicUUID ="00002ad6-0000-1000-8000-00805f9b34fb";


	SimpleBLE::ByteArray Data = ConnectedTrainer.read(ServiceUUID, CharacteristicUUID);

	if (Data.size() < 3)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to read FTMS resistance range"));
		return;
	}

	for (int32 i = 0; i < Data.size(); i++)
	{
		UE_LOG(LogTemp, Warning, TEXT("Byte %d: 0x%02X"),
			i, static_cast<uint8>(Data[i]));
	}

	MinimumResistance =
		static_cast<uint16>(static_cast<uint8>(Data[0])) |
		(static_cast<uint16>(static_cast<uint8>(Data[1])) << 8);

	MaximumResistnace =
		static_cast<uint16>(static_cast<uint8>(Data[2])) |
		(static_cast<uint16>(static_cast<uint8>(Data[3])) << 8);

	ResistanceIncrement =
		static_cast<uint16>(static_cast<uint8>(Data[4])) |
		(static_cast<uint16>(static_cast<uint8>(Data[5])) << 8);

	UE_LOG(LogTemp, Warning,
		TEXT("FTMS Resistance - Min: %d | Max: %d | Increment: %d"),
		static_cast<int32>(MinimumResistance),
		static_cast<int32>(MaximumResistnace),
		static_cast<int32>(ResistanceIncrement)
	);


	ConnectedTrainer.indicate(
		FTMSControlPointServiceUUID,
		FTMSControlPointCharacteristicUUID,
		[](SimpleBLE::ByteArray Data)
		{
			// add confimrations for different recieved codes

			UE_LOG(LogTemp, Warning, TEXT("FTMS indication received"));

			for (int i = 0; i < Data.size(); i++)
			{
				UE_LOG(LogTemp, Warning, TEXT("Byte %d: %02X"),
					i, static_cast<uint8>(Data[i]));
			}
		}
	);

	// Request control of the fitness machine
	SimpleBLE::ByteArray RequestControlData = { 0x00 };

	ConnectedTrainer.write_request(
		FTMSControlPointServiceUUID,
		FTMSControlPointCharacteristicUUID,
		RequestControlData
	);
}

void BikeBluetoothInput::ChangeGear()
{
	if (!ConnectedTrainer.initialized() || !ConnectedTrainer.is_connected())
	{
		return;
	}

	int16 TargetResistance = NewResistance;

	UE_LOG(LogTemp, Warning, TEXT("Setting Target Resistance: %d"), static_cast<int32>(TargetResistance));

	SimpleBLE::ByteArray Data =
	{
		0x04,
		static_cast<uint8>(TargetResistance & 0xFF),
		static_cast<uint8>((TargetResistance >> 8) & 0xFF)
	};

	ConnectedTrainer.write_request(FTMSControlPointServiceUUID,FTMSControlPointCharacteristicUUID,Data);
}

bool BikeBluetoothInput::CheckAnyDeviceConnecting()
{
	if (TrainerDetails.ConnectionState == EBluetoothConnectionState::CONNECTING || FrameDetails.ConnectionState == EBluetoothConnectionState::CONNECTING || HRDetails.ConnectionState == EBluetoothConnectionState::CONNECTING)
	{
		return true;
	}

	return false;
}

void BikeBluetoothInput::UpdateDeviceState(EBluetoothConnectionDevice DeviceType, EBluetoothConnectionState ConnectionState)
{
	switch (DeviceType)
	{
	case EBluetoothConnectionDevice::FRAME:
		FrameDetails.ConnectionState = ConnectionState;
		break;
	case EBluetoothConnectionDevice::TRAINER:
		TrainerDetails.ConnectionState = ConnectionState;
		break;
	case EBluetoothConnectionDevice::HEARTRATE:
		HRDetails.ConnectionState = ConnectionState;
		break;
	default:
		break;
	}

	// tell game instance to broadcast the state change, do it on game thread for safety
	AsyncTask(ENamedThreads::GameThread, [this, DeviceType, ConnectionState]()
	{
		GameInstanceRef->BroadcastBluetoothDeviceStateChange(DeviceType, ConnectionState);
	});
}

bool BikeBluetoothInput::CheckDeviceConnectingOrDuplicate(EBluetoothConnectionDevice DeviceType, FString DeviceAddress)
{
	bool ConnectingOrDuplicate = false;

	switch (DeviceType)
	{
	case EBluetoothConnectionDevice::FRAME:
		ConnectingOrDuplicate = FrameDetails.ConnectionState == EBluetoothConnectionState::CONNECTING || (ConnectedFrame.initialized() && ConnectedFrame.is_connected() && FrameDetails.Address == DeviceAddress);
		break;
	case EBluetoothConnectionDevice::TRAINER:
		ConnectingOrDuplicate = TrainerDetails.ConnectionState == EBluetoothConnectionState::CONNECTING || (ConnectedTrainer.initialized() && ConnectedTrainer.is_connected() && TrainerDetails.Address == DeviceAddress);
		break;
	case EBluetoothConnectionDevice::HEARTRATE:
		ConnectingOrDuplicate = HRDetails.ConnectionState == EBluetoothConnectionState::CONNECTING || (ConnectedHRMonitor.initialized() && ConnectedHRMonitor.is_connected() && HRDetails.Address == DeviceAddress);
		break;
	default:
		break;
	}

	return ConnectingOrDuplicate;
}

bool BikeBluetoothInput::ClassifyPeripheral(SimpleBLE::Peripheral& Peripheral, EBluetoothConnectionDevice& OutDeviceType)
{
	for (SimpleBLE::Service& service : Peripheral.services())
	{
		// get the UUID of each service
		FString UUID = UTF8_TO_TCHAR(service.uuid().c_str());

		// for the trainer we look for FTMS or PMS, PMS is a fallback though so would rather avoid, for the Frame/Controller we look for the custom controller service, and for the heartrate monitor we look for the heartrate service

		if (UUID.Equals(PMSServiceUUID.c_str()) || UUID.Equals(FTMSServiceUUID.c_str()))
		{
			UE_LOG(LogTemp, Warning, TEXT("Classified as Trainer!"));
			OutDeviceType = EBluetoothConnectionDevice::TRAINER;
			return true;
		}
		else if (UUID.Equals(ControllerServiceUUID.c_str()))
		{
			UE_LOG(LogTemp, Warning, TEXT("Classified as Controller/Frame!"));
			OutDeviceType = EBluetoothConnectionDevice::FRAME;
			return true;
		}
		else if (UUID.Equals(HeartRateServiceUUID.c_str()))
		{
			UE_LOG(LogTemp, Warning, TEXT("Classified as HR Monitor!"));
			OutDeviceType = EBluetoothConnectionDevice::HEARTRATE;
			return true;
		}
	}
	return false;
}

bool BikeBluetoothInput::CheckReconnect(FString DeviceAddress, EBluetoothConnectionDevice& OutDeviceType)
{
	// check reconnection is actually enabled
	if (!LoginSubsystemRef->GetDeviceReconnection().AutoReconnectEnabled)
	{
		return false;
	}

	// this is probs really inefficient but whatever
	if (LoginSubsystemRef->GetDeviceReconnection().FrameAddress == DeviceAddress)
	{
		OutDeviceType = EBluetoothConnectionDevice::FRAME;
		return true;
	}
	else if (LoginSubsystemRef->GetDeviceReconnection().TrainerAddress == DeviceAddress)
	{
		OutDeviceType = EBluetoothConnectionDevice::TRAINER;
		return true;
	}
	if (LoginSubsystemRef->GetDeviceReconnection().HRMonitorAddress == DeviceAddress)
	{
		OutDeviceType = EBluetoothConnectionDevice::HEARTRATE;
		return true;
	}

	return false;
}

void BikeBluetoothInput::HandleDeviceDisconnection(EBluetoothConnectionDevice DeviceType)
{
	UpdateDeviceState(DeviceType, EBluetoothConnectionState::DISCONNECTED); 

	// TODO: just handle reconnection here? the error won't happen in game so idk
}

void BikeBluetoothInput::RequestDeviceReconnection(EBluetoothConnectionDevice DeviceType)
{
	RequestScanStart();
	RequestedReconnection = true;
	RequestedReconnectionDeviceType = DeviceType;

	switch (DeviceType)
	{
	case EBluetoothConnectionDevice::FRAME:
		RequestedReconnectionDeviceAddress = FrameDetails.Address;
		break;
	case EBluetoothConnectionDevice::TRAINER:
		RequestedReconnectionDeviceAddress = TrainerDetails.Address;
		break;
	case EBluetoothConnectionDevice::HEARTRATE:
		RequestedReconnectionDeviceAddress = HRDetails.Address;
		break;
	default:
		break;
	}
}

void BikeBluetoothInput::HandleExistingConnection(SimpleBLE::Peripheral* Peripheral, EBluetoothConnectionDevice DeviceType)
{
	if (Peripheral->initialized() && Peripheral->is_connected())
	{
		Peripheral->disconnect();
		UpdateDeviceState(DeviceType, EBluetoothConnectionState::DISCONNECTED);
	}

	return;
}

bool BikeBluetoothInput::Init()
{
	UE_LOG(LogTemp, Warning, TEXT("INIT of bluetooth task thread"));

	if (!SimpleBLE::Adapter::bluetooth_enabled()) {
		UE_LOG(LogTemp, Warning, TEXT("Bluetooth disabled"));
		UE_LOG(LogTemp, Warning, TEXT("Returning false in init, exiting thread"));
		return false;
	}

	UE_LOG(LogTemp, Warning, TEXT("Bluetooth enabled, REALLY LONG BIT OF TEXT ON THE END TO MAKE IT EASIER TO SEE IN THE LOG"));

	auto adapters = SimpleBLE::Adapter::get_adapters();
	if (adapters.empty()) {
		UE_LOG(LogTemp, Warning, TEXT("No Bluetooth adapters found."));
		UE_LOG(LogTemp, Warning, TEXT("Bluetooth disabled"));
		return false;
	}

	Adapter = adapters[0];
	UE_LOG(LogTemp, Warning, TEXT("Using adapter: OUTPUT INFO HERE"));

	Adapter.set_callback_on_scan_start([]() { UE_LOG(LogTemp, Warning, TEXT("Scan started.")); });
	Adapter.set_callback_on_scan_stop([]() { UE_LOG(LogTemp, Warning, TEXT("Scan stopped.")); });
	
	Adapter.set_callback_on_scan_found([&](SimpleBLE::Peripheral Peripheral) 
	{
		std::string id = Peripheral.identifier();
		std::string address = Peripheral.address();

		FString DeviceID = UTF8_TO_TCHAR(id.c_str());
		FString DeviceAddress = UTF8_TO_TCHAR(address.c_str());

		EBluetoothConnectionDevice DeviceType;

		if (RequestedReconnection)
		{
			if (ClassifyPeripheral(Peripheral, DeviceType))
			{
				if (DeviceType == RequestedReconnectionDeviceType && DeviceAddress == RequestedReconnectionDeviceAddress)
				{
					RequestConnection(DeviceAddress, DeviceType);
					RequestedReconnection = false;
					RequestScanStop();
				}
			}
		}
		else
		{
			
			// this will cause an issue if we recieve a device before one has connected
			// Check if this device was on the reconnection list, if so set up autoconnection
			if (CheckReconnect(DeviceAddress, DeviceType))
			{
				// TODO SKIP THIS ADDITION TO THE MAP, IT FEELS REALLY UGLY AND IS VERY MUCH BAND AID, only reason it works is because otherwise the connectperipheral function will fail on search
				ClassifiedPeripherals.insert(std::make_pair(Peripheral.address(), Peripheral));

				// add this device to the device connection lists
				AsyncTask(ENamedThreads::GameThread, [this, DeviceID, DeviceType, DeviceAddress]()
				{
					GameInstanceRef->BroadcastNewDevice(DeviceID, DeviceType, DeviceAddress);
				});

				RequestConnection(DeviceAddress, DeviceType);
			}
			else
			{
				if (Peripheral.is_connectable() && DeviceID != "") // if connectable and has an actual name, all our intended devices have IDs so can filter out others for sake of ease of use
				{
					//UE_LOG(
					//	LogTemp,
					//	Warning,
					//	TEXT("SCAN FOUND Callback! Device: %s"),
					//	*DeviceID
					//);

					// check if we can classify this peripheral, if we can then do so, otherwise add it to the list to attempt to reclassify later
					if (ClassifyPeripheral(Peripheral, DeviceType))
					{
						ClassifiedPeripherals.insert(std::make_pair(Peripheral.address(), Peripheral));

						// since the device was classified we can send it to the relevant device section
						AsyncTask(ENamedThreads::GameThread, [this, DeviceID, DeviceType, DeviceAddress]()
							{
								GameInstanceRef->BroadcastNewDevice(DeviceID, DeviceType, DeviceAddress);
							});
					}
					else
					{
						PendingPeripherals.insert(std::make_pair(Peripheral.address().c_str(), Peripheral));
					}
				}
			}
		}
	});
	Adapter.set_callback_on_scan_updated([&](SimpleBLE::Peripheral Peripheral)
	{
		std::string id = Peripheral.identifier();
		std::string address = Peripheral.address();

		FString DeviceID = UTF8_TO_TCHAR(id.c_str());
		FString DeviceAddress = UTF8_TO_TCHAR(address.c_str());

		EBluetoothConnectionDevice DeviceType;

		if (RequestedReconnection)
		{
			if (ClassifyPeripheral(Peripheral, DeviceType))
			{
				if (DeviceType == RequestedReconnectionDeviceType && DeviceAddress == RequestedReconnectionDeviceAddress)
				{
					RequestConnection(DeviceAddress, DeviceType);
					RequestedReconnection = false;
					RequestScanStop();
				}
			}
		}
		else
		{
			auto PendingIt = PendingPeripherals.find(Peripheral.address());
			if (PendingIt != PendingPeripherals.end()) // if this device is in the pending list, then we can check it again
			{
				//UE_LOG(
				//	LogTemp,
				//	Warning,
				//	TEXT("Updated Callback! Device: %s"),
				//	*DeviceID
				//);

			
				// attempt to reclassify the peripheral
				if (ClassifyPeripheral(Peripheral, DeviceType))
				{
					// if the peripheral could now be found, move it to the classified peripheral map and remove from pending
					ClassifiedPeripherals.emplace(PendingIt->first, std::move(PendingIt->second));
					PendingPeripherals.erase(PendingIt);

					// now that it's been classified add the peripheral to the relevant device list
					AsyncTask(ENamedThreads::GameThread, [this, DeviceID, DeviceType, DeviceAddress]()
					{
						GameInstanceRef->BroadcastNewDevice(DeviceID, DeviceType, DeviceAddress);
					});
				}
			}
		}
	});


    return true;
}

uint32 BikeBluetoothInput::Run()
{
     UE_LOG(LogTemp, Warning, TEXT("RUN of bluetooth task thread"));

	 //scan for devices
	 while (bRunThread)
	 {
		 if (RequestedScanStart)
		 {
			 RequestedScanStart = false;

			 if (!Adapter.scan_is_active()) // start a scan if one isn't active
			 {
				 Adapter.scan_start(); 
			 }
		 }

		 if (RequestedScanStop)
		 {
			 RequestedScanStop = false;

			 if (Adapter.scan_is_active()) // stop a scan if one is active
			 {
				 Adapter.scan_stop();
			 }
		 }

		 // for each item in the queue begin connection
		 FBluetoothConnectionRequest RequestedConnection;
		 while (ConnectionRequestQueue.Dequeue(RequestedConnection))
		 { 
			 if (IsInGameThread())
			 {
				 UE_LOG(LogTemp, Warning, TEXT("Running on Game Thread"));
			 }
			 else
			 {
				 UE_LOG(LogTemp, Warning, TEXT("Running on another thread"));
			 }


			SimpleBLE::Peripheral* PeripheralToConnect = nullptr;
			std::string ServiceUUID;
			std::string CharacteristicUUID;
			std::function<void(SimpleBLE::ByteArray)> Callback;

		
			UpdateDeviceState(RequestedConnection.DeviceType, EBluetoothConnectionState::CONNECTING);

			switch (RequestedConnection.DeviceType)
			{
			case EBluetoothConnectionDevice::FRAME:
				UE_LOG(LogTemp, Warning, TEXT("Queue Connection Requested to Frame!"));

				PeripheralToConnect = &ConnectedFrame;
				ServiceUUID = ControllerServiceUUID;
				CharacteristicUUID = ControllerCharacteristicUUID;

				Callback = [this](SimpleBLE::ByteArray Payload)
				{
					ReceiveControllerNotification(Payload);
				};
				break;
			case EBluetoothConnectionDevice::TRAINER:
				UE_LOG(LogTemp, Warning, TEXT("Queue Connection Requested to Trainer!"));

				PeripheralToConnect = &ConnectedTrainer;
				
				// these are the PMS (power service) UUIDs, used as a fallback if FTMS is not present
				ServiceUUID = PMSServiceUUID;
				CharacteristicUUID = PMSCharacteristicUUID;

				Callback = [this](SimpleBLE::ByteArray Payload)
				{
					ReceivePowerNotification(Payload);
				};
				break;
			case EBluetoothConnectionDevice::HEARTRATE:
				UE_LOG(LogTemp, Warning, TEXT("Queue Connection Requested to HR Sensor!"));

				PeripheralToConnect = &ConnectedHRMonitor;
				
				// these are the PMS (power service) UUIDs, used as a fallback if FTMS is not present
				ServiceUUID = HeartRateServiceUUID;
				CharacteristicUUID = HeartRateCharacteristicUUID;

				Callback = [this](SimpleBLE::ByteArray Payload)
				{
					ReceieveHeartRateNotification(Payload);
				};
				break;
			default:
				break;
			}

			if (PeripheralToConnect != nullptr)
			{

				HandleExistingConnection(PeripheralToConnect, RequestedConnection.DeviceType); // check if this device is already connected, if so disconnect it

				if (ConnectToPeripheral(PeripheralToConnect, RequestedConnection.Address))
				{
					if (PeripheralToConnect->is_connected()) // once we've connected to the device, this feels kinda redundant
					{
						// for the trainer, we want to connect to FTMS, if the device does not have FTMS then we will use PMS as a fallback!
						if (RequestedConnection.DeviceType == EBluetoothConnectionDevice::TRAINER)
						{
							// check for FTMS
							std::string FTMSUUID = "00001826-0000-1000-8000-00805f9b34fb";
							FTMSPresent = false;
							UE_LOG(LogTemp, Warning, TEXT("LOOKING FOR FTMS"))
								for (SimpleBLE::Service& service : PeripheralToConnect->services())
								{
									if (service.uuid() == FTMSUUID)
									{
										UE_LOG(LogTemp, Warning, TEXT("FTMS FOUND!"));
										FTMSPresent = true;

										ServiceUUID = FTMSUUID;
										CharacteristicUUID = "00002ad2-0000-1000-8000-00805f9b34fb";
										HandleFTMSSetup();
										break; // we've found FTMS so no point in continuing
										// TODO: Maybe check for the bike power characteristic as well?
									}
								}

							// also handle CSC setup here

							// TODO add error check for when not present
							PeripheralToConnect->notify(CSCServiceUUID, CSCCharacteristicUUID, [this](SimpleBLE::ByteArray payload) {ReceieveCadenceNotification(payload); });
						}

						// update connection state and device information
						switch (RequestedConnection.DeviceType)
						{
						case EBluetoothConnectionDevice::FRAME:
							FrameDetails.Address = PeripheralToConnect->address().c_str();
							FrameDetails.ID = PeripheralToConnect->identifier().c_str();
							break;
						case EBluetoothConnectionDevice::TRAINER:
							TrainerDetails.Address = PeripheralToConnect->address().c_str();
							TrainerDetails.ID = PeripheralToConnect->identifier().c_str();
							break;
						case EBluetoothConnectionDevice::HEARTRATE:
							HRDetails.Address = PeripheralToConnect->address().c_str();
							HRDetails.ID = PeripheralToConnect->identifier().c_str();
						default:
							break;
						}

						UpdateDeviceState(RequestedConnection.DeviceType, EBluetoothConnectionState::CONNECTED);


						HandleNotificationSetup(PeripheralToConnect, ServiceUUID, CharacteristicUUID, Callback);

						// setup a callback for when this device disconnects
						PeripheralToConnect->set_callback_on_disconnected([this, DeviceType = RequestedConnection.DeviceType]() {HandleDeviceDisconnection(DeviceType); });
					}
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Peripheral Connection Failed, Try again later"));
					UpdateDeviceState(RequestedConnection.DeviceType, EBluetoothConnectionState::FAIL);
				}
			}
		 }

		 if (RequestedGearChange)
		 {
			 RequestedGearChange = false;

			 ChangeGear();
		 }

		FPlatformProcess::Sleep(0.01F);
	 }
    return 0;
}

void BikeBluetoothInput::Stop()
{
	UE_LOG(LogTemp, Warning, TEXT("STOP of bluetooth task thread"));
	UE_LOG(LogTemp, Warning, TEXT("Disconnecting connected devices"));


	if (ConnectedFrame.initialized() && ConnectedFrame.is_connected())
	{
		ConnectedFrame.disconnect();
		UpdateDeviceState(EBluetoothConnectionDevice::FRAME, EBluetoothConnectionState::DISCONNECTED);
		UE_LOG(LogTemp, Warning, TEXT("Frame device disconnected"));	
	}
   
	if (ConnectedTrainer.initialized() && ConnectedTrainer.is_connected())
	{
		ConnectedTrainer.disconnect();
		UpdateDeviceState(EBluetoothConnectionDevice::TRAINER, EBluetoothConnectionState::DISCONNECTED);

		UE_LOG(LogTemp, Warning, TEXT("Trainer device disconnected"));
	}

	if (ConnectedHRMonitor.initialized() && ConnectedHRMonitor.is_connected())
	{
		ConnectedHRMonitor.disconnect();
		UpdateDeviceState(EBluetoothConnectionDevice::HEARTRATE, EBluetoothConnectionState::DISCONNECTED);

		UE_LOG(LogTemp, Warning, TEXT("Heartrate Monitor disconnected"));
	}


	UE_LOG(LogTemp, Warning, TEXT("Devices all disconnected"));

    bRunThread = false;
}