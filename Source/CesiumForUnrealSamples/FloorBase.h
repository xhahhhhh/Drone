// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "FloorBase.generated.h"

UCLASS()
class CESIUMFORUNREALSAMPLES_API AFloorBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AFloorBase();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USceneComponent* Root;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* MainMesh;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	UStaticMeshComponent* FloorMesh;

	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "Attribute")
	FString FloorLayer;

	UFUNCTION(BlueprintCallable)
	void LerpTo(USceneComponent* Target, float MoveX, float MoveY, float MoveZ, float Alpha);

	UFUNCTION(BlueprintCallable)
	void LerpBack(USceneComponent* Target, float Alpha);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
