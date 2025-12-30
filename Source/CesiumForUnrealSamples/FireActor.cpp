// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "FireActor.h"


AFireActor::AFireActor()
{
 		PrimaryActorTick.bCanEverTick = true;

		Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
		Root->SetupAttachment(RootComponent);

		StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
		StaticMesh->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform);

		Fire = CreateDefaultSubobject<UNiagaraComponent>("FireNiagara");
		Fire->AttachToComponent(StaticMesh,FAttachmentTransformRules::KeepRelativeTransform);

		SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
		SphereCollision->InitSphereRadius(150.f);
		SphereCollision->AttachToComponent(StaticMesh,FAttachmentTransformRules::KeepRelativeTransform);

}


void AFireActor::BeginPlay()
{
	Super::BeginPlay();
	
}

void AFireActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

