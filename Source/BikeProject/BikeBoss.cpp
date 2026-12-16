// Fill out your copyright notice in the Description page of Project Settings.

#include "BikeBoss.h"

#include "BikeProjectPlayerController.h"
#include "BikeGameInstance.h"

// Sets default values
ABikeBoss::ABikeBoss()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Our root component will be a sphere that reacts to physics
	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("RootComponent"));
	RootComponent = BoxComponent;
	BoxComponent->SetBoxExtent(FVector(75.f, 35.f, 38.f));
	BoxComponent->SetCollisionProfileName(TEXT("Pawn"));

	BossVisibleComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BossVisibleComponent"));
	BossVisibleComponent->SetupAttachment(RootComponent);
	BossVisibleComponent->SetRelativeTransform(FTransform(FRotator(0.f, 270.f, 0.f), FVector(20.f, 0.f, -40.f), FVector(1.f)));
	BossDestructibleComponent = CreateDefaultSubobject<UDestructibleComponent>(TEXT("BossDestructibleComponent"));
	BossDestructibleComponent->SetupAttachment(RootComponent);
	BossDestructibleComponent->SetRelativeTransform(FTransform(FRotator(0.f, 270.f, 0.f), FVector(20.f, 0.f, -40.f), FVector(1.f)));

	BossCameraSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("BossCameraSpringArm"));
	BossCameraSpringArm->SetupAttachment(RootComponent);
	BossCameraSpringArm->bDoCollisionTest = false;

	BossCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BossCamera"));
	BossCamera->SetupAttachment(BossCameraSpringArm, USpringArmComponent::SocketName);

	MovementComponent = CreateDefaultSubobject<UBikeMovementComponent>(TEXT("BossMovementComponent"));
	MovementComponent->UpdatedComponent = RootComponent;

	PlayerPtr = nullptr;
	BikeLanes = nullptr;

	Cooldown = 0.f;
	ObstacleCurrent = -1;
	ObstacleTick = 0.f;


	CurrentAttackPhase = EBossAttackPhase::RANDOM;
	NextLaneToAttack = 1; // Start by attacking middle lane every time!
}

void ABikeBoss::InitValues_Implementation(ABikeCharacter* NewPtr, int NewHealth, float NewSeconds, float NewMultiplier, float DeltaTime, bool TutorialBoss)
{
	PlayerPtr = NewPtr;
	Health = NewHealth;
	TargetSeconds = NewSeconds;

	TargetAttackPower = PlayerPtr->GetRawPower(EPowerLevels::MAXIMUM) * NewSeconds * NewMultiplier;

	if (TutorialBoss)
	{
		TargetAttackPower *= TutorialPowerMultiplier; // apply the tutorial power multiplier in the tutorial
	}

	//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, FText::Format(FTextFormat::FromString("Health: {0}\n Target Power: {1}"), Health, TargetAttackPower), true);

	SetActorRotation(PlayerPtr->GetActorRotation());
	FVector NewLocation = FVector(PlayerPtr->GetLaneActor()->GetActorLocation().X, PlayerPtr->GetLaneActor()->GetActorLocation().Y, PlayerPtr->GetActorLocation().Z - 25.f);
	SetActorLocation(NewLocation - (PlayerPtr->GetActorForwardVector() * 400.f));

	ChangeState(BSE_Moving);

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.bNoFail = true;
	SpawnInfo.Owner = this;
	BikeLanes = GetWorld()->SpawnActor<ABikeLaneActor>(GetActorLocation(), PlayerPtr->GetActorRotation(), SpawnInfo);

	BikeLanes->InitValues(PlayerPtr->GetLaneWidth(), 1.8f);
	SetActorLocation(GetActorLocation() + (GetActorRightVector() * PlayerPtr->GetLaneWidth()));
	CurrentLane = 2;

	ABikeProjectPlayerController* PlayerControllerPtr = Cast<ABikeProjectPlayerController>(PlayerPtr->GetController());
	PlayerControllerPtr->SetMoveEnum(PME_BossCooldown, DeltaTime);
}

void ABikeBoss::DestroySelf_Implementation()
{
	BikeLanes->Destroy();
	BikeLanes = nullptr;
}

