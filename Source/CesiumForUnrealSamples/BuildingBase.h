// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "BuildingBase.generated.h"

UCLASS()
class CESIUMFORUNREALSAMPLES_API ABuildingBase : public AActor
{
	GENERATED_BODY()
	
public:	
	ABuildingBase();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Root")
	USceneComponent* Root;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Foundation")
	UStaticMeshComponent* Foundation;


	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector LocationOffset;
};
