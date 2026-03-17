
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GridNode.h"
#include "Engine/StaticMeshActor.h"
#include "UAVPathPlannerComponent.generated.h"

/**
 * @brief 路径寻路结果结构体
 * 用于存储A*寻路算法的返回结果，包含是否成功、路径点和路径总长度
 */
USTRUCT(BlueprintType)
struct FPathResult
{
	GENERATED_BODY()

	/** 寻路是否成功找到路径 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSuccess;

	/** 路径点的世界坐标数组，从起点到终点 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FVector> PathPoints;

	/** 路径总长度（厘米） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PathLength;
};

/**
 * @brief 障碍物信息结构体
 * 存储静态网格体作为障碍物的相关信息
 */
USTRUCT(BlueprintType)
struct FObstacle
{
	GENERATED_BODY()

	/** 障碍物对应的静态网格体Actor */
	AStaticMeshActor* Actor;

	/** 障碍物的世界坐标中心点 */
	FVector ActorOrigin;

	/** 障碍物的边界框信息（包含球体半径和包围盒范围） */
	FBoxSphereBounds ActorBounds;
};

/**
 * @brief 无人机路径规划组件
 * 
 * 该组件实现了基于3D网格的A*寻路算法，用于无人机在复杂环境中的路径规划。
 * 主要功能包括：
 * - 3D空间网格化管理和初始化
 * - 世界坐标与网格坐标的相互转换
 * - 多种障碍物设置方式（单点、体积、精确相交检测）
 * - 从场景静态网格体自动识别并创建障碍物
 * - A*寻路算法实现（支持26方向移动，包括对角线）
 * - 路径重建和长度计算
 * 
 * 使用方式：
 * 1. 设置网格参数（GridOrigin, GridSize, CellSize）
 * 2. 调用InitializeGrid()初始化网格
 * 3. 设置障碍物（手动或使用SetObstaclesFromStaticMeshes自动识别）
 * 4. 调用FindPath()进行寻路
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NAVIGATION_API UUAVPathPlannerComponent : public UActorComponent
{
	GENERATED_BODY()

private:


public:
	/** 构造函数，启用组件Tick更新 */
	UUAVPathPlannerComponent();

protected:
	/** 游戏开始时调用 */
	virtual void BeginPlay() override;

public:
	/** 每帧更新函数（当前为空实现，可扩展用于动态更新） */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 
	 * @brief 3D网格数据容器
	 * 三维数组结构：Grid[X][Y][Z]，存储每个网格节点的信息
	 */
	TArray<TArray<TArray<FGridNode>>> Grid;

	/** 
	 * @brief 网格原点（世界坐标）
	 * 网格的中心点位置，网格会以此点为中心向四周扩展
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FVector GridOrigin;

	/** 
	 * @brief 网格尺寸（单元格数量）
	 * 每个轴向上的网格单元格数量
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector GridSize;

	/** 
	 * @brief 单元格大小（厘米）
	 * 每个网格单元格的边长
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	float CellSize;

	/**
	 * @brief 初始化3D网格
	 * 根据GridSize和CellSize参数创建网格数据结构
	 * 应在设置好网格参数后、使用其他功能前调用
	 */
	UFUNCTION(BlueprintCallable, Category = "Init")
	void InitializeGrid();

	/**
	 * @brief 设置指定网格位置的障碍物状态
	 * @param Position 网格坐标
	 * @param bIsObstacle true设为障碍物，false清除障碍物
	 */
	void SetObstacle(const FIntVector& Position, bool bIsObstacle);

	/**
	 * @brief 设置长方体体积范围内的障碍物（快速粗略版）
	 * @param WorldCenter 体积中心的世界坐标
	 * @param Dimensions 体积的尺寸（长宽高，单位：厘米）
	 * 
	 * 该版本使用简单的网格范围遍历，速度较快但精度较低
	 */
	void SetObstacleVolume(const FVector& WorldCenter, const FVector& Dimensions);