// Called when the game starts or when spawned
void ABikeBoss::BeginPlay()
{
	Super::BeginPlay();
}

void ABikeBoss::Movement()
{
	BikeLanes->Move(MovementComponent->GetPreviousMovement());

	FVector MoveVec = PlayerPtr->GetPrevMov();

	switch (BossStateEnum)
	{
	case BSE_Moving:
		MoveVec += (0.5f * PlayerPtr->GetPrevMov());
		break;
	case BSE_Vulnerable:
		MoveVec -= (0.3f * PlayerPtr->GetPrevMov());
		break;
	default:
		break;
	}

	MovementComponent->AddInputVector(MoveVec);
}

// Called every frame
void ABikeBoss::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Movement();

	FVector NewHorizontalPos = GetActorLocation();

	ABikeProjectPlayerController* PlayerControllerPtr = Cast<ABikeProjectPlayerController>(PlayerPtr->GetController());
	float ToPlayerDist = FVector::Distance(GetActorLocation(), PlayerPtr->GetActorLocation());

	if (!PlayerControllerPtr->GetMoveUIBlocked() && !PlayerControllerPtr->GetMovePauseBlocked())
	{
		switch (BossStateEnum)
		{
		case BSE_Moving:
			if (ToPlayerDist >= 500.f && ToPlayerDist < 800.f)
			{
				if (CurrentLane != 1)
				{
					NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
					CurrentLane = 1;
					LaneChange = true;
				}
				else if (LaneChange)
				{
					NewHorizontalPos = BikeLanes->MoveCenter(false, DeltaTime, GetActorLocation());
					LaneChange = !BikeLanes->IsFinishedMove();
				}
			}
			else if (ToPlayerDist >= 800.f)
			{
				float TempBossZ = GetActorLocation().Z;
				SetActorLocation(PlayerPtr->GetActorLocation() + PlayerPtr->GetActorForwardVector() * 800.f);

				FVector TempBossLocation = GetActorLocation();
				TempBossLocation.Z = TempBossZ;
				SetActorLocation(TempBossLocation);

				if (Cooldown > 0.f)
				{
					ChangeState(BSE_Cooldown);
					PlayerControllerPtr->SetMoveEnum(PME_BossCooldown, DeltaTime);
				}
				else
				{
					CanHit = true;
					ObstacleStringTemp = ObstacleString;
					ChangeState(BSE_Attacking);
					PlayerControllerPtr->SetMoveEnum(PME_BossDodge, DeltaTime);
				}
			}
			Cooldown = FMath::Clamp(Cooldown - DeltaTime, 0.f, MaxCooldown);
			break;

		case BSE_Cooldown:
			if (Cooldown == 0.f)
			{
				CanHit = true;
				ObstacleStringTemp = ObstacleString;
				ChangeState(BSE_Attacking);
				PlayerControllerPtr->SetMoveEnum(PME_BossDodge, DeltaTime);
			}
			else
			{
				Cooldown = FMath::Clamp(Cooldown - DeltaTime, 0.f, MaxCooldown);
			}
			break;

		case BSE_Attacking:
			// how to do the boss phases?
			// part 1, check if changing lane, is true then continue lane change

			if (LaneChange)
			{
				switch (CurrentLane) // continue the move to whatever lane boss is going to
				{
				case 0:
					NewHorizontalPos = BikeLanes->MoveLeft(false, DeltaTime);
					break;
				case 1:
					NewHorizontalPos = BikeLanes->MoveCenter(false, DeltaTime, GetActorLocation());
					break;
				case 2:
					NewHorizontalPos = BikeLanes->MoveRight(false, DeltaTime);
					break;
				default:
					break;
				}
				LaneChange = !BikeLanes->IsFinishedMove(); // check if the boss has reached the lane yet
			}
			else // part 2, if not currently changing lane, then setup next move
			{

				if (CurrentLane == NextLaneToAttack) // check if the boss is currently in the lane to attack
				{
					DecisionTimer += DeltaTime;


					// try this with a special attack timer instead of overall decision
					if (DecisionTimer >= DecisionTimerMaxCD)
					{
						DecisionTimer = 0;
						// boss makes a new decision now, whether to attack or to move

						// Spawn a mine
						SpawnMine();
						MinesDropped++;
						// Should check if changing phase here
						// If (changing phase) ChangePhaseFunction();
						// somethin like that
						

						// check if we've spawned enough mines

						if (MinesDropped >= MaxMinesDropped)
						{
							// prepare boss to be attacked
							CurrentAttackPower = 0;
							CurrentTime = 0;
							
							// make sure mines behind the player are despawned
							ChangeState(BSE_Despawning);
							
							// change the player state to boss charge, where they charge a sprint
							PlayerControllerPtr->SetMoveEnum(PME_BossCharge, DeltaTime);
							break;
						}

						PhaseCounter++;
						if (PhaseCounter >= MaxPhaseCounter) ChangeAttackPhase();

						// Determine the next lane to attack
						switch (CurrentAttackPhase)
						{
						case EBossAttackPhase::RANDOM:
							NextLaneToAttack = PhaseRandomLaneSelect();
							break;
						case EBossAttackPhase::PATTERNONE:
							NextLaneToAttack = PhasePatternOneLaneSelect();
							break;
						case EBossAttackPhase::PATTERNTWO:
							NextLaneToAttack = PhasePatternTwoLaneSelect();
							break;
						default:
							break;
						}

					}
				}
				else // otherwise handle moving lane
				{
					switch (NextLaneToAttack)
					{
					case 0:	
						// move a lane at a time
						if (CurrentLane == 2)
						{
							CurrentLane = 1;
							NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
						}
						else
						{
							if (CurrentLane != 0) NewHorizontalPos = BikeLanes->MoveLeft(true, DeltaTime);
							CurrentLane = 0;
						}
						break;
					case 1:
						if (CurrentLane != 1)NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
						CurrentLane = 1;	
						break;
					case 2:
						// move a lane at a time
						if (CurrentLane == 0)
						{
							CurrentLane = 1;
							NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
						}
						else
						{
							if(CurrentLane != 2) NewHorizontalPos = BikeLanes->MoveRight(true, DeltaTime);
							CurrentLane = 2;
						}
						break;
					default:
						break;
					}
					LaneChange = !BikeLanes->IsFinishedMove(); // update lane change to represent that boss is moving
				}
			}

			// old boss attack logic
			//if (ObstacleTick == 0.f)
			//{
			//	if (ObstacleCurrent == -1)
			//	{
			//		if (ObstacleStringTemp.Len() > 0) // if at least one char in the string
			//		{
			//			ObstacleCurrent = FCString::Atoi(*(ObstacleStringTemp.Left(1))); // convert the leftmost characters of count 1 (only take first char) to int
			//			ObstacleStringTemp.RemoveAt(0); // remove the first character in the string
			//			if (ObstacleCurrent == 3) ObstacleTick = ObstacleMaxTick; // if the char is a 3 then set the tick to max tick, i.e. delay
			//			else if (CurrentLane != ObstacleCurrent) // otherwise if the lane the boss is in is wrong, then move to that lane
			//			{
			//				switch (ObstacleCurrent)
			//				{
			//				case 0:
			//					NewHorizontalPos = BikeLanes->MoveLeft(true, DeltaTime);
			//					CurrentLane = 0;
			//					break;
			//				case 1:
			//					NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
			//					CurrentLane = 1;
			//					break;
			//				case 2:
			//					NewHorizontalPos = BikeLanes->MoveRight(true, DeltaTime);
			//					CurrentLane = 2;
			//					break;
			//				default:
			//					break;
			//				}
			//				LaneChange = !BikeLanes->IsFinishedMove(); // update lane change to represent that boss is moving
			//			}
			//			else {
			//				UE_LOG(LogTemp, Warning, TEXT("Primary Mine Spawn"));
			//				SpawnMine(); // spawn a mine if everything else is fine
			//			}
			//		}
			//		else // if there is nothing left in the string
			//		{
			//			ObstacleCurrent = -1; 
			//
			//			// prepare boss to be attacked
			//			CurrentAttackPower = 0;
			//			CurrentTime = 0;
			//
			//			// make sure mines behind the player are despawned
			//			ChangeState(BSE_Despawning);
			//
			//			// change the player state to boss charge, where they charge a sprint
			//			PlayerControllerPtr->SetMoveEnum(PME_BossCharge, DeltaTime);
			//		}
			//	}
			//	else if (LaneChange) // if not in the mine spawn branch, then check if currently moving lane
			//	{
			//		switch (CurrentLane) // continue the move to whatever lane boss is going to
			//		{
			//		case 0:
			//			NewHorizontalPos = BikeLanes->MoveLeft(false, DeltaTime);
			//			break;
			//		case 1:
			//			NewHorizontalPos = BikeLanes->MoveCenter(false, DeltaTime, GetActorLocation());
			//			break;
			//		case 2:
			//			NewHorizontalPos = BikeLanes->MoveRight(false, DeltaTime);
			//			break;
			//		default:
			//			break;
			//		}
			//		LaneChange = !BikeLanes->IsFinishedMove(); // check if the boss has reached the lane yet
			//	}
			//
			//	if (BossStateEnum == BSE_Attacking) // if attacking
			//	{
			//		// if current is a delay then next tick enter the attack branch, if not and not currently changing lane, then spawn a mine
			//		if (ObstacleCurrent == 3) ObstacleCurrent = -1;
			//
			//		else if (!LaneChange)
			//		{
			//			UE_LOG(LogTemp, Warning, TEXT("Secondary Mine Spawn"));
			//			SpawnMine();
			//		}
			//	}
			//}
			//else
			//{
			//	ObstacleTick = FMath::Clamp(ObstacleTick - DeltaTime, 0.f, ObstacleMaxTick); // if tick isn't 0 reduce it, clamping at 0
			//	UE_LOG(LogTemp, Warning, TEXT("Obstacle Tick: %f"), ObstacleTick);
			//
			//}
			break;

		case BSE_Despawning:
			if (CurrentLane != 1)
			{
				NewHorizontalPos = BikeLanes->MoveCenter(true, DeltaTime, GetActorLocation());
				CurrentLane = 1;
				LaneChange = true;
			}
			else if (LaneChange)
			{
				NewHorizontalPos = BikeLanes->MoveCenter(false, DeltaTime, GetActorLocation());
				LaneChange = !BikeLanes->IsFinishedMove();
			}
			else if (ObstaclesDestroyed)
			{
				ChangeState(EBossState::BSE_Reloading);
			}
			break;

		case BSE_Reloading:
			CurrentAttackPower += FMath::Clamp(PlayerPtr->GetRawPower(EPowerLevels::CURRENT), 0.f, PlayerPtr->GetRawPower(EPowerLevels::MAXIMUM)) * DeltaTime;
			CurrentTime += DeltaTime;

			if (CurrentAttackPower > TargetAttackPower)
			{
				ChangeState(EBossState::BSE_Vulnerable);
				PlayerControllerPtr->SetMoveEnum(PME_BossAttack, DeltaTime);
			}
			else if (CurrentTime >= TargetSeconds)
			{
				Cooldown = MaxCooldown;
				ChangeState(EBossState::BSE_Cooldown);
				PlayerControllerPtr->SetMoveEnum(PME_BossCooldown, DeltaTime);
			}
			break;

		case BSE_Vulnerable:
			break;

		case BSE_Defeated:
		default:
			break;
		}

		NewHorizontalPos.Z = GetActorLocation().Z;
		SetActorLocation(NewHorizontalPos);
	}
}

