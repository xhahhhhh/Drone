// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "DroneSpawner.h"

// Sets default values
ADroneSpawner::ADroneSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

}

void ADroneSpawner::BeginPlay()
{
	Super::BeginPlay();
	
}

void ADroneSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ADroneSpawner::SpawnDrone(int32 DroneIndex)
{
	if (!DroneClass.Num()&&DroneIndex<0&&(DroneIndex>DroneClass.Num()-1))return;

	if (DroneClass.IsValidIndex(DroneIndex))
	{
		FVector SpawnLocation = GetActorLocation();
		FRotator SpawnRotation = GetActorRotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		TSubclassOf<ADronePawn> DroneToSpawn = DroneClass[DroneIndex];

		ADronePawn* NewDrone = GetWorld()->SpawnActor<ADronePawn>(DroneToSpawn, SpawnLocation, SpawnRotation, SpawnParams);
	}
	else
	{
		return;
	}
	
}


