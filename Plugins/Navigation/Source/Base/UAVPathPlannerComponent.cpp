#include "Base/UAVPathPlannerComponent.h"
#include "EngineUtils.h"

/**
 * @brief 构造函数
 * 启用组件的Tick更新功能
 */
UUAVPathPlannerComponent::UUAVPathPlannerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

/**
 * @brief 游戏开始时调用
 * 调用父类初始化
 */
void UUAVPathPlannerComponent::BeginPlay()
{
	Super::BeginPlay();
}

/**
 * @brief 每帧更新
 * 当前为空实现，可根据需要扩展用于动态网格更新等功能
 */
void UUAVPathPlannerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

/**
 * @brief 初始化3D网格
 * 
 * 根据设置的GridSize和CellSize参数，创建三维网格数据结构。
 * 网格以GridOrigin为中心点，向四周对称扩展。
 * 
 * 网格坐标系说明：
 * - 网格原点在中心，对应网格坐标 (GridSize/2, GridSize/2, GridSize/2)
 * - X轴向右为正，Y轴向前为正，Z轴向上为正
 */
void UUAVPathPlannerComponent::InitializeGrid()
{
	Grid.Empty();

	UE_LOG(LogTemp, Log, TEXT("Initializing grid: Center=%s, Size=%s, CellSize=%f"),
		*GridOrigin.ToString(), *GridSize.ToString(), CellSize);

	// 初始化三维数组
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
			}
		}
	}
}

/**
 * @brief 世界坐标转换为网格坐标
 * 
 * 转换逻辑：
 * 1. 计算相对于网格原点的偏移量
 * 2. 根据单元格大小计算网格索引
 * 3. 加上GridSize/2的偏移（因为原点在中心）
 * 4. 使用Clamp确保坐标在有效范围内
 * 
 * @param WorldLocation 世界空间中的位置
 * @return 对应的网格坐标
 */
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

/**
 * @brief 网格坐标转换为世界坐标
 * 
 * 转换逻辑：
 * 1. 减去GridSize/2的偏移（网格原点在中心）
 * 2. 乘以单元格大小得到实际距离
 * 3. 加上网格原点偏移
 * 4. 加上CellSize/2偏移（返回单元格中心点而非角落）
 * 
 * @param GridPosition 网格坐标
 * @return 单元格中心的世界坐标
 */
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

/**
 * @brief 设置单个网格位置的障碍物状态
 * 
 * @param Position 网格坐标
 * @param bIsObstacle true设为障碍物，false清除
 */
void UUAVPathPlannerComponent::SetObstacle(const FIntVector& Position, bool bIsObstacle)
{
	if (Position.X >= 0 && Position.X < GridSize.X &&
		Position.Y >= 0 && Position.Y < GridSize.Y &&
		Position.Z >= 0 && Position.Z < GridSize.Z)
	{
		Grid[Position.X][Position.Y][Position.Z].bIsobstacle = bIsObstacle;
	}
}

/**
 * @brief 设置长方体体积范围内的障碍物（快速粗略版）
 * 
 * 实现原理：
 * 1. 根据中心点和尺寸计算世界空间的边界范围
 * 2. 将边界转换为网格坐标范围
 * 3. 遍历该范围内的所有网格并标记为障碍物
 * 
 * 优点：速度快，适合大量障碍物的快速设置
 * 缺点：精度较低，可能将未实际相交的单元格也标记为障碍物
 * 
 * @param WorldCenter 体积中心的世界坐标
 * @param Dimensions 体积的尺寸（长宽高）
 */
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

/**
 * @brief 设置长方体体积范围内的障碍物（精确相交检测版）
 * 
 * 实现原理：
 * 1. 创建障碍物的FBox包围盒
 * 2. 在每个可能相交的网格单元创建FBox
 * 3. 使用FBox::Intersect检测两个包围盒是否相交
 * 4. 仅将实际相交的单元格标记为障碍物
 * 
 * 优点：精度高，只标记实际相交的单元格
 * 缺点：速度较慢，需要进行多次包围盒相交检测
 * 
 * @param WorldCenter 体积中心的世界坐标
 * @param Dimensions 体积的尺寸（长宽高）
 */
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

/**
 * @brief 从场景静态网格体自动创建障碍物
 * 
 * 实现流程：
 * 1. 清除现有所有障碍物
 * 2. 遍历场景中所有AStaticMeshActor
 * 3. 获取每个网格体的世界空间边界
 * 4. 添加安全边界（可选）
 * 5. 使用精确方式设置障碍物
 * 
 * @param World 游戏世界指针
 */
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

/**
 * @brief 获取指定位置的邻居节点
 * 
 * 在3D空间中，一个单元格有26个邻居（3x3x3 - 1，排除自身）：
 * - 6个正交方向邻居（上下左右前后）
 * - 12个对角线平面邻居
 * - 8个立体对角线邻居
 * 
 * 只返回有效位置且非障碍物的邻居
 * 
 * @param pos 当前网格坐标
 * @return 有效邻居坐标数组
 */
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

/**
 * @brief 检查网格是否有效初始化
 * @return 三个维度尺寸都大于0且数组已分配空间则返回true
 */
bool UUAVPathPlannerComponent::IsGridValid() const
{
	return GridSize.X > 0 && GridSize.Y > 0 && GridSize.Z > 0 && Grid.Num() > 0 && Grid[0].Num() > 0 && Grid[0][0].Num() > 0;
}