void ABikeBoss::ChangeState_Implementation(EBossState NewState)
{
	BossStateEnum = NewState;

	ABikeProjectPlayerController* PlayerControllerPtr = Cast<ABikeProjectPlayerController>(PlayerPtr->GetController());
	UBikeGameInstance* GameInstanceRef = Cast<UBikeGameInstance>(GetGameInstance());

	float TempBossZ = GetActorLocation().Z;
	FVector TempBossLocation;

	switch (NewState)
	{
	case BSE_Moving:
		break;
	case BSE_Cooldown:
		break;
	case BSE_Attacking:
		break;
	case BSE_Despawning:

		if (PlayerControllerPtr->GetViewTarget() != this)
		{
			PlayerControllerPtr->SetViewTargetWithBlend(this, 1.f);
		}
		break;
	case BSE_Reloading:

		if (PlayerControllerPtr->GetViewTarget() != this)
		{
			PlayerControllerPtr->SetViewTargetWithBlend(this, 1.f);
		}
		break;
	case BSE_Vulnerable:
		SetActorLocation(PlayerPtr->GetActorLocation() + PlayerPtr->GetActorForwardVector() * 800.f);

		TempBossLocation = GetActorLocation();
		TempBossLocation.Z = TempBossZ;
		SetActorLocation(TempBossLocation);

		if (PlayerControllerPtr->GetViewTarget() != this)
		{
			PlayerControllerPtr->SetViewTargetWithBlend(this, 1.f);
		}
		break;
	case BSE_Defeated:
		GameInstanceRef->SetMaxPower(PlayerControllerPtr->GetPowerLevelMax()); // Why is max power being set in like 3 different places??????????
		break;
	default:
		break;
	}
}

