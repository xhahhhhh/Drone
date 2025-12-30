// Copyright 2020-2021 CesiumGS, Inc. and Contributors


#include "DronePawn.h"

// Sets default values
ADronePawn::ADronePawn()
{
	PrimaryActorTick.bCanEverTick = true;
	CurrentTime = 0.0f;
	TotalOrbitTime = 0.0f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	DroneSkeMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("StaticMesh"));
	DroneSkeMesh->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);

	Widget = CreateDefaultSubobject<UWidgetComponent>(TEXT("Widget"));
	Widget->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);

	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	DetectionSphere->SetSphereRadius(DetectionRadius);
	DetectionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	SceneCaptureComponent2D = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCaptureComponent2D"));
	SceneCaptureComponent2D->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);

	FloatingPawnMovement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("FloatingMovementComponent"));
}


void ADronePawn::BeginPlay()
{
	Super::BeginPlay();
	/*InitializeOrbitData();

	if (OrbitData.Num() > 0)
	{
		const auto& First = OrbitData[0];
		FVector StartLoc = FVector(First.x, First.y, First.z) * PositionScale;
		SetActorLocation(StartLoc);
	}*/

	DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &ADronePawn::OnDetectionSphereBeginOverlap);
	DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &ADronePawn::OnDetectionSphereEndOverlap);
}


void ADronePawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	//UpdateLocation(DeltaTime);
	//RecordLocationPerFrame(DeltaTime);

	// 更新冷却时间
	if (TimeSinceLastFire < FireCooldown)
	{
		TimeSinceLastFire += DeltaTime;
	}

	// 如果正在瞄准，更新目标检测和锁定
	if (bIsTargeting)
	{
		// UpdateTargetDetection(DeltaTime);

		AcquireTarget();
		UpdateLockProgress(DeltaTime);
	}

	// 更新当前目标信息
	if (CurrentTarget.TargetActor && CurrentTarget.bIsValid)
	{
		CurrentTarget.TargetLocation = CurrentTarget.TargetActor->GetActorLocation();
		CurrentTarget.Distance = FVector::Distance(GetActorLocation(), CurrentTarget.TargetLocation);
		FireMissile();
	}

	// 调试显示
	if (bShowDebugInfo)
	{
		DrawDebugInfo();
	}

}

void ADronePawn::UpdateLocation(float DeltaTime)
{
	if (CanMove)
	{
		CurrentTime += DeltaTime * 20;
		if (CurrentTime > TotalOrbitTime)
		{
			CurrentTime -= TotalOrbitTime;
		}
		FVector NewLocation = GetInterpolatedLocation(CurrentTime);
		FVector NewVelocity = GetInterpolatedVelocity(CurrentTime);
		SetActorLocation(NewLocation);
	}
	if (FMath::IsWithinInclusive(GetActorLocation().Z, DroneEndLocZ - 10, DroneEndLocZ + 20) && IsMissileLaunched == false)
	{
		CanMove = false;
		IsMissileLaunched = true;
		LaunchMissile(CanLaunchMissile);
	}

	if (IsMissileLaunched && (GetActorLocation().Z <= (DroneStartLocZ + 30.f)))
	{
		Destroy();
	}
}

void ADronePawn::RecordLocationPerFrame(float DeltaTime)
{
	FMoveframe NewFrame;

	NewFrame.PerFrame = DeltaTime;

	AActor* OwnerActor = GetOwner();

	if (OwnerActor)
	{
		NewFrame.Location = OwnerActor->GetActorLocation();
		NewFrame.Rotation = OwnerActor->GetActorRotation();
	}

	MoveFrames.Add(NewFrame);

}

