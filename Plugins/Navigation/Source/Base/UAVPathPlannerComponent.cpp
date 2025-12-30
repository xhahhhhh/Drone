#include "Base/UAVPathPlannerComponent.h"
#include "EngineUtils.h"

UUAVPathPlannerComponent::UUAVPathPlannerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UUAVPathPlannerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UUAVPathPlannerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

//初始化
void UUAVPathPlannerComponent::InitializeGrid()
{
	Grid.Empty();

	UE_LOG(LogTemp, Log, TEXT("Initializing grid: Center=%s, Size=%s, CellSize=%f"),
		*GridOrigin.ToString(), *GridSize.ToString(), CellSize);

	Grid.SetNum(GridSize.X);
	for (int32 x = 0; x < GridSize.X; ++x)
	{
		Grid[x].SetNum(GridSize.Y);
		for (int32 y = 0; y < GridSize.Y; ++y)
		{
			Grid[x][y].SetNum(GridSize.Z);
			for (int32 z = 0; z < GridSize.Z; ++z)
			{
				Grid[x][y][z] = FGridNode(FIntVector(x, y, z));
				//FVector high = GridToWorld(FIntVector(x, y, z));
				//if (high.Z < 0)
				//{
				//	SetObstacle(static_cast<FIntVector>(high), true);
				//}
			}
		}
	}
}

FIntVector UUAVPathPlannerComponent::WorldToGrid(const FVector& WorldLocation) const
{
	if (!IsGridValid()) return FIntVector::ZeroValue;
	// 计算相对于网格中心的偏移
	FVector LocalOffset = WorldLocation - GridOrigin;
	// 转换为网格坐标（从0到GridSize-1）
	// 网格中心对应网格坐标 (GridSize/2, GridSize/2, GridSize/2)
	int32 X = FMath::FloorToInt(LocalOffset.X / CellSize) + GridSize.X / 2;
	int32 Y = FMath::FloorToInt(LocalOffset.Y / CellSize) + GridSize.Y / 2;
	int32 Z = FMath::FloorToInt(LocalOffset.Z / CellSize) + GridSize.Z / 2;
	// 限制在网格范围内
	X = FMath::Clamp(X, 0, GridSize.X - 1);
	Y = FMath::Clamp(Y, 0, GridSize.Y - 1);
	Z = FMath::Clamp(Z, 0, GridSize.Z - 1);
	FIntVector Result = FIntVector(X, Y, Z);

	UE_LOG(LogTemp, VeryVerbose, TEXT("WorldToGrid: World=%s -> Grid=%s"),
		*WorldLocation.ToString(), *Result.ToString());

	return Result;
}

FVector UUAVPathPlannerComponent::GridToWorld(const FIntVector& GridPosition) const
{
	if (!IsGridValid()) return FVector::ZeroVector;
	// 将网格坐标转换回世界坐标
	// 网格中心对应网格坐标 (GridSize/2, GridSize/2, GridSize/2)
	float X = (GridPosition.X - GridSize.X / 2) * CellSize;
	float Y = (GridPosition.Y - GridSize.Y / 2) * CellSize;
	float Z = (GridPosition.Z - GridSize.Z / 2) * CellSize;

	return GridOrigin + FVector(X, Y, Z) + FVector(CellSize * 0.5f);
}

//�����ϰ���
void UUAVPathPlannerComponent::SetObstacle(const FIntVector& Position, bool bIsObstacle)
{
	if (Position.X >= 0 && Position.X < GridSize.X &&
		Position.Y >= 0 && Position.Y < GridSize.Y &&
		Position.Z >= 0 && Position.Z < GridSize.Z)
	{
		Grid[Position.X][Position.Y][Position.Z].bIsobstacle = bIsObstacle;
	}
}

