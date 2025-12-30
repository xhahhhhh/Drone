#include "HeatmapRenderer.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"

AHeatmapRenderer::AHeatmapRenderer()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AHeatmapRenderer::BeginPlay()
{
    Super::BeginPlay();

    // 绘制热力图
    DrawHeatmap();
}

void AHeatmapRenderer::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AHeatmapRenderer::DrawHeatmap()
{
    if (!RenderTarget)
    {
        UE_LOG(LogTemp, Warning, TEXT("Render Target is not set!"));
        return;
    }

    // 创建一个临时的 UCanvas 对象
    UCanvas* Canvas;
    FVector2D Size;
    FDrawToRenderTargetContext Context;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(GetWorld(), RenderTarget, Canvas, Size, Context);

    // 定义三种颜色
    TArray<FLinearColor> Colors = {
       FLinearColor::Red,   // 红色
       FLinearColor::Green, // 绿色
       FLinearColor::Blue   // 蓝色
    };

    // 分块大小
    int32 BlockSize = 2; // 64x64 的块

    // 遍历每个块
    for (int32 Y = 0; Y < Size.Y; Y += BlockSize)
    {
        for (int32 X = 0; X < Size.X; X += BlockSize)
        {
            // 随机选择一种颜色
            int32 RandomIndex = FMath::RandRange(0, Colors.Num() - 1);
            FLinearColor RandomColor = Colors[RandomIndex];

            // 绘制块
            Canvas->K2_DrawBox(FVector2D(X, Y), FVector2D(BlockSize, BlockSize), 1.0f, RandomColor);
        }
    }

    // 结束绘制
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(GetWorld(), Context);
}