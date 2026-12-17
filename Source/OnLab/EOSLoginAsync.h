#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "EOSLoginAsync.generated.h"

class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FEOSLoginResult, FString, ErrorMessage);

UCLASS()
class UEOSLoginAsync : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable)
    FEOSLoginResult OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FEOSLoginResult OnFailure;

    UFUNCTION(BlueprintCallable, Category = "Online|EOS",
        meta = (BlueprintInternalUseOnly = "true",
            DisplayName = "EOS Login"))
    static UEOSLoginAsync* EOSLogin(APlayerController* PlayerController);

    virtual void Activate() override;
    virtual void BeginDestroy() override;

private:
    UPROPERTY()
    TObjectPtr<APlayerController> Controller;

    IOnlineIdentityPtr Identity;
    FDelegateHandle LoginHandle;
    int32 LocalUserNum = 0;
    bool bFinished = false;

    void HandleLoginComplete(
        int32 UserNum,
        bool bSuccess,
        const FUniqueNetId& UserId,
        const FString& Error);

    void Finish(bool bSuccess, const FString& Error);
    void ClearLoginDelegate();
};
