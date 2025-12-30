// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UAVPathPlannerComponent.h"
#include "DroneActor.generated.h"

UCLASS()
class NAVIGATION_API ADroneActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADroneActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	TArray<FVector> CurrentPath;
	int32 CurrentPathIndex = 0;
	TArray<FObstacle> ObstacleInScene;

	bool isReady = false;

	UPROPERTY(EditAnywhere, Category = "Speed")
	float MovementSpeed = 300.0f;
	bool bIsMoving = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UUAVPathPlannerComponent* PathPlanner;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComponent;

	UFUNCTION(BlueprintCallable, Category = "Path Following")
	void MoveToLocation(const FVector& TargetLocation);

	void FollowPath(float DeltaTime);
};
