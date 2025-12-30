// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DronePawn.h"
#include "DroneSpawner.generated.h"

UCLASS()
class CESIUMFORUNREALSAMPLES_API ADroneSpawner : public AActor
{
	GENERATED_BODY()
	
public:	

	ADroneSpawner();

protected:

	virtual void BeginPlay() override;

public:	

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, Category = "DroneProperties")
	TArray<TSubclassOf<ADronePawn>> DroneClass;

	UFUNCTION(BlueprintCallable,Category = "DroneProperties")
	void SpawnDrone(int32 DroneIndex);

};
