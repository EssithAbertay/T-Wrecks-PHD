// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BikeBluetoothConnections.h"


#include "BikeProjectPlayerController.generated.h"

UENUM(BlueprintType)
enum EPlayerMove {
	PME_Normal			UMETA(DisplayName = "Normal Movement"),
	PME_BossCharge		UMETA(DisplayName = "1 Lane Boss"),
	PME_BossDodge		UMETA(DisplayName = "3 Lane Boss"),
	PME_BossAttack		UMETA(DisplayName = "Attacking Boss"),
	PME_BossCooldown	UMETA(DisplayName = "Cooling Down"),
	PME_SlowDown		UMETA(DisplayName = "Slowing to Stop")
};

UCLASS()
class BIKEPROJECT_API ABikeProjectPlayerController : public APlayerController
{
	GENERATED_BODY()
	
	private:
	// Power Variables
	UPROPERTY(BlueprintGetter = GetPowerLevel)
	float PowerLevel;
	UPROPERTY()
	float PowerLevelMax;
	UPROPERTY()
	float PowerLevelKB;
	UPROPERTY()
	float PowerLevelBP;
	UPROPERTY()
	float PowerLevelCurrent;
	UPROPERTY()
	float PowerLevelTarget;
	UPROPERTY()
	float PowerAlpha;
	UPROPERTY()
	float PowerLevelAuto;

	// power level lerp control
	UPROPERTY(EditAnywhere)
	float PowerInterp = 0.7;



	// bluetooth
	// gear
	UPROPERTY()
	int CurrentGear = 3;
	UPROPERTY()
	int DefaultGear = 3;


	// Movement Checks
	UPROPERTY(BlueprintGetter = GetMovePauseBlocked, BlueprintSetter = SetMovePauseBlocked)
		bool MovePauseBlocked;

	// when true dino won't move, use for when a UI element should stop dino from moving 
	UPROPERTY(BlueprintGetter = GetMoveUIBlocked, BlueprintSetter = SetMoveUIBlocked)
		bool MoveUIBlocked;

	// Manual Pedalling
	UPROPERTY()
		TArray<double> PedalTimes;
	UPROPERTY()
		int ARRAYMAXSIZE = 10;
	UPROPERTY()
		double RPM;

	UPROPERTY()
		double TimeStartLeft;
	UPROPERTY()
		double TimeStartRight;

	UFUNCTION()
		void PedalLeftStart();
	UFUNCTION()
		void PedalRightStart();

	UFUNCTION()
		void AddTime();
	UFUNCTION()
		void CalculateBPM();

	UFUNCTION()
		void PowerTransition(float DeltaTime, float NewPower);

	// Gameplay Variables
	UPROPERTY()
		TEnumAsByte<EPlayerMove> PlayerMoveEnum;

	// health is being removed as for real world use we want to track a player throughout a session, for that reason a fail state can get in the way, hence lives not being needed, will need to compensate with obvious deductions from score/slowdowns/etc
	//UPROPERTY()
	//	int PlayerHealth;


	UPROPERTY(BlueprintGetter = GetCurrency)
		int CurrencyCount;
	UPROPERTY(EditAnywhere)
		int CurrencyBase;
	UPROPERTY(EditAnywhere)
		float CurrencyMultPos;
	UPROPERTY(EditAnywhere)
		float CurrencyMultRevive;
	UPROPERTY(EditAnywhere)
		float CurrencyMultDead;






	public:
	ABikeProjectPlayerController();




	virtual void BeginPlay() override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupInputComponent() override;

	UFUNCTION(BlueprintCallable)
	float GetPowerLevel() const;
	UFUNCTION(BlueprintCallable)
	float GetPowerLevelMax() const;

	UFUNCTION(BlueprintCallable)
	bool GetMovePauseBlocked() const;
	UFUNCTION(BlueprintCallable)
	void SetMovePauseBlocked(bool Blocking);
	UFUNCTION(BlueprintCallable)
	bool GetMoveUIBlocked() const;
	UFUNCTION(BlueprintCallable)
	void SetMoveUIBlocked(bool Blocking);


	// See above for health
	//UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	//	void IncPlayerHealth(bool MaxHealth);
	//UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	//	void PlayerHit(bool OffScreen);
	//UFUNCTION(BlueprintCallable)
	//	int GetPlayerHealth() const;

	UFUNCTION(BlueprintCallable)
		void ResetCurrency();
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
		void SetCurrency(bool PositiveChange, int Multiplier);
	UFUNCTION(BlueprintCallable)
		int GetCurrency() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
		void SetMoveEnum(EPlayerMove NewState, float DeltaTime);
	UFUNCTION(BlueprintCallable)
		EPlayerMove GetMoveEnum() const;


	// controller stuff

	UFUNCTION()
	void HandleInputPressed(EBluetoothInputs Input);

	// other 

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetGear(int NewGear);

	UFUNCTION(BlueprintCallable)
	int GetDefaultGear() const;

	UFUNCTION(BlueprintCallable)
	void ChangePowerInterp(float Change);

	UFUNCTION(BlueprintCallable)
	float GetPowerInterp();


	// brakes
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		bool IsBraking;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		float BrakeModifier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		int NumberOfBrakesHeld;
};