FString ADronePawn::ConvertMoveFrameToJson()
{
	FString OutputString;
	TSharedRef<TJsonWriter<>> JsonWriter = TJsonWriterFactory<>::Create(&OutputString);

	JsonWriter->WriteObjectStart();

	JsonWriter->WriteValue("Timestamp", FDateTime::Now().ToString());
	JsonWriter->WriteValue("Drone_Name", DroneID);
	JsonWriter->WriteValue("Totalframes", MoveFrames.Num());

	JsonWriter->WriteArrayStart("Movement_PerLoc");

	for (const FMoveframe& Frame : MoveFrames)
	{
		JsonWriter->WriteObjectStart();

		JsonWriter->WriteValue("time", Frame.PerFrame);

		JsonWriter->WriteObjectStart("Location");
		JsonWriter->WriteValue("x", Frame.Location.X);
		JsonWriter->WriteValue("y", Frame.Location.Y);
		JsonWriter->WriteValue("z", Frame.Location.Z);
		JsonWriter->WriteObjectEnd();

		JsonWriter->WriteObjectStart("Rotation");
		JsonWriter->WriteValue("Pitch", Frame.Rotation.Pitch);
		JsonWriter->WriteValue("Yaw", Frame.Rotation.Yaw);
		JsonWriter->WriteValue("Roll", Frame.Rotation.Roll);
		JsonWriter->WriteObjectEnd();

		JsonWriter->WriteObjectEnd();
	}

	JsonWriter->WriteArrayEnd();
	JsonWriter->WriteObjectEnd();

	JsonWriter->Close();

	return OutputString;
}

void ADronePawn::SaveJsonToDir()
{
	FString JsonString = ConvertMoveFrameToJson();

	FString DirPath = FPaths::ProjectDir() + TEXT("Json/SaveDroneRoute/");
	FString FileName = FString::Printf(TEXT("MoveRoute_%s_%s.json"), *DroneID, *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FString SavePath = DirPath + FileName;

	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.DirectoryExists(*DirPath))
	{
		PlatformFile.CreateDirectoryTree(*DirPath);
	}

	FFileHelper::SaveStringToFile(JsonString, *SavePath, FFileHelper::EEncodingOptions::AutoDetect);


}

void ADronePawn::StopRecordingAndSave()
{
	SaveJsonToDir();

	MoveFrames.Empty();

}

void ADronePawn::LaunchMissile(bool Cond)
{
	if (MissileCount <= 0)return;
	UWorld* world = GetWorld();
	if (world && Cond)
	{
		MissileCount -= 1;
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = nullptr;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

		AMissileActor* Missile = world->SpawnActor<AMissileActor>(
			MissileClass,
			GetActorLocation(),
			GetActorRotation(),
			SpawnParams
		);

		MissileLaunched = true;
	}
}

void ADronePawn::InitializeOrbitData()
{
	OrbitData.Empty();
	/* OrbitData.Add({ 0, 188486.592129, 372621.797041, 500, 0, 0, 0 });
	 OrbitData.Add({ 60, 191934.329295, 382507.036469, 500, 57.462286, 164.753990, 0 });
	 OrbitData.Add({ 120, 194842.121842, 391065.226175, 500, 48.463209, 142.636495, 0 });
	 OrbitData.Add({ 180, 198555.955713, 402109.058517, 500, 61.897231, 184.063872, 0 });*/
	if (OrbitDataTable)
	{
		//UE_LOG(LogTemp, Log, TEXT("OrbitDataTable Valid"));
		TArray<FOrbitData*> Rows;
		OrbitDataTable->GetAllRows<FOrbitData>(TEXT("InitializeOrbitData"), Rows);
		//UE_LOG(LogTemp, Log, TEXT("Rows Num: %d"), Rows.Num());
		for (const FOrbitData* Row : Rows)
		{
			if (Row)
			{
				/* UE_LOG(LogTemp, Log, TEXT("Time: %f, X: %f, Y: %f, Z: %f, Vx: %f, Vy: %f, Vz: %f"),
					 Row->time, Row->x, Row->y, Row->z, Row->Vx, Row->Vy, Row->Vz);*/
				OrbitData.Add(*Row);
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Row is nullptr"));
			}
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("OrbitDataTable is nullptr"));
	}


	if (OrbitData.Num() > 0)
	{
		TotalOrbitTime = OrbitData.Last().time;
		UE_LOG(LogTemp, Warning, TEXT("TotalOrbitTime: %f"), TotalOrbitTime);
	}
}

