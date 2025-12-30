// Copyright 2020-2021 CesiumGS, Inc. and Contributors

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeatmapRenderer.generated.h"

UCLASS()
class CESIUMFORUNREALSAMPLES_API AHeatmapRenderer : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AHeatmapRenderer();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	// Render Target 资源
	UPROPERTY(EditAnywhere, Category = "Heatmap")
	class UTextureRenderTarget2D* RenderTarget;

private:
	// 绘制热力图
	void DrawHeatmap();
};