float ABikeBoss::GetCurrentAttackPower() const
{
	return CurrentAttackPower;
}

float ABikeBoss::GetPercentageAttackPower() const
{
	return CurrentAttackPower / TargetAttackPower;
}

float ABikeBoss::GetCurrentTime() const
{
	return CurrentTime;
}

float ABikeBoss::GetPercentageTime() const
{
	return CurrentTime / TargetSeconds;
}

float ABikeBoss::GetTimeToGo() const
{
	return TargetSeconds - CurrentTime;
}

float ABikeBoss::GetCooldown() const
{
	return Cooldown;
}

void ABikeBoss::SetObstaclesDestroyed(bool IsDestroyed)
{
	ObstaclesDestroyed = IsDestroyed;
}

void ABikeBoss::SpawnMine_Implementation()
{
	ObstacleCurrent = -1;
	ObstacleTick = ObstacleMaxTick;
	ObstaclesDestroyed = false;
}

int ABikeBoss::GetHealth() const
{
	return Health;
}

EBossState ABikeBoss::GetBossEnum() const
{
	return BossStateEnum;
}

// TODO comeback to this if we don't like having a random phase
void ABikeBoss::ChangeAttackPhase()
{
	int32 Max = StaticEnum<EBossAttackPhase>()->NumEnums() - 1;
	EBossAttackPhase NewPhase;

	do
	{
		NewPhase = static_cast<EBossAttackPhase>(FMath::RandRange(0,static_cast<int32>(Max)));
	} while (NewPhase == CurrentAttackPhase);

	CurrentAttackPhase = NewPhase;
}

