// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "NiagaraComponent.h"
#include "FireActor.generated.h"

//UENUM(BlueprintType)
//enum class FireLevel:uint8
//{
//	Melee,
//	Middle,
//	Serious
//};

UCLASS()
class CESIUMFORUNREALSAMPLES_API AFireActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AFireActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Root")
	USceneComponent* Root;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	UStaticMeshComponent* StaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Niagara")
	UNiagaraComponent* Fire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	USphereComponent* SphereCollision;

public:	
	virtual void Tick(float DeltaTime) override;

};
