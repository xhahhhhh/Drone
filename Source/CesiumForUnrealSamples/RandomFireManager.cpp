// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "RandomFireManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
//#include "NavigationSystem.h"

// Sets default values
ARandomFireManager::ARandomFireManager()
{
	PrimaryActorTick.bCanEverTick = true;

}

void ARandomFireManager::BeginPlay()
{
	Super::BeginPlay();
	CachedTargetActors = GetTargetActors();
	//RandomSpawnFire();
	GetWorldTimerManager().SetTimer(ReserveFireTimerHandle, this, &ARandomFireManager::ReserveFireInScene, 60.f, true, 10.f);
}

void ARandomFireManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (ReserveFireTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReserveFireTimerHandle);
	}
}

void ARandomFireManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);


	if (FireInScene.Num() > 20)
	{
		ClearFireInScene();
	}
}


//获取场景内所有楼层
TArray<AFloorBase*> ARandomFireManager::GetTargetActors() const
{
	TArray<AActor*> FoundActors;
	TArray<AFloorBase*> FloorActors;

	if (SpawnedType)
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), SpawnedType, FoundActors);

		for (AActor* Actor : FoundActors)
		{
			if (AFloorBase* Floor = Cast<AFloorBase>(Actor))
			{
				FloorActors.Add(Floor);
				
			}
		}

	}

	return FloorActors;
}

//生成火源
AActor* ARandomFireManager::SpawnFire(AFloorBase* SpawnedActor,float OffsetX,float OffsetY)
{
	if (!FireToSpawn.Num())return nullptr;

	FVector ActorLocation = SpawnedActor->GetActorLocation();
	FVector SpawnLocation = FVector(ActorLocation.X + OffsetX,ActorLocation.Y+OffsetY,ActorLocation.Z);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 RandomIndex = FMath::RandRange(0, FireToSpawn.Num()-1);
	TSubclassOf<AFireActor> RandomFire = FireToSpawn[RandomIndex];

	AActor* FireActor = GetWorld()->SpawnActor<AActor>(RandomFire, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

	if (SpawnedActor && FireActor)
	{
		FireActor->AttachToActor(SpawnedActor, FAttachmentTransformRules::KeepWorldTransform);
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("None or error SpawnActor"));
	}
	return FireActor;
}

//随机楼层生成火源
void ARandomFireManager::SpawnOnRandomFloor(int NumberToSpawn, float OffsetX, float OffsetY)
{
	if (CachedTargetActors.Num() <= 0&&NumberToSpawn <=0)return;

	int32 ActualNumber = FMath::Min(1,NumberToSpawn);

	TArray <AFloorBase*> ShuffledFloors = CachedTargetActors;
	int32 RandomCount = FMath::RandRange(0, ShuffledFloors.Num()+1);
	//SpawnFire(ShuffledFloors[RandomCount]);
	for (int32 i = 1; i <= ActualNumber; i++)
	{
		AActor* NewActor = SpawnFire(ShuffledFloors[RandomCount], OffsetX, OffsetY);
		FireInScene.Add(NewActor);
	}
}

void ARandomFireManager::ReserveFireInScene()
{
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), FireType, FireInScene);
}

void ARandomFireManager::ClearFireInScene()
{
	FireInScene.Empty();
}

//void ARandomFireManager::RandomSpawnFire()
//{
//	
//	if (!FireToSpawn.Num())return;

	/*UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

	FNavLocation RandomLocation;
	if (Nav->GetRandomReachablePointInRadius(GetActorLocation(), SpawnRadius, RandomLocation))
	{
		FTransform SpawnTransform(RandomLocation.Location);
		int32 RandomIndex = FMath::RandRange(0, FireToSpawn.Num() - 1);
		TSubclassOf<ACharacter> RandomFire = FireToSpawn[RandomIndex];
		GetWorld()->SpawnActor<ACharacter>(RandomFire, SpawnTransform);
	}*/


