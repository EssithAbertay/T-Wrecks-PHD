// Fill out your copyright notice in the Description page of Project Settings.


#include "BikeLoginInstanceSubsystem.h"

void UBikeLoginInstanceSubsystem::Initialize( FSubsystemCollectionBase& Collection)
{ 
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Warning, TEXT("Login System Initialised!"))

    bool AdjectivesLoaded = LoadAdjectives();
    bool DinosaurssLoaded = LoadDinosaurs();

    LoadAccounts();
}

void UBikeLoginInstanceSubsystem::Deinitialize()
{
    Super::Deinitialize();
}

bool UBikeLoginInstanceSubsystem::CreateUser(const FString& Username)
{
    if (!AccountDatabase)
    {
        UE_LOG(LogTemp, Error, TEXT("Account Database not loaded"));
        return false;
    }


    // need to check that an account doesn't exist yet! TODO: if we always have unique usernames, this should be redundant, as won't be able to double accounts anyway
    if (CheckForExistingAccountByUsername(Username))
    {
        UE_LOG(LogTemp, Error, TEXT("This username already exists"));
        return false;
    }

    // create an account
    FUserAccount NewAccount;

    NewAccount.PlayerName = Username;
    FGuid AccountGUID = FGuid::NewGuid();
    NewAccount.SaveSlotName = FString::Printf(TEXT("Player_%s"), *AccountGUID.ToString());

    FColor RandomColour = FColor::MakeRandomColor();
    NewAccount.UserColor = RandomColour;

    // add the new account to the slot
    AccountDatabase->UserAccounts.Add(NewAccount);

    //save the accounts, kinda self explanotry ahaha
    SaveAccounts();

    // idk if i should login the user here or through bp, i think here is better

    LoginUser(NewAccount.PlayerName);
    return true;
}

FString UBikeLoginInstanceSubsystem::CreateUniqueUsername()
{
    FString name = RandomAdjective() + " " + RandomDinosaur();
    
    // I really hate this

    while(CheckForExistingAccountByUsername(name))
    { 
        name = RandomAdjective() + " " + RandomDinosaur();
    }

    return name;
}

void UBikeLoginInstanceSubsystem::SaveAccounts()
{
    UE_LOG(LogTemp, Warning, TEXT("Saving Accounts"));

    if (!AccountDatabase)
    {
        return; // prevent attempting to save to something that doesn't exist

        UE_LOG(LogTemp, Warning, TEXT("Failure"));
    }

    UGameplayStatics::SaveGameToSlot(AccountDatabase, TEXT("AccountDatabase"), 0);

    UE_LOG(LogTemp, Warning, TEXT("Success!"));
}

bool UBikeLoginInstanceSubsystem::LoginUser(const FString& Username)
{
    UE_LOG(LogTemp, Warning, TEXT("Logging In User"));


    if (!AccountDatabase)
    {
        UE_LOG(LogTemp, Error, TEXT("Account Database not loaded"));
        return false;
    }

    UE_LOG(LogTemp, Warning, TEXT("Looking for account"));
    FUserAccount* SelectedAccount = AccountDatabase->UserAccounts.FindByPredicate([&Username](const FUserAccount& User) {return User.PlayerName == Username; });

    // if the account doesn't exist
    if (!SelectedAccount)
    {
        UE_LOG(LogTemp, Warning, TEXT("Account not found"));
        return false;
    }
    UE_LOG(LogTemp, Warning, TEXT("account found!"));
    CurrentPlayerSave = Cast<UBikePlayerSave>(UGameplayStatics::LoadGameFromSlot(SelectedAccount->SaveSlotName, 0));

    // if the found account doesn't have a save yet
    if (!CurrentPlayerSave)
    {
        UE_LOG(LogTemp, Warning, TEXT("No Save found, creating one"));
        CurrentPlayerSave = Cast<UBikePlayerSave>(UGameplayStatics::CreateSaveGameObject(UBikePlayerSave::StaticClass()));

        if (!CurrentPlayerSave)
        {
            return false;
        }

        // Save the newly created save file
        UGameplayStatics::SaveGameToSlot(CurrentPlayerSave,SelectedAccount->SaveSlotName,0);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Account Found, loading stats"));
        UBikeGameInstance* GameInstance = Cast<UBikeGameInstance>(GetGameInstance());
        GameInstance->SetPlayerStats(CurrentPlayerSave->SaveStats);
    }

    IsLoggedIn = true;

    CurrentPlayerAccount = *SelectedAccount;
    return true;
}

void UBikeLoginInstanceSubsystem::SaveUser()
{
    if (!CurrentPlayerSave || !IsLoggedIn)
    {
        UE_LOG(LogTemp, Warning, TEXT("No player logged in"));
        return;
    }

    UGameplayStatics::SaveGameToSlot(CurrentPlayerSave, CurrentPlayerAccount.SaveSlotName, 0);

    UE_LOG(LogTemp, Warning, TEXT("User Data Saved!"));
}

