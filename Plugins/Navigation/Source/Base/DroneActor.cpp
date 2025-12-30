// Fill out your copyright notice in the Description page of Project Settings.


#include "Base/DroneActor.h"

// Sets default values
ADroneActor::ADroneActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	PathPlanner = CreateDefaultSubobject<UUAVPathPlannerComponent>(TEXT("PathPlannerComponent"));



}

// Called when the game starts or when spawned
void ADroneActor::BeginPlay()
{
	Super::BeginPlay();
    PathPlanner->GridOrigin = GetActorLocation();
    //PathPlanner->GridSize = { 100,100,100 };
    //PathPlanner->CellSize = 100;
    PathPlanner->InitializeGrid();
    PathPlanner->SetObstaclesFromStaticMeshes(GetWorld());



    {//调试代码块
	    UE_LOG(LogTemp, Log, TEXT("Drone initialized at: %s"), *GetActorLocation().ToString());
	    UE_LOG(LogTemp, Log, TEXT("Grid Center: %s"), *PathPlanner->GridOrigin.ToString());
    
	    // 计算网格的世界边界用于调试
	    // 计算网格的世界边界用于调试
	    // 计算网格的世界边界用于调试
	    FVector MinBound = PathPlanner->GridOrigin - FVector(
            PathPlanner->GridSize.X * PathPlanner->CellSize * 0.5f,
            PathPlanner->GridSize.Y * PathPlanner->CellSize * 0.5f,
            PathPlanner->GridSize.Z * PathPlanner->CellSize * 0.5f
        );
	    FVector MaxBound = PathPlanner->GridOrigin + FVector(
            PathPlanner->GridSize.X * PathPlanner->CellSize * 0.5f,
            PathPlanner->GridSize.Y * PathPlanner->CellSize * 0.5f, 
            PathPlanner->GridSize.Z * PathPlanner->CellSize * 0.5f
        );
    
	    UE_LOG(LogTemp, Log, TEXT("Grid World Bounds: Min=%s, Max=%s"), 
               *MinBound.ToString(), *MaxBound.ToString());
    }
    isReady = true;

}

// Called every frame
void ADroneActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsMoving)
	{
		FollowPath(DeltaTime);
	}
}

void ADroneActor::MoveToLocation(const FVector& TargetLocation)
{
    
    FPathResult Result = PathPlanner->FindPath(GetActorLocation(), TargetLocation);

    if (Result.bSuccess)
    {
        CurrentPath = Result.PathPoints;
        CurrentPathIndex = 0;
        bIsMoving = true;
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to find path to target location"));
    }
}

void ADroneActor::FollowPath(float DeltaTime)
{
    
    if (CurrentPathIndex >= CurrentPath.Num())
    {
        bIsMoving = false;
        return;
    }

    FVector TargetPoint = CurrentPath[CurrentPathIndex];
    FVector Direction = (TargetPoint - GetActorLocation()).GetSafeNormal();
    FVector NewLocation = GetActorLocation() + Direction * MovementSpeed * DeltaTime;

    SetActorLocation(FMath::Lerp(GetActorLocation(), NewLocation,DeltaTime));

    if (FVector::Distance(GetActorLocation(), TargetPoint) <= PathPlanner->CellSize*FMath::Tan(45.f))
    {
        CurrentPathIndex++;
    }
}