int ABikeBoss::PhaseRandomLaneSelect()
{
	// will return a random lane, maybe make it so that it doesn't return the same 3 times in a row?
	int LaneToReturn = FMath::RandRange(0, 2);
	return LaneToReturn;
}

int ABikeBoss::PhasePatternOneLaneSelect()
{
	int LaneToReturn = NextLaneToAttack;

	HitCounter++;

	if (HitCounter >= MaxHitCounterP1)
	{
		HitCounter = 0;

		LaneToReturn = (NextLaneToAttack + 1) % 3;
	}

	return LaneToReturn;
}

int ABikeBoss::PhasePatternTwoLaneSelect()
{
	int LaneToReturn = NextLaneToAttack;

	HitCounter++;

	if (HitCounter >= MaxHitCounterP2)
	{
		HitCounter = 0;
		LaneToReturn = PlayerPtr->GetPowerLane();
	}

	return LaneToReturn;
}

void ABikeBoss::HandleAttackLaneMovement()
{
}

bool ABikeBoss::OnHit_Implementation()
{
	if (CanHit)
	{
		ABikeProjectPlayerController* PlayerControllerPtr = Cast<ABikeProjectPlayerController>(PlayerPtr->GetController());
		Health--;
		CanHit = false;

		if (Health > 0)
		{
			ChangeState(BSE_Moving);
			PlayerControllerPtr->SetMoveEnum(PME_BossCooldown, 0.f);
			Cooldown = MaxCooldown;
			return false;
		}
		else
		{
			ChangeState(BSE_Defeated);
			PlayerControllerPtr->SetMoveEnum(PME_Normal, 0.f);
			return true;
		}
	}
	return false;
}