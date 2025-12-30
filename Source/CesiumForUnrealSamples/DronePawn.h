// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "OrbitDataStruct.h"
#include "MissileActor.h"
#include "BehaviorTree/BehaviorTree.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "DronePawn.generated.h"

// 锁定状态
UENUM(BlueprintType)
enum class ELockState : uint8
{
	Unlocked,       // 未锁定
	Acquiring,      // 锁定中
	Locked,         // 已锁定
	Lost            // 目标丢失
};

// 目标信息
USTRUCT(BlueprintType)
struct FTargetInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	AActor* TargetActor = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	float LockProgress = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	float Distance = 0.0f;

	UPROPERTY(BlueprintReadWrite)
	bool bIsValid = false;
};

USTRUCT()
struct FMoveframe
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	float PerFrame = 0.f;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;
};

UCLASS()
class CESIUMFORUNREALSAMPLES_API ADronePawn : public APawn
{
	GENERATED_BODY()

public:

	ADronePawn();

protected:

	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USceneComponent* Root;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USkeletalMeshComponent* DroneSkeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USphereComponent* DetectionSphere;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UWidgetComponent* Widget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USceneCaptureComponent2D* SceneCaptureComponent2D;

	UPROPERTY(EditAnywhere, Category = "AI")
	UBehaviorTree* BehaviorTree;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UFloatingPawnMovement* FloatingPawnMovement;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Orbit")
	UDataTable* OrbitDataTable = nullptr;

	UPROPERTY(EditAnywhere, Category = "Orbit")
	float PositionScale = 1.0f;

	UPROPERTY(EditAnywhere)
	bool MissileLaunched;


	UFUNCTION(BlueprintCallable)
	void LaunchMissile(bool Cond);

	UPROPERTY(EditAnywhere, Category = "MissileProperties")
	int32 MissileCount;

	UPROPERTY(EditAnywhere,Category = "MissileProperties")
	TSubclassOf<AMissileActor> MissileClass;

private:
	void InitializeOrbitData(); // ��ʼ���������
	FVector GetInterpolatedLocation(float InCurrentTime) const;
	FVector GetInterpolatedVelocity(float InCurrentTime) const;

	TArray<FOrbitData> OrbitData;
	float CurrentTime;
	float TotalOrbitTime;

	TArray<FMoveframe> MoveFrames;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	FString DroneID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	bool CanMove = true;

	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "DroneProperties")
	float DroneStartLocZ;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	float DroneEndLocZ;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	bool CanLaunchMissile =true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	bool LaunchMissileButton =false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DroneProperties")
	bool IsMissileLaunched = false;

	UFUNCTION(BlueprintCallable)
	void UpdateLocation(float DeltaTime);

	void RecordLocationPerFrame(float DeltaTime);

	FString ConvertMoveFrameToJson();

	UFUNCTION(BlueprintCallable)
	void SaveJsonToDir();

	UFUNCTION(BlueprintCallable)
	void StopRecordingAndSave();

public:
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void StartTargeting();

	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void StopTargeting();

	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void CycleTarget(bool bNext = true);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void FireMissile();

	// 锁定相关函数
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool AcquireTarget();

	UFUNCTION(BlueprintCallable, Category = "Targeting")
	void ClearTarget();

	// 获取目标信息
	UFUNCTION(BlueprintPure, Category = "Targeting")
	FTargetInfo GetCurrentTargetInfo() const;

	UFUNCTION(BlueprintPure, Category = "Targeting")
	ELockState GetLockState() const { return CurrentLockState; }
	UFUNCTION()
	void OnDetectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

protected:
	// 目标检测和锁定更新
	void UpdateTargetDetection(float DeltaTime);
	void UpdateLockProgress(float DeltaTime);
	void FindPotentialTargets();
	bool IsTargetValid(AActor* Target) const;
	bool IsTargetInSight(AActor* Target) const;

	// 导弹发射
	void SpawnMissile(const FTransform& SpawnTransform);
	void DrawDebugInfo();

	// 目标相关变量
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	ELockState CurrentLockState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	FTargetInfo CurrentTarget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	TArray<FTargetInfo> PotentialTargets;

	int32 CurrentTargetIndex;

	// 配置参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	float LockOnTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	float DetectionRadius = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting", meta = (AllowPrivateAccess = "true"))
	float MaxLockAngle = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FName MuzzleSocketName = "Muzzle";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	int32 MaxMissiles = 128;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float FireCooldown = 0.5f;

	// 内部状态
	bool bIsTargeting;
	float CurrentLockProgress;
	float TimeSinceLastFire;

	// 调试
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug", meta = (AllowPrivateAccess = "true"))
	bool bShowDebugInfo = false;

};
