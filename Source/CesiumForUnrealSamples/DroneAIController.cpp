// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "DroneAIController.h"
#include "Perception/AISenseConfig_Sight.h"

ADroneAIController::ADroneAIController()
{
    BehaviorTreeComponent = CreateDefaultSubobject<UBehaviorTreeComponent>(TEXT("BehaviorTreeComp"));
    BlackboardComponent = CreateDefaultSubobject<UBlackboardComponent>(TEXT("BlackboardComp"));
    AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComp"));

    UAISenseConfig_Sight* SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
    if (SightConfig)
    {
        SightConfig->SightRadius = 2000.0f; 
        SightConfig->LoseSightRadius = 2200.0f; 
        SightConfig->PeripheralVisionAngleDegrees = 60.0f; 
        SightConfig->DetectionByAffiliation.bDetectEnemies = true;
        SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
        SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

        AIPerceptionComponent->ConfigureSense(*SightConfig);
        AIPerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation()); 
    }
    //AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &AMyAIController::OnTargetPerceptionUpdated);
}

void ADroneAIController::BeginPlay()
{
    Super::BeginPlay();

}

void ADroneAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (ADronePawn* Drone = Cast<ADronePawn>(InPawn))
    {
        if (Drone->BehaviorTree)
        {
            if (Drone->BehaviorTree->BlackboardAsset)
            {
                BlackboardComponent->InitializeBlackboard(*(Drone->BehaviorTree->BlackboardAsset));
            }
            BehaviorTreeComponent->StartTree(*(Drone->BehaviorTree));
        }
    }
}

void ADroneAIController::SetTarget(UBlackboardComponent* InBlackBoard,const FName& Key, UObject* Target)
{
    if (IsValid(InBlackBoard))
    {
        InBlackBoard->SetValueAsObject(Key,Target);
    }
}