FVector ADronePawn::GetInterpolatedLocation(float InCurrentTime) const
{
	if (OrbitData.Num() < 2)
	{
		// UE_LOG(LogTemp, Warning, TEXT("OrbitData is not loaded or has insufficient points."));
		return FVector::ZeroVector;
	}

	if (InCurrentTime < OrbitData[0].time)
	{
		return FVector(OrbitData[0].x, OrbitData[0].y, OrbitData[0].z) * PositionScale;
	}
	if (InCurrentTime > OrbitData.Last().time)
	{
		return FVector(OrbitData.Last().x, OrbitData.Last().y, OrbitData.Last().z) * PositionScale;
	}

	int32 Index = 0;
	for (; Index < OrbitData.Num() - 1; Index++)
	{
		if (InCurrentTime >= OrbitData[Index].time && InCurrentTime <= OrbitData[Index + 1].time)
		{
			break;
		}
	}

	const FOrbitData& Start = OrbitData[Index];
	const FOrbitData& End = OrbitData[Index + 1];
	float Alpha = (InCurrentTime - Start.time) / (End.time - Start.time);

	float X = FMath::Lerp(Start.x, End.x, Alpha);
	float Y = FMath::Lerp(Start.y, End.y, Alpha);
	float Z = FMath::Lerp(Start.z, End.z, Alpha);

	return FVector(X, Y, Z) * PositionScale;
}

FVector ADronePawn::GetInterpolatedVelocity(float InCurrentTime) const
{
	if (OrbitData.Num() < 2)
	{
		//UE_LOG(LogTemp, Warning, TEXT("OrbitData is not loaded or has insufficient points."));
		return FVector::ZeroVector;
	}

	if (InCurrentTime < OrbitData[0].time)
	{
		return FVector(OrbitData[0].Vx, OrbitData[0].Vy, OrbitData[0].Vz);
	}
	if (InCurrentTime > OrbitData.Last().time)
	{
		return FVector(OrbitData.Last().Vx, OrbitData.Last().Vy, OrbitData.Last().Vz);
	}

	int32 Index = 0;
	for (; Index < OrbitData.Num() - 1; Index++)
	{
		if (InCurrentTime >= OrbitData[Index].time && InCurrentTime <= OrbitData[Index + 1].time)
		{
			break;
		}
	}

	const FOrbitData& Start = OrbitData[Index];
	const FOrbitData& End = OrbitData[Index + 1];
	float Alpha = (InCurrentTime - Start.time) / (End.time - Start.time);

	float Vx = FMath::Lerp(Start.Vx, End.Vx, Alpha);
	float Vy = FMath::Lerp(Start.Vy, End.Vy, Alpha);
	float Vz = FMath::Lerp(Start.Vz, End.Vz, Alpha);

	return FVector(Vx, Vy, Vz);
}

void ADronePawn::OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 检查新进入的目标是否有效
	if (IsTargetValid(OtherActor))
	{
		FTargetInfo NewTarget;
		NewTarget.TargetActor = OtherActor;
		NewTarget.TargetLocation = OtherActor->GetActorLocation();
		NewTarget.Distance = FVector::Distance(GetActorLocation(), NewTarget.TargetLocation);
		NewTarget.bIsValid = true;

		PotentialTargets.Add(NewTarget);

		if (bShowDebugInfo)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green,
				FString::Printf(TEXT("Target detected: %s"), *OtherActor->GetName()));
		}
	}
}

void ADronePawn::OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	// 从潜在目标列表中移除
	for (int32 i = PotentialTargets.Num() - 1; i >= 0; i--)
	{
		if (PotentialTargets[i].TargetActor == OtherActor)
		{
			PotentialTargets.RemoveAt(i);

			if (bShowDebugInfo)
			{
				GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow,
					FString::Printf(TEXT("Target lost: %s"), *OtherActor->GetName()));
			}
			break;
		}
	}

	// 如果当前锁定的目标离开范围，清除锁定
	if (CurrentTarget.TargetActor == OtherActor)
	{
		ClearTarget();
	}
}

