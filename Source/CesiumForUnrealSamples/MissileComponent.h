

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AIModule.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "MissileComponent.generated.h"

UENUM(BlueprintType)
enum class EMissileState :uint8
{
	Pursuit,//追踪目标
	Avoidance,//紧急避障
	Evasion,//规避动作
	LostTarget,//目标丢失
	Homing//最终锁定
};
// 导弹数据
USTRUCT(BlueprintType)
struct FMissileData
{
	GENERATED_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxSpeed = 2000.0f;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Acceleration = 500.0f;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxTurnRate =180.f;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PropNavConstant = 3.0f;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BlastRadius = 500.0f;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CESIUMFORUNREALSAMPLES_API UMissileComponent : public UActorComponent
{
	GENERATED_BODY()

public:	

	UMissileComponent();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	FMissileData MissileData;

	UPROPERTY(BlueprintReadWrite)
	AActor* TargetActor;

	// 初始化导弹
	UFUNCTION(BlueprintCallable)
	void InitializeMissile(AActor* NewTarget);

protected:

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:

	AAIController* MissileController;
	EMissileState CurrentState;
	FVector CurrentVelocity;
	float CurrentSpeed;

	FVector ProportionalNavigation(float DeltaTime);

	void UpdateMissileState();

	void Detonate();
};
