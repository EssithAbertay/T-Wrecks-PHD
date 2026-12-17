// Fill out your copyright notice in the Description page of Project Settings.


#include "BikeScoreInstanceSubsystem.h"

EScoringStage UBikeScoreInstanceSubsystem::GetScoringStage() const
{
	return ScoringStage;
}

void UBikeScoreInstanceSubsystem::SetScoringStage(EScoringStage p_ScoringStage)
{
	ScoringStage = p_ScoringStage;
}

int32 UBikeScoreInstanceSubsystem::GetScore() const
{
	return CurrentScore;
}

void UBikeScoreInstanceSubsystem::ResetScore()
{
	SetScore(0);
}


void UBikeScoreInstanceSubsystem::SetScore(int32 p_Score)
{
	CurrentScore = p_Score;
	if (CurrentScore < 0)
	{
		CurrentScore = 0;
	}
}

void UBikeScoreInstanceSubsystem::IncrementScore(EScoringType Type)
{
	float Increment = 0;

	switch (Type)
	{
	case EScoringType::NOSCORINGTYPE:
		break;
	case EScoringType::OBSTACLEBAD:
		Increment = ObstacleBadValue;
		break;
	case EScoringType::OBSTACLEBADDODGE:
		Increment = ObstacleBadDodgeValue;
		if (MultiplierActive) Increment*= CurrentMultiplier;
		break;
	case EScoringType::OBSTACLEGOOD:
		Increment = ObstacleGoodValue;
		if (MultiplierActive) Increment *= CurrentMultiplier;
		break;
	case EScoringType::OBSTACLEMINE:
		Increment = ObstacleMineValue;
		break;
	case EScoringType::SLOWLANE:
		Increment = SlowLaneValue;
		break;
	case EScoringType::MEDIUMLANE:
		Increment = MediumLaneValue;
		break;
	case EScoringType::FASTLANE:
		Increment = FastLaneValue;
		break;
	case EScoringType::CHECKPOINT:
		Increment = CalculateCheckpointScore();
		if (MultiplierActive) Increment *= CurrentMultiplier;
		ResetLaneTime();
		break;
	default:
		break;
	}

	//UE_LOG(LogTemp, Warning, TEXT("Scoring type: %s"),*UEnum::GetValueAsString(Type));

	SetScore(CurrentScore + Increment);
	ScoreChangedSignal.Broadcast(CurrentScore, Increment, Type);
}

void UBikeScoreInstanceSubsystem::IncrementScoreByAmount(int32 Increment)
{
	SetScore(CurrentScore + Increment);
	ScoreChangedSignal.Broadcast(CurrentScore, Increment, EScoringType::NOSCORINGTYPE);
}

int UBikeScoreInstanceSubsystem::CalculateCheckpointScore()
{
	int CheckpointScoreToAward = 0;

	float TotalLaneTime = 0;
		
	for (int32 i = 0; i < LaneTimes.Num(); ++i)
	{
		TotalLaneTime += LaneTimes[i];
	}

	// take proportion of time spent in each lane, multiply by its base value, then total those
	double TimeProportionInLane = 0;
	for (int32 i = 0; i < LaneTimes.Num(); ++i)
	{
		TimeProportionInLane = (LaneTimes[i] / TotalLaneTime) * 100;
		CheckpointScoreToAward += TimeProportionInLane * LaneTimeValues[i];
		UE_LOG(LogTemp, Log, TEXT("Time Proportion: %f"), TimeProportionInLane);
	}

	return CheckpointScoreToAward;
}

void UBikeScoreInstanceSubsystem::IncreaseLaneTime(int Lane, float Time)
{
	LaneTimes[Lane] += Time;
}

void UBikeScoreInstanceSubsystem::ResetLaneTime()
{
	for (int32 i = 0; i < LaneTimes.Num(); ++i)
	{
		LaneTimes[i] = 0;
	}
}

float UBikeScoreInstanceSubsystem::GetLaneTime(int Lane) const
{
	return LaneTimes[Lane];
}


void UBikeScoreInstanceSubsystem::IncrementMultiplier(EMultiplierIncrementType MultiplierType,int32 CustomIncrement)
{
	if (MultiplierActive)
	{
		float Increment = 0.0f;

		switch (MultiplierType)
		{
		case EMultiplierIncrementType::NOMULTIPLIERTYPE:
			Increment = CustomIncrement;
			break;
		case EMultiplierIncrementType::OBSTACLEBAD:
			Increment = -(CurrentMultiplier - 1);
			//ResetMultiplier(); // multiplier is reset on hitting an obstacle,, just using set works fine
			break;
		case EMultiplierIncrementType::OBSTACLEBADDODGE:
			Increment = ObstacleBadMultiplierDodgeValue;
			break;
		case EMultiplierIncrementType::OBSTACLEGOOD:
			Increment = ObstacleGoodMultiplierValue;
			break;
		case EMultiplierIncrementType::OBSTACLEGOODMISS:
			Increment = ObstacleGoodMissMultiplierValue;
			break;
		case EMultiplierIncrementType::OBSTACLEMINE:
			Increment = ObstacleMineMultiplierValue; // not really used but here just in case
			break;
		default:
			Increment = CustomIncrement;
			break;
		}

		SetMultiplier(CurrentMultiplier + Increment);
		MultiplierChangedSignal.Broadcast(CurrentMultiplier, Increment, MultiplierType);
	}
}

float UBikeScoreInstanceSubsystem::GetMultiplier() const
{
	return CurrentMultiplier;
}

void UBikeScoreInstanceSubsystem::ResetMultiplier()
{
	// minimum is 1
	SetMultiplier(1);
}

bool UBikeScoreInstanceSubsystem::GetMultiplierActive() const
{
	return MultiplierActive;
}

void UBikeScoreInstanceSubsystem::SetMultiplierActive(bool IsActive)
{
	MultiplierActive = IsActive;
}

void UBikeScoreInstanceSubsystem::SetMultiplier(float Multiplier)
{
	CurrentMultiplier = Multiplier;

	// minimum multiplier is 1
	if (CurrentMultiplier < 1)
	{
		CurrentMultiplier = 1;
	}
}