void ADronePawn::StartTargeting()
{
	bIsTargeting = true;
	if (PotentialTargets.Num() <= 0 || CurrentTarget.TargetActor == nullptr)
		FindPotentialTargets();

	if (PotentialTargets.Num() > 0)
	{
		CurrentTargetIndex = 0;
		CurrentTarget = PotentialTargets[CurrentTargetIndex];
		CurrentLockState = ELockState::Acquiring;
	}

	UE_LOG(LogTemp, Warning, TEXT("Targeting system activated"));
}

void ADronePawn::StopTargeting()
{
	bIsTargeting = false;
	ClearTarget();
	UE_LOG(LogTemp, Warning, TEXT("Targeting system deactivated"));
}

void ADronePawn::CycleTarget(bool bNext)
{
	if (PotentialTargets.Num() == 0) return;

	if (bNext)
	{
		CurrentTargetIndex = (CurrentTargetIndex + 1) % PotentialTargets.Num();
	}
	else
	{
		CurrentTargetIndex = (CurrentTargetIndex - 1 + PotentialTargets.Num()) % PotentialTargets.Num();
	}

	CurrentTarget = PotentialTargets[CurrentTargetIndex];
	CurrentLockProgress = 0.0f;
	CurrentLockState = ELockState::Acquiring;

	if (bShowDebugInfo)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan,
			FString::Printf(TEXT("Cycled to target: %s"), *CurrentTarget.TargetActor->GetName()));
	}
}

void ADronePawn::FireMissile()
{
	// 检查冷却和导弹数量
	if (TimeSinceLastFire < FireCooldown || MissileCount <= 0)
	{
		// UE_LOG(LogTemp, Warning, TEXT("Weapon on cooldown"));
		return;
	}
	// UE_LOG(LogTemp, Warning, TEXT("FireMissile %d %d"),CurrentLockState,CurrentTarget.TargetActor==nullptr);
	// 检查锁定状态
	if (CurrentLockState != ELockState::Locked || !CurrentTarget.TargetActor)return;


	// 生成导弹
	FTransform SpawnTransform;
	if (DroneSkeMesh->DoesSocketExist(MuzzleSocketName))
	{
		SpawnTransform = DroneSkeMesh->GetSocketTransform(MuzzleSocketName);
	}
	else
	{
		SpawnTransform = GetActorTransform();
	}

	SpawnMissile(SpawnTransform);

	// 更新状态
	MissileCount -= 1;
	TimeSinceLastFire = 0.0f;

	// 发射后重置锁定进度（可选）
	CurrentLockProgress = 0.0f;
	CurrentLockState = ELockState::Acquiring;

	//UE_LOG(LogTemp, Warning, TEXT("Missile fired! Remaining: %d"), MissileCount);
}

bool ADronePawn::AcquireTarget()
{
	// UE_LOG(LogTemp, Warning, TEXT("Acquiring target : %d"),PotentialTargets.Num());
	if (PotentialTargets.Num() > 0)
	{
		CurrentTarget = PotentialTargets[0];
		CurrentTargetIndex = 0;
		CurrentLockState = ELockState::Acquiring;
		return true;
	}
	return false;
}

void ADronePawn::ClearTarget()
{
	CurrentTarget.TargetActor = nullptr;
	CurrentTarget.bIsValid = false;
	CurrentLockProgress = 0.0f;
	CurrentLockState = ELockState::Unlocked;
}

FTargetInfo ADronePawn::GetCurrentTargetInfo() const
{
	return CurrentTarget;
}

