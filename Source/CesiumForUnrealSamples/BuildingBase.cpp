// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "BuildingBase.h"

// Sets default values
ABuildingBase::ABuildingBase()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetupAttachment(RootComponent);

	Foundation = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Foudnation"));
	Foundation->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform);
}

void ABuildingBase::BeginPlay()
{
	Super::BeginPlay();
	
}

void ABuildingBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

