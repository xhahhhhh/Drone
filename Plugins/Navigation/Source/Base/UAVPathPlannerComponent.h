
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GridNode.h"
#include "Engine/StaticMeshActor.h"
#include "UAVPathPlannerComponent.generated.h"

USTRUCT(BlueprintType)
struct FPathResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSuccess;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FVector> PathPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PathLength;
};

USTRUCT(BlueprintType)
struct FObstacle
{
	GENERATED_BODY()

	AStaticMeshActor* Actor;

	FVector ActorOrigin;

	FBoxSphereBounds ActorBounds;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NAVIGATION_API UUAVPathPlannerComponent : public UActorComponent
{
	GENERATED_BODY()

private:


public:
	UUAVPathPlannerComponent();
protected:
	virtual void BeginPlay() override;
public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	TArray<TArray<TArray<FGridNode>>> Grid;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FVector GridOrigin; // 网格中心点（世界坐标）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector GridSize;// 网格尺寸（单元格数量）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	float CellSize;// 每个单元格大小（厘米）

	UFUNCTION(BlueprintCallable, Category = "Init")
	void InitializeGrid();

	void SetObstacle(const FIntVector& Position, bool bIsObstacle);

	void SetObstacleVolume(const FVector& WorldCenter, const FVector& Dimensions);

	void SetObstacleVolumePrecise(const FVector& WorldCenter, const FVector& Dimensions);

	void SetObstaclesFromStaticMeshes(UWorld* World);

	UFUNCTION(BlueprintCallable, Category = "Neighbors")
	TArray<FIntVector> GetNeighbors(const FIntVector& pos) const;

	bool IsGridValid() const;

	bool IsPositionValid(const FIntVector& Position)const;

	bool IsGridNodeObs(const FIntVector& Position)const;

	TArray<FVector> ReconstructPath(FGridNode* EndNode);

	float CalculateDistance(const FIntVector& StartPosition, const FIntVector& TargetPosition) const;

	FIntVector WorldToGrid(const FVector& WorldLocation) const;

	FVector GridToWorld(const FIntVector& GridPosition) const;

	FPathResult FindPath(const FVector& StartWorldPosition, const FVector& TargetWorldPosition);

	void ResetGridNodes();

	TArray<FObstacle> GetStaticMeshInClass(UWorld* World);

	void ClearAllObstacles();
};