void UUAVPathPlannerComponent::SetObstacleVolume(const FVector& WorldCenter, const FVector& Dimensions)
{
	if (!IsGridValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Grid is not valid, cannot set obstacle volume"));
		return;
	}

	// 计算长方体在世界空间中的边界
	FVector HalfDimensions = Dimensions * 0.5f;
	FVector MinBounds = WorldCenter - HalfDimensions;
	FVector MaxBounds = WorldCenter + HalfDimensions;

	// 转换为网格坐标范围
	FIntVector GridMin = WorldToGrid(MinBounds);
	FIntVector GridMax = WorldToGrid(MaxBounds);

	UE_LOG(LogTemp, Log, TEXT("Setting obstacle volume: WorldCenter=%s, Dimensions=%s"),
		*WorldCenter.ToString(), *Dimensions.ToString());
	UE_LOG(LogTemp, Log, TEXT("World Bounds: Min=%s, Max=%s"),
		*MinBounds.ToString(), *MaxBounds.ToString());
	UE_LOG(LogTemp, Log, TEXT("Grid Bounds: Min=%s, Max=%s"),
		*GridMin.ToString(), *GridMax.ToString());

	// 遍历长方体区域内的所有网格节点
	int32 ObstacleCount = 0;
	for (int32 x = GridMin.X; x <= GridMax.X; ++x)
	{
		for (int32 y = GridMin.Y; y <= GridMax.Y; ++y)
		{
			for (int32 z = GridMin.Z; z <= GridMax.Z; ++z)
			{
				FIntVector GridPos(x, y, z);
				if (IsPositionValid(GridPos))
				{
					SetObstacle(GridPos, true);
					ObstacleCount++;
				}
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Set %d grid nodes as obstacles"), ObstacleCount);
}

void UUAVPathPlannerComponent::SetObstacleVolumePrecise(const FVector& WorldCenter, const FVector& Dimensions)
{
	if (!IsGridValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Grid is not valid, cannot set obstacle volume"));
		return;
	}

	FVector HalfDimensions = Dimensions * 0.5f;
	FBox ObstacleBox(WorldCenter - HalfDimensions, WorldCenter + HalfDimensions);

	// 扩大搜索范围以确保覆盖所有可能相交的网格
	FIntVector GridMin = WorldToGrid(ObstacleBox.Min - FVector(CellSize));
	FIntVector GridMax = WorldToGrid(ObstacleBox.Max + FVector(CellSize));

	// 限制在有效范围内
	GridMin.X = FMath::Clamp(GridMin.X, 0, GridSize.X - 1);
	GridMin.Y = FMath::Clamp(GridMin.Y, 0, GridSize.Y - 1);
	GridMin.Z = FMath::Clamp(GridMin.Z, 0, GridSize.Z - 1);
	GridMax.X = FMath::Clamp(GridMax.X, 0, GridSize.X - 1);
	GridMax.Y = FMath::Clamp(GridMax.Y, 0, GridSize.Y - 1);
	GridMax.Z = FMath::Clamp(GridMax.Z, 0, GridSize.Z - 1);

	int32 ObstacleCount = 0;
	for (int32 x = GridMin.X; x <= GridMax.X; ++x)
	{
		for (int32 y = GridMin.Y; y <= GridMax.Y; ++y)
		{
			for (int32 z = GridMin.Z; z <= GridMax.Z; ++z)
			{
				FIntVector GridPos(x, y, z);
				FVector CellCenter = GridToWorld(GridPos);

				// 创建网格单元的边界框
				FVector CellHalfSize = FVector(CellSize * 0.5f);
				FBox CellBox(CellCenter - CellHalfSize, CellCenter + CellHalfSize);

				// 检查网格单元是否与障碍物相交
				if (ObstacleBox.Intersect(CellBox))
				{
					SetObstacle(GridPos, true);
					ObstacleCount++;
				}
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Precise obstacle setting: %d grid nodes marked as obstacles"), ObstacleCount);
}

void UUAVPathPlannerComponent::SetObstaclesFromStaticMeshes(UWorld* World)
{
	if (!World || !IsGridValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("World or grid is not valid"));
		return;
	}

	ClearAllObstacles();

	TArray<FObstacle> MeshObstacles = GetStaticMeshInClass(World);
	int32 TotalObstacles = 0;

	UE_LOG(LogTemp, Log, TEXT("Found %d static mesh actors"), MeshObstacles.Num());

	for (const FObstacle& Obstacle : MeshObstacles)
	{
		if (Obstacle.ActorBounds.SphereRadius > 0)
		{
			// 使用网格体的边界框
			FVector Center = Obstacle.ActorBounds.Origin;
			FVector Extents = Obstacle.ActorBounds.BoxExtent * 2.0f; // 转换为全尺寸

			// 添加安全边界（可选）
			FVector SafetyMargin = FVector(100.0f); // 50cm 安全距离
			Extents += SafetyMargin;

			SetObstacleVolumePrecise(Center, Extents);
			TotalObstacles++;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Processed %d static meshes as obstacles"), TotalObstacles);

}

TArray<FIntVector> UUAVPathPlannerComponent::GetNeighbors(const FIntVector& pos) const
{
	TArray<FIntVector> Neighbors;

	// 26个相邻方向（包括对角线）
	TArray<FIntVector> Directions;
	for (int32 x = -1; x <= 1; ++x)
	{
		for (int32 y = -1; y <= 1; ++y)
		{
			for (int32 z = -1; z <= 1; ++z)
			{
				if (x == 0 && y == 0 && z == 0) continue; // 跳过自身
				Directions.Add(FIntVector(x, y, z));
			}
		}
	}

	for (const FIntVector& Dir : Directions)
	{
		FIntVector NewPos = pos + Dir;

		if (IsPositionValid(NewPos) && !IsGridNodeObs(NewPos))
		{
			Neighbors.Emplace(NewPos);
		}
	}
	return Neighbors;
}

bool UUAVPathPlannerComponent::IsGridValid() const
{
	return GridSize.X > 0 && GridSize.Y > 0 && GridSize.Z > 0 && Grid.Num() > 0 && Grid[0].Num() > 0 && Grid[0][0].Num() > 0;
}

bool UUAVPathPlannerComponent::IsPositionValid(const FIntVector& Position) const
{
	return Position.X >= 0 && Position.X < GridSize.X &&
		Position.Y >= 0 && Position.Y < GridSize.Y &&
		Position.Z >= 0 && Position.Z < GridSize.Z;
}

bool UUAVPathPlannerComponent::IsGridNodeObs(const FIntVector& Position) const
{
	if (IsPositionValid(Position))
	{
		return Grid[Position.X][Position.Y][Position.Z].bIsobstacle;
	}
	return true; // 无效位置视为障碍物
}

TArray<FVector> UUAVPathPlannerComponent::ReconstructPath(FGridNode* EndNode)
{
	TArray<FVector> Path;
	auto current = EndNode;

	while (current != nullptr)
	{
		Path.Emplace(GridToWorld(current->Position));
		current = current->Parent;
	}
	Algo::Reverse(Path);
	return Path;
}

float UUAVPathPlannerComponent::CalculateDistance(const FIntVector& StartPosition, const FIntVector& TargetPosition) const
{
	return FVector::Distance(GridToWorld(StartPosition), GridToWorld(TargetPosition));
}


FPathResult UUAVPathPlannerComponent::FindPath(const FVector& StartWorldPosition, const FVector& TargetWorldPosition)
{
	FPathResult Result;
	Result.bSuccess = false;
	Result.PathLength = 0.0f;
	// 详细的调试信息
	UE_LOG(LogTemp, Log, TEXT("=== FindPath Started ==="));
	UE_LOG(LogTemp, Log, TEXT("Grid Center: %s"), *GridOrigin.ToString());
	UE_LOG(LogTemp, Log, TEXT("Grid Size: %s"), *GridSize.ToString());
	UE_LOG(LogTemp, Log, TEXT("Cell Size: %f"), CellSize);
	UE_LOG(LogTemp, Log, TEXT("Start World: %s"), *StartWorldPosition.ToString());
	UE_LOG(LogTemp, Log, TEXT("Target World: %s"), *TargetWorldPosition.ToString());
	if (!IsGridValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Grid is not valid"));
		return Result;
	}

	FIntVector StartGridPosition = WorldToGrid(StartWorldPosition);
	FIntVector TargetGridPosition = WorldToGrid(TargetWorldPosition);

	UE_LOG(LogTemp, Log, TEXT("Start Grid: %s"), *StartGridPosition.ToString());
	UE_LOG(LogTemp, Log, TEXT("Target Grid: %s"), *TargetGridPosition.ToString());

	// 检查位置有效性
	if (!IsPositionValid(StartGridPosition) || !IsPositionValid(TargetGridPosition))
	{
		UE_LOG(LogTemp, Warning, TEXT("Start or target position invalid"));
		UE_LOG(LogTemp, Warning, TEXT("Start valid: %d, Target valid: %d"),
			IsPositionValid(StartGridPosition), IsPositionValid(TargetGridPosition));
		return Result;
	}

	// 检查障碍物
	if (Grid[StartGridPosition.X][StartGridPosition.Y][StartGridPosition.Z].bIsobstacle ||
		Grid[TargetGridPosition.X][TargetGridPosition.Y][TargetGridPosition.Z].bIsobstacle)
	{
		UE_LOG(LogTemp, Warning, TEXT("Start or target position is obstacle"));
		return Result;
	}

	// 重置网格节点
	ResetGridNodes();

	TArray<FGridNode*> OpenList;
	TSet<FGridNode*> InOpenList;



	//auto compare = [](const FGridNode& A, const FGridNode& B)
	//	{
	//		return A.F_Cost > B.F_Cost;
	//	};

	FGridNode* StartNode = &Grid[StartGridPosition.X][StartGridPosition.Y][StartGridPosition.Z];
	StartNode->G_Cost = 0.0f;
	StartNode->H_Cost = CalculateDistance(StartGridPosition, TargetGridPosition);
	StartNode->F_Cost = StartNode->G_Cost + StartNode->H_Cost;

	OpenList.Emplace(StartNode);
	InOpenList.Emplace(StartNode);

	while (OpenList.Num() > 0)
	{
		int32 BestIndex = 0;
		float BestCost = OpenList[0]->F_Cost;

		for (int32 i = 1; i < OpenList.Num(); ++i)
		{
			if (OpenList[i]->F_Cost < BestCost)
			{
				BestIndex = i;
				BestCost = OpenList[i]->F_Cost;
			}
		}
		FGridNode* CurrentNode = OpenList[BestIndex];
		OpenList.RemoveAt(BestIndex);
		InOpenList.Remove(CurrentNode);

		CurrentNode->bVisited = true;

		if (CurrentNode->Position == TargetGridPosition)
		{
			Result.bSuccess = true;
			Result.PathPoints = ReconstructPath(CurrentNode);

			for (int32 i = 1; i < Result.PathPoints.Num(); ++i)
			{
				Result.PathLength += FVector::Distance(Result.PathPoints[i - 1], Result.PathPoints[i]);
			}
			return Result;
		}
		TArray<FIntVector> Neighbors = GetNeighbors(CurrentNode->Position);

		for (const FIntVector& NeighborPos : Neighbors)
		{
			FGridNode* NeighborNode = &Grid[NeighborPos.X][NeighborPos.Y][NeighborPos.Z];

			if (NeighborNode->bVisited) continue;

			float TentativeGCost = CurrentNode->G_Cost + CalculateDistance(CurrentNode->Position, NeighborPos);

			if (NeighborNode->Parent == nullptr || TentativeGCost < NeighborNode->G_Cost)
			{
				NeighborNode->Parent = CurrentNode;
				NeighborNode->G_Cost = TentativeGCost;
				NeighborNode->H_Cost = CalculateDistance(NeighborPos, TargetGridPosition);
				NeighborNode->F_Cost = NeighborNode->G_Cost + NeighborNode->H_Cost;

				if (!OpenList.Contains(NeighborNode))
				{
					OpenList.Emplace(NeighborNode);
					InOpenList.Emplace(NeighborNode);
				}
			}
		}
	}
	return Result;
}

void UUAVPathPlannerComponent::ResetGridNodes()
{
	for (auto& Plane : Grid)
		for (auto& Row : Plane)
			for (auto& Node : Row)
			{
				Node.G_Cost = 0;
				Node.H_Cost = 0;
				Node.F_Cost = 0;
				Node.Parent = nullptr;
				Node.bVisited = false;
			}
}

TArray<FObstacle> UUAVPathPlannerComponent::GetStaticMeshInClass(UWorld* World)
{
	TArray<FObstacle> MeshInClass;
	if (!World) return MeshInClass;

	int32 FoundCount = 0;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* MeshActor = *It;
		if (IsValid(MeshActor))
		{
			UStaticMeshComponent* MeshComponent = MeshActor->GetStaticMeshComponent();
			if (IsValid(MeshComponent) && MeshComponent->GetStaticMesh())
			{
				FBoxSphereBounds WorldBounds = MeshComponent->CalcBounds(MeshComponent->GetComponentTransform());

				MeshInClass.Emplace(FObstacle(MeshActor, WorldBounds.Origin, WorldBounds));
				FoundCount++;
			}
			//UE_LOG(LogTemp, Verbose, TEXT("Found StaticMesh: %s at %s, Bounds: %s"),
			//	*MeshActor->GetName(), *WorldBounds.Origin.ToString(),
			//	*WorldBounds.BoxExtent.ToString());
		}
	}
	return MeshInClass;
}

void UUAVPathPlannerComponent::ClearAllObstacles()
{
	if (!IsGridValid()) return;

	int32 ClearCount = 0;
	for (int32 x = 0; x < GridSize.X; ++x)
	{
		for (int32 y = 0; y < GridSize.Y; ++y)
		{
			for (int32 z = 0; z < GridSize.Z; ++z)
			{
				if (Grid[x][y][z].bIsobstacle)
				{
					Grid[x][y][z].bIsobstacle = false;
					ClearCount++;
				}
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Cleared all %d obstacles from grid"), ClearCount);
}