/**
 * @brief 检查网格坐标是否在有效范围内
 * @param Position 网格坐标
 * @return 坐标在[0, GridSize-1]范围内返回true
 */
bool UUAVPathPlannerComponent::IsPositionValid(const FIntVector& Position) const
{
	return Position.X >= 0 && Position.X < GridSize.X &&
		Position.Y >= 0 && Position.Y < GridSize.Y &&
		Position.Z >= 0 && Position.Z < GridSize.Z;
}

/**
 * @brief 检查指定网格位置是否为障碍物
 * @param Position 网格坐标
 * @return 是障碍物或位置无效返回true
 */
bool UUAVPathPlannerComponent::IsGridNodeObs(const FIntVector& Position) const
{
	if (IsPositionValid(Position))
	{
		return Grid[Position.X][Position.Y][Position.Z].bIsobstacle;
	}
	return true; // 无效位置视为障碍物
}

/**
 * @brief 从终点回溯重建路径
 * 
 * 从A*算法找到的终点节点开始，通过Parent指针回溯到起点，
 * 然后将路径反转，得到从起点到终点的顺序
 * 
 * @param EndNode 终点节点指针
 * @return 世界坐标路径点数组（从起点到终点）
 */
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

/**
 * @brief 计算两个网格位置之间的距离
 * 
 * 先将网格坐标转换为世界坐标，再计算欧几里得距离
 * 
 * @param StartPosition 起始网格坐标
 * @param TargetPosition 目标网格坐标
 * @return 世界空间中的距离
 */
float UUAVPathPlannerComponent::CalculateDistance(const FIntVector& StartPosition, const FIntVector& TargetPosition) const
{
	return FVector::Distance(GridToWorld(StartPosition), GridToWorld(TargetPosition));
}

/**
 * @brief A*寻路算法主函数
 * 
 * 算法流程：
 * 1. 验证网格有效性和起终点有效性
 * 2. 检查起终点是否被阻挡
 * 3. 重置网格节点状态
 * 4. 初始化起点节点，加入OpenList
 * 5. 循环处理OpenList：
 *    a. 选取F_Cost最小的节点作为当前节点
 *    b. 如果是终点，重建并返回路径
 *    c. 遍历所有有效邻居
 *    d. 计算新的G_Cost，如更优则更新邻居节点
 *    e. 将邻居加入OpenList
 * 6. 如果OpenList为空仍未找到终点，返回失败
 * 
 * 代价计算：
 * - G_Cost：从起点到当前节点的实际代价
 * - H_Cost：启发式估计代价（使用欧几里得距离）
 * - F_Cost = G_Cost + H_Cost
 * 
 * @param StartWorldPosition 起点世界坐标
 * @param TargetWorldPosition 终点世界坐标
 * @return 寻路结果
 */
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

	// 初始化起点
	FGridNode* StartNode = &Grid[StartGridPosition.X][StartGridPosition.Y][StartGridPosition.Z];
	StartNode->G_Cost = 0.0f;
	StartNode->H_Cost = CalculateDistance(StartGridPosition, TargetGridPosition);
	StartNode->F_Cost = StartNode->G_Cost + StartNode->H_Cost;

	OpenList.Emplace(StartNode);
	InOpenList.Emplace(StartNode);

	// A*主循环
	while (OpenList.Num() > 0)
	{
		// 选取F_Cost最小的节点（线性查找）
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

		// 到达终点
		if (CurrentNode->Position == TargetGridPosition)
		{
			Result.bSuccess = true;
			Result.PathPoints = ReconstructPath(CurrentNode);

			// 计算路径总长度
			for (int32 i = 1; i < Result.PathPoints.Num(); ++i)
			{
				Result.PathLength += FVector::Distance(Result.PathPoints[i - 1], Result.PathPoints[i]);
			}
			return Result;
		}

		// 处理邻居节点
		TArray<FIntVector> Neighbors = GetNeighbors(CurrentNode->Position);

		for (const FIntVector& NeighborPos : Neighbors)
		{
			FGridNode* NeighborNode = &Grid[NeighborPos.X][NeighborPos.Y][NeighborPos.Z];

			if (NeighborNode->bVisited) continue;

			// 计算经过当前节点到达邻居的代价
			float TentativeGCost = CurrentNode->G_Cost + CalculateDistance(CurrentNode->Position, NeighborPos);

			// 如果这是到达邻居的更优路径
			if (NeighborNode->Parent == nullptr || TentativeGCost < NeighborNode->G_Cost)
			{
				NeighborNode->Parent = CurrentNode;
				NeighborNode->G_Cost = TentativeGCost;
				NeighborNode->H_Cost = CalculateDistance(NeighborPos, TargetGridPosition);
				NeighborNode->F_Cost = NeighborNode->G_Cost + NeighborNode->H_Cost;

				// 将邻居加入OpenList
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

/**
 * @brief 重置所有网格节点的搜索状态
 * 
 * 清除以下数据，为新的寻路做准备：
 * - G_Cost, H_Cost, F_Cost
 * - Parent指针
 * - bVisited访问标记
 */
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

/**
 * @brief 获取场景中所有静态网格体信息
 * 
 * 使用TActorIterator遍历所有AStaticMeshActor，
 * 获取其世界空间边界框信息
 * 
 * @param World 游戏世界指针
 * @return 障碍物信息数组
 */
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
		}
	}
	return MeshInClass;
}

/**
 * @brief 清除所有障碍物
 * 
 * 遍历整个网格，将所有bIsobstacle标记设为false
 */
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
