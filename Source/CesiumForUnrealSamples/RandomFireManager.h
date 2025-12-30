// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Templates/SubclassOf.h"
#include "FireActor.h"
#include "FloorBase.h"
#include "RandomFireManager.generated.h"

//UENUM(BlueprintType)
//enum class FireLevel:uint8
//{
//	Level1 UMETA(DisplayName = "Level1"),
//	Level2 UMETA(DisplayName = "Level2"),
//	Level3 UMETA(DisplayName = "Level3")
//};

UCLASS()
class CESIUMFORUNREALSAMPLES_API ARandomFireManager : public AActor
{
	GENERATED_BODY()
	
public:	
	ARandomFireManager();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, Category = "FireProperties")
	TArray<TSubclassOf<AFireActor>> FireToSpawn;

	UPROPERTY(EditAnywhere, Category = "FireProperties")
	TSubclassOf<AFloorBase> SpawnedType;

	UPROPERTY(EditAnywhere, Category = "FireProperties")
	TSubclassOf<AFireActor> FireType;


	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category = "FireProperties")
	TArray<AActor*> FireInScene;

	//UPROPERTY(EditAnywhere, Category = "FireProperties")
	//float SpawnRadius;

	TArray<AFloorBase*> CachedTargetActors;

	TArray<AFloorBase*> GetTargetActors() const;

	FTimerHandle ReserveFireTimerHandle;


	UFUNCTION(BlueprintCallable, Category = "Spawn")
	AActor* SpawnFire(AFloorBase* SpawnedActor,float OffsetX, float OffsetY);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	void SpawnOnRandomFloor(int NumberToSpawn, float OffsetX, float OffsetY);

	void ReserveFireInScene();

	void ClearFireInScene();

};
