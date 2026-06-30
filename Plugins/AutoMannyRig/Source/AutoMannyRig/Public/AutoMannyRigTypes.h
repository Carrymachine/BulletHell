#pragma once

#include "CoreMinimal.h"

struct FAutoMannyRigAnalysis
{
    bool bHasMesh = false;
    FString AssetName;
    FString AssetPath;
    FVector BoundsMin = FVector::ZeroVector;
    FVector BoundsMax = FVector::ZeroVector;
    FVector Extent = FVector::ZeroVector;
    float Height = 0.0f;
    float Width = 0.0f;
    float Depth = 0.0f;
    TArray<FString> Warnings;
};

struct FAutoMannyRigRunResult
{
    bool bSucceeded = false;
    FString ExportedFbxPath;
    FString ReferenceFbxPath;
    FString RiggedFbxPath;
    FString ReportJsonPath;
    FString ImportedAssetPath;
    FString Log;
    FString Error;
};
