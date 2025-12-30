#pragma once

#include "CoreMinimal.h"
#include "GridNode.generated.h"

USTRUCT(BlueprintType)
struct FGridNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntVector Position;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double G_Cost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double H_Cost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	double F_Cost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsobstacle = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bVisited;

	FGridNode* Parent = nullptr;

	FGridNode() = default;

	FGridNode(const FIntVector& InPosition, bool Obstacle = false, bool Visited = false)
		:Position(InPosition), G_Cost(0), H_Cost(0), F_Cost(0), bIsobstacle(Obstacle), bVisited(Visited), Parent(nullptr) {
	}

	bool operator>(const FGridNode& other) const {
		return F_Cost > other.F_Cost;
	}
};