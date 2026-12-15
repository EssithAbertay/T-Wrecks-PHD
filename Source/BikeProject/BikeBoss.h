// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"

#include "BikeCharacter.h"

#include "Components/BoxComponent.h" 
#include "DestructibleComponent.h"

#include "BikeBoss.generated.h"

UENUM(BlueprintType)
enum EBossState{
	BSE_Moving			UMETA(DisplayName = "Moving into position"),
	BSE_Cooldown		UMETA(DisplayName = "Cooldown"),
	BSE_Attacking		UMETA(DisplayName = "Attacking player"),
	BSE_Despawning		UMETA(DisplayName = "Despawning mines"),
	BSE_Reloading		UMETA(DisplayName = "Reloading mines"),
	BSE_Vulnerable		UMETA(DisplayName = "Vulnerable to player"),
	BSE_Defeated		UMETA(DisplayName = "Defeated"),
};

UENUM(BlueprintType)
enum class EBossAttackPhase : uint8
{
	RANDOM UMETA(DisplayName = "Random attack pattern"),
	PATTERNONE UMETA(DisplayName = "Attack pattern 1"),
	PATTERNTWO UMETA(DisplayName = "Attack pattern 2"),
};

UCLASS()
class BIKEPROJECT_API ABikeBoss : public APawn
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	ABikeBoss();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DestroySelf();

protected:
	UPROPERTY(VisibleAnywhere)
	UBoxComponent* BoxComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	USkeletalMeshComponent* BossVisibleComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UDestructibleComponent* BossDestructibleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	USpringArmComponent* BossCameraSpringArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UCameraComponent* BossCamera;

	UPROPERTY()
	class UBikeMovementComponent* MovementComponent;

	UPROPERTY()
	int Health;
	UPROPERTY()
	TEnumAsByte<EBossState> BossStateEnum;

	UPROPERTY()
	float TargetSeconds;
	UPROPERTY()
	float TargetMultiplier;
	UPROPERTY()
	float TargetAttackPower;

	UPROPERTY(EditAnywhere)
	FString ObstacleString;
	UPROPERTY()
	FString ObstacleStringTemp;
	UPROPERTY()
	int ObstacleCurrent;
	UPROPERTY()
	float ObstacleTick;
	UPROPERTY(BlueprintSetter = SetObstaclesDestroyed)
	bool ObstaclesDestroyed;
	UPROPERTY(EditAnywhere)
	float ObstacleMaxTick = 1.f;

	UPROPERTY()
	float CurrentTime;
	UPROPERTY()
	float CurrentAttackPower;

	UPROPERTY(EditAnywhere)
	bool CanHit;

	UPROPERTY(BlueprintGetter = GetCooldown)
	float Cooldown;
	UPROPERTY(EditAnywhere)
	float MaxCooldown = 10.f;

	UPROPERTY()
	ABikeCharacter* PlayerPtr;
	UPROPERTY()
	ABikeLaneActor* BikeLanes;
	
	UPROPERTY()
	int CurrentLane;
	UPROPERTY()
	bool LaneChange;

	
	// Boss was formerly controlled by reading a long string, now changed to use different phases
	UPROPERTY()
	int NextLaneToAttack;

	UPROPERTY()
	float DecisionTimer = 0;

	UPROPERTY(EditAnywhere)
	float DecisionTimerMaxCD = 1;

	// phase tracking
	UPROPERTY()
    EBossAttackPhase CurrentAttackPhase;
	int32 PhaseCounter = 0;
	int32 MaxPhaseCounter = 24;
	int32 MinesDropped = 0;
	int32 MaxMinesDropped = 80;


	// variables for patterns
	
	int32 HitCounter = 0;

	// pattern one
	int32 MaxHitCounterP1 = 3;

	// pattern two
	int32 MaxHitCounterP2 = 2;



	//If this is a tutorial boss, we have a multiplier to control how strong the target power should be
	UPROPERTY(EditAnywhere)
	float TutorialPowerMultiplier = 0.5f;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void Movement();

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void InitValues(ABikeCharacter* NewPtr, int NewHealth, float NewSeconds, float NewMultiplier, float DeltaTime, bool TutorialBoss);
	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ChangeState(EBossState NewState);

	UFUNCTION(BlueprintCallable)
	float GetCurrentAttackPower() const;
	UFUNCTION(BlueprintCallable)
	float GetPercentageAttackPower() const;

	UFUNCTION(BlueprintCallable)
	float GetCurrentTime() const;
	UFUNCTION(BlueprintCallable)
	float GetPercentageTime() const;
	UFUNCTION(BlueprintCallable)
	float GetTimeToGo() const;

	UFUNCTION(BlueprintCallable)
	float GetCooldown() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SpawnMine();
	UFUNCTION(BlueprintCallable)
	void SetObstaclesDestroyed(bool IsDestroyed);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool OnHit();
	UFUNCTION(BlueprintCallable)
	int GetHealth() const;

	UFUNCTION(BlueprintCallable)
	EBossState GetBossEnum() const;


	
	void ChangeAttackPhase();

	int PhaseRandomLaneSelect();
	int PhasePatternOneLaneSelect();
	int PhasePatternTwoLaneSelect();

	void HandleAttackLaneMovement();

};
