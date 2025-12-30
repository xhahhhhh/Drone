// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Actor.h"
#include "FireActor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "MissileComponent.h"
#include "MissileActor.generated.h"

// 导弹状态
UENUM(BlueprintType)
enum class EMissileFlightState : uint8
{
	Launching,      // 发射阶段
	Pursuit,        // 追踪目标
	Avoidance,      // 避障模式
	Homing,         // 最终锁定
	Detonating,     // 爆炸中
	Destroyed       // 已销毁
};
// 导弹数据配置
USTRUCT(BlueprintType)
struct FMissileConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxSpeed = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Acceleration = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxTurnRate = 180.0f; // 度/秒

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PropNavConstant = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BlastRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BlastDamage = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Lifetime = 100.0f; // 导弹生存时间

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LookAheadDistance = 1500.0f;
};


UCLASS()
class CESIUMFORUNREALSAMPLES_API AMissileActor : public AActor
{
	GENERATED_BODY()
	
public:	

	AMissileActor();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USceneComponent* Root;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	USphereComponent* SphereComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* MissileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile")
	UMissileComponent* MissileComponent;

	UPROPERTY(EditAnywhere, Category = "NiagaraParticle")
	UNiagaraSystem* Effect;

	UPROPERTY(EditAnywhere, Category = "NiagaraParticle")
	FVector EffectScale;

	UPROPERTY(EditAnywhere, Category = "NiagaraParticle")
	float DelayTime = 4.f;

	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "Components")
	TSubclassOf<AActor> TargetFire;

	AActor* CachedFire;

public:	

	virtual void Tick(float DeltaTime) override;

	FTimerHandle DelayTimerHandle;

	UFUNCTION(BlueprintCallable)
	AActor* GetTargetFire() const;

	/*UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp,AActor* OtherActor,UPrimitiveComponent* OtherComp,FVector NormalImpulse,const FHitResult& Hit);*/

	/*UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 otherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);*/

	UFUNCTION(BlueprintCallable)
	void SetTarget(AActor* Target);

	//UFUNCTION(BlueprintCallable)
	//void FlyToTarget(AActor* Target);
};