void ADronePawn::UpdateTargetDetection(float DeltaTime)
{
	// 移除无效目标
	for (int32 i = PotentialTargets.Num() - 1; i >= 0; i--)
	{
		if (!IsTargetValid(PotentialTargets[i].TargetActor) ||
			!IsTargetInSight(PotentialTargets[i].TargetActor))
		{
			PotentialTargets.RemoveAt(i);
		}
	}

	// 如果当前目标无效，清除锁定
	if (CurrentTarget.TargetActor &&
		(!IsTargetValid(CurrentTarget.TargetActor) || !IsTargetInSight(CurrentTarget.TargetActor)))
	{
		ClearTarget();
		CurrentLockState = ELockState::Lost;
	}

	// 如果没有目标但还有潜在目标，选择第一个
	if (!CurrentTarget.TargetActor && PotentialTargets.Num() > 0)
	{
		CurrentTargetIndex = 0;
		CurrentTarget = PotentialTargets[CurrentTargetIndex];
		CurrentLockState = ELockState::Acquiring;
	}
}

void ADronePawn::UpdateLockProgress(float DeltaTime)
{
	// UE_LOG(LogTemp, Warning, TEXT("updateLockProgress %d %d"),CurrentLockState,CurrentTarget.TargetActor==nullptr);
	if (CurrentLockState == ELockState::Acquiring && CurrentTarget.TargetActor)
	{
		// UE_LOG(LogTemp, Warning, TEXT("updateLockProgress"));
		// 检查目标是否在视野内
		if (IsTargetInSight(CurrentTarget.TargetActor))
		{
			CurrentLockProgress += DeltaTime / LockOnTime;

			if (CurrentLockProgress >= 1.0f)
			{
				CurrentLockState = ELockState::Locked;
				CurrentLockProgress = 1.0f;

				if (bShowDebugInfo)
				{
					GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red,
						FString::Printf(TEXT("Target Locked: %s"), *CurrentTarget.TargetActor->GetName()));
				}
			}
		}
		else
		{
			// 目标离开视野，减少锁定进度
			CurrentLockProgress = FMath::Max(0.0f, CurrentLockProgress - DeltaTime);
		}
	}
	else if (CurrentLockState == ELockState::Locked && CurrentTarget.TargetActor)
	{
		// 维持锁定状态检查
		if (!IsTargetInSight(CurrentTarget.TargetActor))
		{
			CurrentLockState = ELockState::Lost;
			CurrentLockProgress = 0.0f;

			if (bShowDebugInfo)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Orange, TEXT("Target Lost"));
			}
		}
	}
}

void ADronePawn::FindPotentialTargets()
{
	UWorld* World = GetWorld();
	if (!World) return;

	PotentialTargets.Empty();

	// 查找所有带有"Target"标签的Actor
	TArray<AActor*> FoundTargets;
	UGameplayStatics::GetAllActorsWithTag(World, FName("Target"), FoundTargets);

	for (AActor* Target : FoundTargets)
	{
		if (IsTargetValid(Target))
		{
			FTargetInfo TargetInfo;
			TargetInfo.TargetActor = Target;
			TargetInfo.TargetLocation = Target->GetActorLocation();
			TargetInfo.Distance = FVector::Distance(GetActorLocation(), TargetInfo.TargetLocation);
			TargetInfo.bIsValid = true;

			PotentialTargets.Add(TargetInfo);

			UE_LOG(LogTemp, Warning, TEXT("Found target: %s at distance: %.0f"),
				*Target->GetName(), TargetInfo.Distance);
		}
	}

	// 如果没有找到标签目标，查找名称包含"Target"或"Cube"的Actor
	if (PotentialTargets.Num() == 0)
	{
		// for (TIterator<AActor> It(World); It; ++It)
		// {
		//     AActor* Actor = *It;
		//     if (Actor && Actor != this && 
		//         (Actor->GetName().Contains("Target") || Actor->GetName().Contains("Cube")))
		//     {
		//         if (IsTargetValid(Actor))
		//         {
		//             FTargetInfo TargetInfo;
		//             TargetInfo.TargetActor = Actor;
		//             TargetInfo.TargetLocation = Actor->GetActorLocation();
		//             TargetInfo.Distance = FVector::Distance(GetActorLocation(), TargetInfo.TargetLocation);
		//             TargetInfo.bIsValid = true;
		//             
		//             PotentialTargets.Add(TargetInfo);
		//             
		//             UE_LOG(LogTemp, Warning, TEXT("Found target by name: %s"), *Actor->GetName());
		//             break; // 只取第一个找到的
		//         }
		//     }
		// }
	}
}



