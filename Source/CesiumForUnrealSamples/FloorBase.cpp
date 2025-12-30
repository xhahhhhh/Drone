// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "FloorBase.h"

// Sets default values
AFloorBase::AFloorBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetupAttachment(RootComponent);

	MainMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainMesh"));
	MainMesh->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);

	FloorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorMesh"));
	FloorMesh->AttachToComponent(MainMesh,FAttachmentTransformRules::KeepRelativeTransform);
}

void AFloorBase::LerpTo(USceneComponent* Target, float MoveX, float MoveY, float MoveZ, float Alpha)
{
	FVector StartPosition = Target->GetRelativeLocation();
	FVector EndPosition = FVector(StartPosition.X + MoveX, StartPosition.Y + MoveY, StartPosition.Z + MoveZ);
	Target->SetRelativeLocation(FMath::Lerp(StartPosition, EndPosition, Alpha));
}

void AFloorBase::LerpBack(USceneComponent* Target, float Alpha)
{
	Target->SetRelativeLocation(FMath::Lerp(Target->GetRelativeLocation(), MainMesh->GetRelativeLocation(), Alpha));
}

// Called when the game starts or when spawned
void AFloorBase::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AFloorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

