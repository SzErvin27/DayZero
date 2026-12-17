#include "EOSLoginAsync.h"

#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "GameFramework/OnlineReplStructs.h"
#include "GameFramework/PlayerState.h"

UEOSLoginAsync* UEOSLoginAsync::EOSLogin(
    APlayerController* PlayerController)
{
    UEOSLoginAsync* Node = NewObject<UEOSLoginAsync>();
    Node->Controller = PlayerController;

    if (IsValid(PlayerController))
    {
        Node->RegisterWithGameInstance(PlayerController);
    }

    return Node;
}

void UEOSLoginAsync::Activate()
{
    if (!IsValid(Controller) || !Controller->GetWorld())
    {
        Finish(false, TEXT("Invalid Player Controller or World."));
        return;
    }

    ULocalPlayer* LocalPlayer = Controller->GetLocalPlayer();
    if (!LocalPlayer)
    {
        Finish(false, TEXT("Player Controller has no local player."));
        return;
    }

    LocalUserNum = LocalPlayer->GetControllerId();

    IOnlineSubsystem* Subsystem =
        Online::GetSubsystem(Controller->GetWorld());

    if (!Subsystem || Subsystem->GetSubsystemName() != FName(TEXT("EOS")))
    {
        Finish(false, TEXT("EOS is not the active online subsystem."));
        return;
    }

    Identity = Subsystem->GetIdentityInterface();
    if (!Identity.IsValid())
    {
        Finish(false, TEXT("EOS Identity interface is unavailable."));
        return;
    }

    if (Identity->GetLoginStatus(LocalUserNum) == ELoginStatus::LoggedIn)
    {
        Finish(true, TEXT(""));
        return;
    }

    LoginHandle = Identity->AddOnLoginCompleteDelegate_Handle(
        LocalUserNum,
        FOnLoginCompleteDelegate::CreateUObject(
            this, &UEOSLoginAsync::HandleLoginComplete));

    FOnlineAccountCredentials Credentials;
    Credentials.Type = TEXT("accountportal");
    Credentials.Id = TEXT("");
    Credentials.Token = TEXT("");

    if (!Identity->Login(LocalUserNum, Credentials))
    {
        Finish(false, TEXT("EOS could not start the login request."));
    }
}

void UEOSLoginAsync::HandleLoginComplete(
    int32 UserNum,
    bool bSuccess,
    const FUniqueNetId& UserId,
    const FString& Error)
{
    if (UserNum == LocalUserNum)
    {
        Finish(bSuccess, Error);
    }
}

void UEOSLoginAsync::ClearLoginDelegate()
{
    if (Identity.IsValid() && LoginHandle.IsValid())
    {
        Identity->ClearOnLoginCompleteDelegate_Handle(
            LocalUserNum, LoginHandle);
        LoginHandle.Reset();
    }
}

void UEOSLoginAsync::Finish(bool bSuccess, const FString& Error)
{
    if (bFinished)
    {
        return;
    }

    bFinished = true;
    ClearLoginDelegate();

    FString ResultError = Error;

    if (bSuccess)
    {
        ULocalPlayer* LocalPlayer = IsValid(Controller)
            ? Controller->GetLocalPlayer()
            : nullptr;

        APlayerState* PlayerState = IsValid(Controller)
            ? Controller->GetPlayerState<APlayerState>()
            : nullptr;

        FUniqueNetIdPtr NetId;

        if (Identity.IsValid())
        {
            NetId = Identity->GetUniquePlayerId(LocalUserNum);
        }

        if (!LocalPlayer || !IsValid(PlayerState))
        {
            bSuccess = false;
            ResultError = TEXT("LocalPlayer or PlayerState is missing.");
        }
        else if (!NetId.IsValid() || !NetId->IsValid())
        {
            bSuccess = false;
            ResultError = TEXT("EOS login returned an invalid UniqueNetId.");
        }
        else
        {
            FUniqueNetIdRepl ReplicatedId;
            ReplicatedId.SetUniqueNetId(NetId);

            LocalPlayer->SetCachedUniqueNetId(ReplicatedId);
            PlayerState->SetUniqueId(ReplicatedId);

            UE_LOG(
                LogTemp,
                Warning,
                TEXT("EOSLogin: IDs assigned. LocalPlayerValid=%d PlayerStateValid=%d"),
                LocalPlayer->GetCachedUniqueNetId().IsValid(),
                PlayerState->GetUniqueId().IsValid()
            );
        }
    }

    if (bSuccess)
    {
        OnSuccess.Broadcast(TEXT(""));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("EOSLogin failed: %s"), *ResultError);
        OnFailure.Broadcast(ResultError);
    }

    SetReadyToDestroy();
}

void UEOSLoginAsync::BeginDestroy()
{
    ClearLoginDelegate();
    Super::BeginDestroy();
}