


#include "MissileComponent.h"


UMissileComponent::UMissileComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UMissileComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	CurrentState = EMissileState::Pursuit;
	CurrentSpeed = 0.f;
}

void UMissileComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetActor) return;

	// 更新导弹状态
	UpdateMissileState();

	// 根据状态执行相应行为
	FVector DesiredDirection = FVector::ZeroVector;

	switch (CurrentState)
	{
	case EMissileState::Pursuit:
		// 追踪目标
		DesiredDirection = ProportionalNavigation(DeltaTime);
		break;
	case EMissileState::Homing:
		// 最终阶段直飞目标
		DesiredDirection = (TargetActor->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal();
		break;
	default:
		break;
	}
	
	// 应用移动
	CurrentSpeed = FMath::Min(CurrentSpeed + MissileData.Acceleration * DeltaTime, MissileData.MaxSpeed);
	FVector NewLocation = GetOwner()->GetActorLocation() + DesiredDirection * CurrentSpeed * DeltaTime;
	GetOwner()->SetActorLocation(NewLocation);
	// 更新朝向
	if (!DesiredDirection.IsNearlyZero())
	{
		const FRotator NewRotation = DesiredDirection.Rotation();
		GetOwner()->SetActorRotation(FMath::RInterpTo(GetOwner()->GetActorRotation(), NewRotation, DeltaTime, 2.0f));
	}
}

void UMissileComponent::InitializeMissile(AActor* NewTarget)
{
	TargetActor = NewTarget;
	CurrentState = EMissileState::Pursuit;
	CurrentSpeed = 500.0f; // 初始速度
}

FVector UMissileComponent::ProportionalNavigation(float DeltaTime)
{
	if (!TargetActor) return FVector::ForwardVector;

	const AActor* Missile = GetOwner();
	const FVector MissileToTarget = TargetActor->GetActorLocation() - Missile->GetActorLocation();
	const FVector RelativeVelocity = TargetActor->GetVelocity() - CurrentVelocity;

	const FVector LineOfSight = MissileToTarget.GetSafeNormal();
	const FVector LOSRate = FVector::CrossProduct(LineOfSight, RelativeVelocity) / FMath::Max(MissileToTarget.Size(), 1.f);

	// 比例导航公式
	const FVector Acceleration = MissileData.PropNavConstant * CurrentSpeed * FVector::CrossProduct(LOSRate, LineOfSight);

	// 结合基础追踪方向
	const FVector BaseDirection = LineOfSight;
	const FVector FinalDirection = (BaseDirection + Acceleration * DeltaTime).GetSafeNormal();

	return FinalDirection;
}

void UMissileComponent::UpdateMissileState()
{
	if (!TargetActor)
	{
		CurrentState = EMissileState::LostTarget;
		return;
	}
	const float DistanceToTarget = FVector::Distance(GetOwner()->GetActorLocation(), TargetActor->GetActorLocation());

	// 状态转换逻辑
	switch (CurrentState)
	{
	case EMissileState::Pursuit:
		if (DistanceToTarget < 500.0f)
			CurrentState = EMissileState::Homing;
		// else if (CalculateAvoidanceUrgency() > 0.7f)
		// 	CurrentState = EMissileState::Avoidance;
		break;

	case EMissileState::Avoidance:
		// if (CalculateAvoidanceUrgency() < 0.3f)
		// 	CurrentState = EMissileState::Pursuit;
		break;

	case EMissileState::Homing:
		if (DistanceToTarget < 100.0f)
			Detonate();
		break;
	}

}

void UMissileComponent::Detonate()
{

	// 应用爆炸
	TArray<AActor*> OverlappingActors;
	GetOwner()->GetOverlappingActors(OverlappingActors);

	GetOwner()->Destroy();
}
