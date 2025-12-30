#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "OrbitDataStruct.generated.h"

USTRUCT(BlueprintType)
struct FOrbitData : public FTableRowBase
{
    GENERATED_BODY()

    public:
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float time = 0.0f; // 时间

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float x = 0.0;    // 位置 X


        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float y = 0.0;    // 位置 Y

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float z = 0.0;    // 位置 Z

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float Vx = 0.0;   // 速度 X

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float Vy = 0.0;   // 速度 Y

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
        float Vz = 0.0;   // 速度 Z
};
USTRUCT(BlueprintType)
struct FAntennaData : public FTableRowBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
    float angle = 0.0; // 时间

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
    float gain = 0.0;    // 位置 X

    
};
