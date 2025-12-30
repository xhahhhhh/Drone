// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "MissileActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AMissileActor::AMissileActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetupAttachment(RootComponent);

	MissileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MissileMesh"));
	MissileMesh->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("MissileHandCollision"));
	SphereComponent->bEditableWhenInherited = true;
	//CollisionComponent->CanEditChange();
	SphereComponent->InitSphereRadius(3.f);
	SphereComponent->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	SphereComponent->SetCollisionProfileName(TEXT("OverlapFire"));

	MissileComponent = CreateDefaultSubobject<UMissileComponent>(TEXT("MissileComponent"));

	//SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &AMissileActor::OnSphereOverlap);
}

void AMissileActor::BeginPlay()
{
	Super::BeginPlay();
}

void AMissileActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMissileActor::SetTarget(AActor* Target)
{
	MissileComponent->InitializeMissile(Target);
}

AActor* AMissileActor::GetTargetFire() const
{
	AActor* FoundActor;

	if (TargetFire)
	{
		FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), TargetFire);
		return FoundActor;
	}
	return NULL;
}

//void AMissileActor::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
//{
//	if (!OtherActor || OtherActor == GetOwner()) return;
//	if (OtherActor && OtherActor->IsA<AFireActor>())
//	{
//		FVector Location = OtherActor->GetActorLocation();
//		FRotator Rotation = OtherActor->GetActorRotation();
//		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),Effect,Location,Rotation,EffectScale,true,true,ENCPoolMethod::AutoRelease);
//		const FLatentActionInfo LatentInfo(0, FMath::Rand(), TEXT("DelayFinish"), this);
//		UKismetSystemLibrary::Delay(this, 2.f, LatentInfo);
//		Destroy();
//		OtherActor->Destroy();
//	}
//}

//void AMissileActor::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 otherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
//{
//	if (!OtherActor || OtherActor == GetOwner()) return;
//	if (OtherActor)
//	{
//		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Effect, OtherActor->GetActorLocation(), OtherActor->GetActorRotation(), EffectScale, true, true, ENCPoolMethod::AutoRelease);
//		//GetWorld()->GetTimerManager().SetTimer(DelayTimerHandle,OtherActor->Destroy(), 5.f, false);
//		Destroy();
//		//OtherActor->Destroy();
//	}
//
//}

//void AMissileActor::FlyToTarget(AActor* Target)
//{
//	if (!ProjectileComponent || !Target)
//	{
//		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red,TEXT("No Target In World"));
//		return;
//	}
//	ProjectileComponent->bIsHomingProjectile = true;
//	ProjectileComponent->HomingTargetComponent = Cast<UStaticMeshComponent>(Target->GetComponentByClass(UStaticMeshComponent::StaticClass()));
//	//AActor* TargetActor = Target->GetOwner();
//	//FVector Direction = (TargetActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
//	//ProjectileComponent->Velocity = Direction * Speed;
//}

