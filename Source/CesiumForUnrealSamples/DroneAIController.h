// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "DronePawn.h"
#include "DroneAIController.generated.h"

/**
 * 
 */
UCLASS()
class CESIUMFORUNREALSAMPLES_API ADroneAIController : public AAIController
{
	GENERATED_BODY()

public:
	ADroneAIController();

	virtual void BeginPlay() override;

	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIPerceptionComponent* AIPerceptionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UBehaviorTreeComponent* BehaviorTreeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UBlackboardComponent* BlackboardComponent;

	UFUNCTION(BlueprintCallable)
	void SetTarget(UBlackboardComponent* InBlackBoard,const FName& Key,UObject* Target);

};
