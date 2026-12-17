// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BikeScoreInstanceSubsystem.generated.h"


UENUM(BlueprintType)
enum class EScoringStage : uint8
{
	SINGLE UMETA(DisplayName = "Single Stage"),
	INFINITE UMETA(DisplayName = "Infinite")
};

UENUM(BlueprintType)
enum class EScoringType : uint8
{
	NOSCORINGTYPE UMETA(DisplayName = "No Scoring Type", ToolTip = "Set a manual increment"),
	OBSTACLEBAD UMETA(DisplayName = "Obstacle Bad"),
	OBSTACLEBADDODGE UMETA(DisplayName = "Obstacle Bad Dodge"),
	OBSTACLEGOOD UMETA(DisplayName = "Obstacle Good"),
	OBSTACLEMINE UMETA(DisplayName = "Obstacle Mine"),
	SLOWLANE UMETA(DisplayName = "Slow Lane"),
	MEDIUMLANE UMETA(DisplayName = "Medium Lane"),
	FASTLANE UMETA(DisplayName = "Fast Lane"),
	CHECKPOINT UMETA(DisplayName = "Checkpoint")
};

UENUM(BlueprintType)
enum class EMultiplierIncrementType : uint8
{
	NOMULTIPLIERTYPE UMETA(DisplayName = "No MULTIPLIER Type", ToolTip = "Set a manual increment"),
	OBSTACLEBAD UMETA(DisplayName = "Obstacle Bad"),
	OBSTACLEBADDODGE UMETA(DisplayName = "Obstacle Bad Dodge"),
	OBSTACLEGOOD UMETA(DisplayName = "Obstacle Good"),
	OBSTACLEGOODMISS UMETA(DisplayName = "Obstacle Good Miss"),
	OBSTACLEMINE UMETA(DisplayName = "Obstacle Mine", ToolTip = "Unused but left in incase I change my mind"),
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnScoreChanged, int32, NewScore, int32, ScoreDifference, EScoringType, ScoringType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMultiplierChanged, float, NewMultiplier, float, MultiplierDifference, EMultiplierIncrementType, MultiplierType);
/**
 * 
 */
UCLASS()
class BIKEPROJECT_API UBikeScoreInstanceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	EScoringStage GetScoringStage() const;

	UFUNCTION(BlueprintCallable)
	void SetScoringStage(EScoringStage p_ScoringStage);

	// score

	UFUNCTION(BlueprintCallable)
	int32 GetScore() const;

	UFUNCTION(BlueprintCallable)
	void ResetScore();

	// only use the increment if type is none	
	UFUNCTION(BlueprintCallable)
	void IncrementScore(EScoringType Type);

	// just for odd situations where a weird amount of score needs added, idrk where this would be needed
	UFUNCTION(BlueprintCallable)
	void IncrementScoreByAmount(int32 Increment);

	UPROPERTY(BlueprintAssignable)
	FOnScoreChanged ScoreChangedSignal;

	UFUNCTION(BlueprintCallable)
	void IncreaseLaneTime(int Lane, float Time);

	UFUNCTION(BlueprintCallable)
	void ResetLaneTime();

	UFUNCTION(BlueprintCallable)
	float GetLaneTime(int Lane) const;


	//multiplier

	UFUNCTION(BlueprintCallable)
	float GetMultiplier() const;

	UFUNCTION(BlueprintCallable)
	void ResetMultiplier();

	UFUNCTION(BlueprintCallable)
	bool GetMultiplierActive() const;

	UFUNCTION(BlueprintCallable)
	void SetMultiplierActive(bool IsActive);


	// only use the increment if type is none
	UFUNCTION(BlueprintCallable)
	void IncrementMultiplier(EMultiplierIncrementType MultiplierType,int32 CustomIncrement);

	UPROPERTY(BlueprintAssignable)
	FOnMultiplierChanged MultiplierChangedSignal;
private:
	// user doesn't need to set score directly
	void SetScore(int32 p_Score);

	UPROPERTY(BlueprintGetter = GetScoringStage, BlueprintSetter = SetScoringStage)
	EScoringStage ScoringStage;

	UPROPERTY(BlueprintGetter = GetScore)
	int32 CurrentScore;

	int32 ObstacleGoodValue = 100;
	int32 ObstacleBadValue = -50;
	int32 ObstacleBadDodgeValue = 50;
	int32 ObstacleMineValue = -30;
	int32 SlowLaneValue = 1;
	int32 MediumLaneValue = 5;
	int32 FastLaneValue = 10;
	int32 CheckpointValue = 500;

	int CalculateCheckpointScore();

	// I wonder if the lane times should be stored in the bike character 
	TStaticArray<float, 3> LaneTimes;
	TArray<int> LaneTimeValues = {5, 15, 25}; // CANT USE INITLAISER FOR STATIC ARRAY IDK ITS DUMB, but shouldn't matter as we won't change this


	// multiplier vars
	// user doesn't need to set multiplier directly in bp, so no property
	void SetMultiplier(float Multiplier);

	UPROPERTY(BlueprintGetter = GetMultiplierActive, BlueprintSetter = SetMultiplierActive)
	bool MultiplierActive = true; // enabled by default, only tutorial won't use it I reckon

	UPROPERTY(BlueprintGetter = GetMultiplier)
	float CurrentMultiplier = 1.0;
	float ObstacleGoodMultiplierValue = 0.1;
	float ObstacleGoodMissMultiplierValue = -0.1;
	float ObstacleBadMultiplierDodgeValue = 0.3;
	float ObstacleMineMultiplierValue = -0.1;
};