bool ADronePawn::IsTargetValid(AActor* Target) const
{
	if (!Target) return false;

	// 检查目标是否有特定标签或接口
	// 例如：return Target->ActorHasTag("Targetable");

	// 简单实现：排除自己和非敌对人类
	if (Target == this || Target == GetOwner()) return false;

	// 这里可以添加更多有效性检查
	return true;
}

bool ADronePawn::IsTargetInSight(AActor* Target) const
{
	if (!Target) return false;

	FVector StartLocation = GetActorLocation();
	FVector TargetLocation = Target->GetActorLocation();
	FVector DirectionToTarget = (TargetLocation - StartLocation).GetSafeNormal();
	FVector ForwardVector = GetActorForwardVector();

	// 角度检查
	float DotProduct = FVector::DotProduct(ForwardVector, DirectionToTarget);
	float Angle = FMath::Acos(DotProduct) * (180.0f / PI);

	if (Angle > MaxLockAngle)
	{
		UE_LOG(LogTemp, Warning, TEXT("目标不在视野锥形范围内"));
		return false; // 目标不在视野锥形范围内
	}

	// 视线检查（无遮挡）
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(GetOwner());

	if (GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, TargetLocation, ECC_Visibility, QueryParams))
	{
		if (HitResult.GetActor() != Target)
		{
			return false; // 有障碍物遮挡
		}
	}

	return true;
}

void ADronePawn::SpawnMissile(const FTransform& SpawnTransform)
{
	if (!MissileClass) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	AMissileActor* Missile = GetWorld()->SpawnActor<AMissileActor>(MissileClass, SpawnTransform, SpawnParams);

	if (Missile && CurrentTarget.TargetActor)
	{
		FVector Dir = CurrentTarget.TargetActor->GetActorLocation() - Missile->GetActorLocation();

		Missile->SetActorRotation(Dir.Rotation());
		// 初始化导弹目标
		Missile->SetTarget(CurrentTarget.TargetActor);
	}
}

void ADronePawn::DrawDebugInfo()
{
	FVector Location = GetActorLocation();

	// 绘制检测范围
	DrawDebugSphere(GetWorld(), Location, DetectionRadius, 12, FColor::Green, false, -1.0f, 0, 2.0f);

	// 绘制视野锥形
	float ConeLength = DetectionRadius * 0.8f;
	DrawDebugCone(GetWorld(), Location, GetActorForwardVector(), ConeLength,
		FMath::DegreesToRadians(MaxLockAngle), FMath::DegreesToRadians(MaxLockAngle),
		12, FColor::Blue, false, -1.0f, 0, 2.0f);

	// 绘制当前目标
	if (CurrentTarget.TargetActor)
	{
		FVector TargetLocation = CurrentTarget.TargetActor->GetActorLocation();
		FColor LineColor = FColor::Red;

		switch (CurrentLockState)
		{
		case ELockState::Acquiring:
			LineColor = FColor::Yellow;
			break;
		case ELockState::Locked:
			LineColor = FColor::Red;
			break;
		case ELockState::Lost:
			LineColor = FColor::Orange;
			break;
		}

		DrawDebugLine(GetWorld(), Location, TargetLocation, LineColor, false, -1.0f, 0, 5.0f);

		// 在目标上方显示锁定进度
		FVector TextLocation = TargetLocation + FVector(0, 0, 200.0f);
		FString DebugText = FString::Printf(TEXT("Lock: %.1f%%"), CurrentLockProgress * 100.0f);
		DrawDebugString(GetWorld(), TextLocation, DebugText, nullptr, FColor::White, 0.0f, true);
	}

	// 在屏幕上显示状态信息
	FString StateText = FString::Printf(TEXT("State: %s\nTargets: %d\nMissiles: %d"),
		*UEnum::GetValueAsString(CurrentLockState), PotentialTargets.Num(), MissileCount);

	GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::White, StateText);
}
