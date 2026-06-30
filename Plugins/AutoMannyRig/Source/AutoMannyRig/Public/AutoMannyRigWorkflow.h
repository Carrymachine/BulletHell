#pragma once

#include "CoreMinimal.h"
#include "AutoMannyRigTypes.h"

class UStaticMesh;
class USkeletalMesh;

class FAutoMannyRigWorkflow
{
public:
    static FAutoMannyRigAnalysis AnalyzeStaticMesh(UStaticMesh* StaticMesh);

    static FString FindDefaultBlenderExecutable();
    static FString GetPluginBaseDir();
    static FString GetRigScriptPath();
    static FString MakeSafeAssetName(const FString& Name);

    static FAutoMannyRigRunResult GenerateRiggedSkeletalMesh(
        UStaticMesh* StaticMesh,
        USkeletalMesh* ReferenceSkeletalMesh,
        const FString& BlenderExecutablePath,
        const FString& DestinationContentPath,
        const FString& WorkingDirectory);

private:
    static bool ExportStaticMeshToFbx(UStaticMesh* StaticMesh, const FString& FbxPath, FString& OutError);
    static bool ExportSkeletalMeshToFbx(USkeletalMesh* SkeletalMesh, const FString& FbxPath, FString& OutError);
    static bool RunBlenderBackend(const FString& BlenderExecutablePath, const FString& InputFbxPath, const FString& ReferenceFbxPath, const FString& OutputFbxPath, const FString& ReportJsonPath, FString& OutLog, FString& OutError);
    static bool ImportRiggedFbx(const FString& RiggedFbxPath, USkeletalMesh* ReferenceSkeletalMesh, const FString& DestinationContentPath, FString& OutImportedAssetPath, FString& OutError);
    static bool EnsureDirectory(const FString& Directory, FString& OutError);
};