	/**
	 * @brief 设置长方体体积范围内的障碍物（精确相交检测版）
	 * @param WorldCenter 体积中心的世界坐标
	 * @param Dimensions 体积的尺寸（长宽高，单位：厘米）
	 * 
	 * 该版本检测每个网格单元与障碍物的实际相交情况，精度更高但速度较慢
	 */
	void SetObstacleVolumePrecise(const FVector& WorldCenter, const FVector& Dimensions);

	/**
	 * @brief 从场景中的静态网格体自动创建障碍物
	 * @param World 游戏世界指针
	 * 
	 * 会自动遍历场景中的所有AStaticMeshActor，根据其边界框创建障碍物
	 * 在创建前会调用ClearAllObstacles()清除已有障碍物
	 */
	void SetObstaclesFromStaticMeshes(UWorld* World);

	/**
	 * @brief 获取指定网格位置的所有有效邻居节点
	 * @param pos 当前网格坐标
	 * @return 邻居网格坐标数组（最多26个，排除障碍物和越界位置）
	 * 
	 * 邻居包括3D空间中的26个方向（6个正交方向 + 12个对角线平面方向 + 8个立体对角线方向）
	 */
	UFUNCTION(BlueprintCallable, Category = "Neighbors")
	TArray<FIntVector> GetNeighbors(const FIntVector& pos) const;

	/**
	 * @brief 检查网格是否有效初始化
	 * @return true表示网格已正确初始化
	 */
	bool IsGridValid() const;

	/**
	 * @brief 检查网格坐标是否在有效范围内
	 * @param Position 要检查的网格坐标
	 * @return true表示坐标在网格范围内
	 */
	bool IsPositionValid(const FIntVector& Position)const;

	/**
	 * @brief 检查指定位置是否为障碍物
	 * @param Position 网格坐标
	 * @return true表示该位置是障碍物或坐标无效
	 */
	bool IsGridNodeObs(const FIntVector& Position)const;

	/**
	 * @brief 从终点节点回溯重建路径
	 * @param EndNode A*算法找到的终点节点
	 * @return 世界坐标路径点数组（从起点到终点）
	 */
	TArray<FVector> ReconstructPath(FGridNode* EndNode);

	/**
	 * @brief 计算两个网格位置之间的欧几里得距离
	 * @param StartPosition 起始网格坐标
	 * @param TargetPosition 目标网格坐标
	 * @return 世界空间中的距离（厘米）
	 */
	float CalculateDistance(const FIntVector& StartPosition, const FIntVector& TargetPosition) const;

	/**
	 * @brief 将世界坐标转换为网格坐标
	 * @param WorldLocation 世界空间中的位置
	 * @return 对应的网格坐标（已限制在有效范围内）
	 */
	FIntVector WorldToGrid(const FVector& WorldLocation) const;

	/**
	 * @brief 将网格坐标转换为世界坐标（单元格中心）
	 * @param GridPosition 网格坐标
	 * @return 单元格中心的世界坐标
	 */
	FVector GridToWorld(const FIntVector& GridPosition) const;

	/**
	 * @brief A*寻路算法主函数
	 * @param StartWorldPosition 起点世界坐标
	 * @param TargetWorldPosition 终点世界坐标
	 * @return 寻路结果，包含是否成功和路径信息
	 * 
	 * 使用标准A*算法，考虑26个方向的邻居节点
	 * G_Cost: 从起点到当前节点的实际代价
	 * H_Cost: 从当前节点到终点的启发式估计代价（欧几里得距离）
	 * F_Cost = G_Cost + H_Cost
	 */
	FPathResult FindPath(const FVector& StartWorldPosition, const FVector& TargetWorldPosition);

	/**
	 * @brief 重置所有网格节点的A*搜索状态
	 * 
	 * 清除G_Cost、H_Cost、F_Cost、Parent指针和访问标记
	 * 应在每次新的寻路前调用
	 */
	void ResetGridNodes();

	/**
	 * @brief 获取场景中所有静态网格体障碍物信息
	 * @param World 游戏世界指针
	 * @return 障碍物信息数组
	 */
	TArray<FObstacle> GetStaticMeshInClass(UWorld* World);

	/**
	 * @brief 清除网格中所有障碍物
	 * 
	 * 将所有网格节点的bIsobstacle标记设为false
	 */
	void ClearAllObstacles();
};