void UBikeLoginInstanceSubsystem::SetUserStats()
{
    UBikeGameInstance* GameInstance = Cast<UBikeGameInstance>(GetGameInstance());

    if (GameInstance)
    {
        // set stats to the dedicated save file
        CurrentPlayerSave->SaveStats = GameInstance->GetPlayerStats();

        // high score is stored in the account info, no point having it twice

        FUserAccount* SelectedAccount = AccountDatabase->UserAccounts.FindByPredicate(
            [this](const FUserAccount& User)
            {
                return User.PlayerName == CurrentPlayerAccount.PlayerName;
            }
        );

        if (SelectedAccount)
        {
            SelectedAccount->HighScore = GameInstance->GetHighScore();
            CurrentPlayerAccount = *SelectedAccount;
        }
    }
}

FUserAccount UBikeLoginInstanceSubsystem::GetPlayerAccount() const
{
    return CurrentPlayerAccount;
}

UBikePlayerSave* UBikeLoginInstanceSubsystem::GetPlayerSave() const
{
    return CurrentPlayerSave;
}

const TArray<FUserAccount>& UBikeLoginInstanceSubsystem::GetAllAccounts() const
{
    return AccountDatabase->UserAccounts;
}

TArray<FString> UBikeLoginInstanceSubsystem::GetAllAccountNames() const
{
    TArray<FString> names;

    for (auto & x : AccountDatabase->UserAccounts)
    {
        names.Add(x.PlayerName);
    }
    
    return names;
}

FString UBikeLoginInstanceSubsystem::GetCurrentPlayerName() const
{
    return CurrentPlayerAccount.PlayerName;
}

const TArray<FUserAccount> UBikeLoginInstanceSubsystem::GetTopTenAccounts() const
{
    // this is so ineffecient
    TArray<FUserAccount> TopTenArray;
    TopTenArray.SetNum(10);

    // Find where this account belongs
    for (int i = 0; i < FMath::Min(AccountDatabase->UserAccounts.Num(),10); i++)
    {
        TopTenArray[i] = AccountDatabase->UserAccounts[i];
    }
    
    return TopTenArray;
}

const FUserAccount UBikeLoginInstanceSubsystem::GetAccountByRank(int Rank) const
{
    // ADD ERROR PREVENTION for out of bounds access
    if (Rank - 1 >= AccountDatabase->UserAccounts.Num())
    {
        FUserAccount Error;
        Error.PlayerName = "Error";

        return Error;
    }

    // -1 to account for 0
    return AccountDatabase->UserAccounts[Rank-1];
}

void UBikeLoginInstanceSubsystem::SortAccounts()
{
    AccountDatabase->UserAccounts.Sort([](const FUserAccount& acc1, const FUserAccount& acc2) {return  acc1.HighScore > acc2.HighScore;});

    for (int i = 0; i < AccountDatabase->UserAccounts.Num(); i++)
    {
        AccountDatabase->UserAccounts[i].CurrentRank = i + 1; // +1 to account for 0
    }
}

void UBikeLoginInstanceSubsystem::SetDeviceReconnection(FDeviceReconnection Reconnection)
{
    AccountDatabase->DeviceReconnection = Reconnection;
}

FDeviceReconnection UBikeLoginInstanceSubsystem::GetDeviceReconnection() const
{
    return AccountDatabase->DeviceReconnection;
}

bool UBikeLoginInstanceSubsystem::GetCurrentPlayerTutorialState() const
{
    return CurrentPlayerSave->TutorialCompleted;
}

void UBikeLoginInstanceSubsystem::SetCurrentPlayerTutorialState(bool NewState)
{
    CurrentPlayerSave->TutorialCompleted = NewState;
}

FString UBikeLoginInstanceSubsystem::RandomAdjective()
{
    if (Adjectives.Num() == 0)
    {
        return TEXT("");
    }

    const int32 RandomIndex = FMath::RandRange(0, Adjectives.Num() - 1);

    return Adjectives[RandomIndex];
}

FString UBikeLoginInstanceSubsystem::RandomDinosaur()
{
    if (Dinosaurs.Num() == 0)
    {
        return TEXT("");
    }

    const int32 RandomIndex = FMath::RandRange(0, Dinosaurs.Num() - 1);

    return Dinosaurs[RandomIndex];
}

bool UBikeLoginInstanceSubsystem::LoadAdjectives()
{
    FString FilePath = FPaths::ProjectDir() + TEXT("Content/DinoNames/Adjectives.txt");

    if (FFileHelper::LoadFileToStringArray(Adjectives, *FilePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("Loaded %d adjectives"), Adjectives.Num());
        return true;
    }

    return false;
}

bool UBikeLoginInstanceSubsystem::LoadDinosaurs()
{
    FString FilePath = FPaths::ProjectDir() + TEXT("Content/DinoNames/Dinosaurs.txt");

    if (FFileHelper::LoadFileToStringArray(Dinosaurs, *FilePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("Loaded %d Dinosaurs"), Dinosaurs.Num());
        return true;
    }

    return false;
}

void UBikeLoginInstanceSubsystem::LoadAccounts()
{
    const FString SlotName = TEXT("AccountDatabase");

    if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
    {
        AccountDatabase = Cast<UBikeProjectSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
    }
    else
    {
        AccountDatabase = Cast<UBikeProjectSaveGame>(UGameplayStatics::CreateSaveGameObject(UBikeProjectSaveGame::StaticClass()));
        SaveAccounts();
    }
}

bool UBikeLoginInstanceSubsystem::CheckForExistingAccountByUsername(const FString& Username)
{
    return AccountDatabase->UserAccounts.ContainsByPredicate([&Username](const FUserAccount& User) {return User.PlayerName == Username; });
}
