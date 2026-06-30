#include "AutoMannyRigWorkflow.h"

#include "AssetExportTask.h"
#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Exporters/Exporter.h"
#include "Exporters/FbxExportOption.h"
#include "Factories/FbxImportUI.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

FAutoMannyRigAnalysis FAutoMannyRigWorkflow::AnalyzeStaticMesh(UStaticMesh* StaticMesh)
{
    FAutoMannyRigAnalysis Analysis;
    if (!StaticMesh)
    {
        Analysis.Warnings.Add(TEXT("No Static Mesh provided."));
        return Analysis;
    }

    Analysis.bHasMesh = true;
    Analysis.AssetName = StaticMesh->GetName();
    Analysis.AssetPath = StaticMesh->GetPathName();

    const FBox Bounds = StaticMesh->GetBoundingBox();
    Analysis.BoundsMin = Bounds.Min;
    Analysis.BoundsMax = Bounds.Max;
    Analysis.Extent = Bounds.GetSize();
    Analysis.Height = Analysis.Extent.Z;
    Analysis.Width = FMath::Max(Analysis.Extent.X, Analysis.Extent.Y);
    Analysis.Depth = FMath::Min(Analysis.Extent.X, Analysis.Extent.Y);

    if (Analysis.Height <= KINDA_SMALL_NUMBER)
    {
        Analysis.Warnings.Add(TEXT("Mesh height is near zero. Check import scale and orientation."));
    }

    if (Analysis.Height > KINDA_SMALL_NUMBER)
    {
        const float WidthToHeight = Analysis.Width / Analysis.Height;
        const float DepthToHeight = Analysis.Depth / Analysis.Height;

        if (WidthToHeight < 0.25f)
        {
            Analysis.Warnings.Add(TEXT("Mesh is very narrow for an A-pose. Arms may be close to the torso or the model may not be humanoid."));
        }
        if (WidthToHeight > 1.25f)
        {
            Analysis.Warnings.Add(TEXT("Mesh is unusually wide. This may include props, spread cloth, or incorrect orientation."));
        }
        if (DepthToHeight > 0.55f)
        {
            Analysis.Warnings.Add(TEXT("Mesh is unusually deep. Consider removing props or checking axis orientation."));
        }
    }

    if (StaticMesh->GetNumLODs() == 0)
    {
        Analysis.Warnings.Add(TEXT("Static Mesh has no LOD render data available."));
    }

    return Analysis;
}

FString FAutoMannyRigWorkflow::FindDefaultBlenderExecutable()
{
    TArray<FString> Candidates;
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 5.1/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 5.0/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 4.3/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 4.2/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 4.1/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 4.0/blender.exe"));
    Candidates.Add(TEXT("C:/Program Files/Blender Foundation/Blender 3.6/blender.exe"));

    const FString PathEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("PATH"));
    TArray<FString> PathEntries;
    PathEnv.ParseIntoArray(PathEntries, TEXT(";"), true);
    for (const FString& PathEntry : PathEntries)
    {
        Candidates.Add(FPaths::Combine(PathEntry, TEXT("blender.exe")));
    }

    for (const FString& Candidate : Candidates)
    {
        if (FPaths::FileExists(Candidate))
        {
            return FPaths::ConvertRelativePathToFull(Candidate);
        }
    }

    return TEXT("");
}

FString FAutoMannyRigWorkflow::GetPluginBaseDir()
{
    const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("AutoMannyRig"));
    if (Plugin.IsValid())
    {
        return Plugin->GetBaseDir();
    }

    return FPaths::ConvertRelativePathToFull(FPaths::ProjectPluginsDir() / TEXT("AutoMannyRig"));
}

FString FAutoMannyRigWorkflow::GetRigScriptPath()
{
    return FPaths::ConvertRelativePathToFull(GetPluginBaseDir() / TEXT("Scripts/auto_manny_rig_blender.py"));
}

FString FAutoMannyRigWorkflow::MakeSafeAssetName(const FString& Name)
{
    FString Safe = Name;
    const FString InvalidChars = TEXT(" .,:;\\/-+*=!?@#$%^&()[]{}<>|'\"`~");
    for (int32 Index = 0; Index < Safe.Len(); ++Index)
    {
        if (InvalidChars.Contains(FString::Chr(Safe[Index])))
        {
            Safe[Index] = TEXT('_');
        }
    }
    return Safe.IsEmpty() ? TEXT("AutoMannyRigAsset") : Safe;
}

FAutoMannyRigRunResult FAutoMannyRigWorkflow::GenerateRiggedSkeletalMesh(
    UStaticMesh* StaticMesh,
    USkeletalMesh* ReferenceSkeletalMesh,
    const FString& BlenderExecutablePath,
    const FString& DestinationContentPath,
    const FString& WorkingDirectory)
{
    FAutoMannyRigRunResult Result;

    if (!StaticMesh)
    {
        Result.Error = TEXT("No Static Mesh selected.");
        return Result;
    }

    if (!ReferenceSkeletalMesh)
    {
        Result.Error = TEXT("No Manny/Quinn reference Skeletal Mesh selected. Select SKM_Manny, SKM_Quinn, or another UE mannequin-compatible Skeletal Mesh.");
        return Result;
    }

    if (!ReferenceSkeletalMesh->GetSkeleton())
    {
        Result.Error = FString::Printf(TEXT("Reference Skeletal Mesh has no USkeleton: %s"), *ReferenceSkeletalMesh->GetPathName());
        return Result;
    }

    if (BlenderExecutablePath.IsEmpty() || !FPaths::FileExists(BlenderExecutablePath))
    {
        Result.Error = TEXT("Blender executable not found. Install Blender or set the executable path manually.");
        return Result;
    }

    const FString ScriptPath = GetRigScriptPath();
    if (!FPaths::FileExists(ScriptPath))
    {
        Result.Error = FString::Printf(TEXT("Rig backend script not found: %s"), *ScriptPath);
        return Result;
    }

    if (!DestinationContentPath.StartsWith(TEXT("/Game")))
    {
        Result.Error = TEXT("Destination content path must start with /Game.");
        return Result;
    }

    FString DirectoryError;
    const FString SafeName = MakeSafeAssetName(StaticMesh->GetName());
    const FString SessionName = FString::Printf(TEXT("%s_%s"), *SafeName, *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
    const FString SessionDir = FPaths::ConvertRelativePathToFull(WorkingDirectory / SessionName);

    if (!EnsureDirectory(SessionDir, DirectoryError))
    {
        Result.Error = DirectoryError;
        return Result;
    }

    Result.ExportedFbxPath = SessionDir / FString::Printf(TEXT("%s_source.fbx"), *SafeName);
    Result.ReferenceFbxPath = SessionDir / FString::Printf(TEXT("%s_reference_skeleton.fbx"), *MakeSafeAssetName(ReferenceSkeletalMesh->GetName()));
    Result.RiggedFbxPath = SessionDir / FString::Printf(TEXT("SK_%s_AutoManny.fbx"), *SafeName);
    Result.ReportJsonPath = SessionDir / FString::Printf(TEXT("SK_%s_AutoManny_report.json"), *SafeName);

    FString ExportError;
    if (!ExportStaticMeshToFbx(StaticMesh, Result.ExportedFbxPath, ExportError))
    {
        Result.Error = ExportError;
        return Result;
    }

    FString ReferenceExportError;
    if (!ExportSkeletalMeshToFbx(ReferenceSkeletalMesh, Result.ReferenceFbxPath, ReferenceExportError))
    {
        Result.Error = ReferenceExportError;
        return Result;
    }

    FString BlenderLog;
    FString BlenderError;
    if (!RunBlenderBackend(BlenderExecutablePath, Result.ExportedFbxPath, Result.ReferenceFbxPath, Result.RiggedFbxPath, Result.ReportJsonPath, BlenderLog, BlenderError))
    {
        Result.Log = BlenderLog;
        Result.Error = BlenderError;
        return Result;
    }

    Result.Log = BlenderLog;

    FString ImportError;
    if (!ImportRiggedFbx(Result.RiggedFbxPath, ReferenceSkeletalMesh, DestinationContentPath, Result.ImportedAssetPath, ImportError))
    {
        Result.Error = ImportError;
        return Result;
    }

    Result.bSucceeded = true;
    return Result;
}

bool FAutoMannyRigWorkflow::ExportStaticMeshToFbx(UStaticMesh* StaticMesh, const FString& FbxPath, FString& OutError)
{
    if (!StaticMesh)
    {
        OutError = TEXT("Cannot export null Static Mesh.");
        return false;
    }

    UAssetExportTask* ExportTask = NewObject<UAssetExportTask>();
    ExportTask->Object = StaticMesh;
    ExportTask->Filename = FbxPath;
    ExportTask->bAutomated = true;
    ExportTask->bPrompt = false;
    ExportTask->bSelected = false;
    ExportTask->bReplaceIdentical = true;

    UFbxExportOption* ExportOptions = NewObject<UFbxExportOption>();
    ExportOptions->FbxExportCompatibility = EFbxExportCompatibility::FBX_2018;
    ExportTask->Options = ExportOptions;

    const bool bExported = UExporter::RunAssetExportTask(ExportTask);
    if (!bExported || !FPaths::FileExists(FbxPath))
    {
        OutError = FString::Printf(TEXT("Failed to export Static Mesh to FBX: %s"), *FbxPath);
        return false;
    }

    return true;
}

bool FAutoMannyRigWorkflow::ExportSkeletalMeshToFbx(USkeletalMesh* SkeletalMesh, const FString& FbxPath, FString& OutError)
{
    if (!SkeletalMesh)
    {
        OutError = TEXT("Cannot export null reference Skeletal Mesh.");
        return false;
    }

    UAssetExportTask* ExportTask = NewObject<UAssetExportTask>();
    ExportTask->Object = SkeletalMesh;
    ExportTask->Filename = FbxPath;
    ExportTask->bAutomated = true;
    ExportTask->bPrompt = false;
    ExportTask->bSelected = false;
    ExportTask->bReplaceIdentical = true;

    UFbxExportOption* ExportOptions = NewObject<UFbxExportOption>();
    ExportOptions->FbxExportCompatibility = EFbxExportCompatibility::FBX_2018;
    ExportTask->Options = ExportOptions;

    const bool bExported = UExporter::RunAssetExportTask(ExportTask);
    if (!bExported || !FPaths::FileExists(FbxPath))
    {
        OutError = FString::Printf(TEXT("Failed to export reference Skeletal Mesh to FBX: %s"), *FbxPath);
        return false;
    }

    return true;
}

bool FAutoMannyRigWorkflow::RunBlenderBackend(
    const FString& BlenderExecutablePath,
    const FString& InputFbxPath,
    const FString& ReferenceFbxPath,
    const FString& OutputFbxPath,
    const FString& ReportJsonPath,
    FString& OutLog,
    FString& OutError)
{
    void* ReadPipe = nullptr;
    void* WritePipe = nullptr;
    FPlatformProcess::CreatePipe(ReadPipe, WritePipe);

    const FString ScriptPath = GetRigScriptPath();
    const FString Arguments = FString::Printf(
        TEXT("--background --python \"%s\" -- \"%s\" \"%s\" \"%s\" \"%s\""),
        *ScriptPath,
        *InputFbxPath,
        *ReferenceFbxPath,
        *OutputFbxPath,
        *ReportJsonPath);

    uint32 ProcessId = 0;
    FProcHandle ProcessHandle = FPlatformProcess::CreateProc(
        *BlenderExecutablePath,
        *Arguments,
        false,
        true,
        true,
        &ProcessId,
        0,
        nullptr,
        WritePipe);

    if (!ProcessHandle.IsValid())
    {
        FPlatformProcess::ClosePipe(ReadPipe, WritePipe);
        OutError = FString::Printf(TEXT("Failed to launch Blender: %s"), *BlenderExecutablePath);
        return false;
    }

    while (FPlatformProcess::IsProcRunning(ProcessHandle))
    {
        OutLog += FPlatformProcess::ReadPipe(ReadPipe);
        FPlatformProcess::Sleep(0.1f);
    }

    OutLog += FPlatformProcess::ReadPipe(ReadPipe);

    int32 ReturnCode = 0;
    FPlatformProcess::GetProcReturnCode(ProcessHandle, &ReturnCode);
    FPlatformProcess::CloseProc(ProcessHandle);
    FPlatformProcess::ClosePipe(ReadPipe, WritePipe);

    if (ReturnCode != 0)
    {
        OutError = FString::Printf(TEXT("Blender rig backend failed with exit code %d."), ReturnCode);
        return false;
    }

    if (!FPaths::FileExists(OutputFbxPath))
    {
        OutError = FString::Printf(TEXT("Blender completed but did not create the rigged FBX: %s"), *OutputFbxPath);
        return false;
    }

    return true;
}

bool FAutoMannyRigWorkflow::ImportRiggedFbx(const FString& RiggedFbxPath, USkeletalMesh* ReferenceSkeletalMesh, const FString& DestinationContentPath, FString& OutImportedAssetPath, FString& OutError)
{
    if (!FPaths::FileExists(RiggedFbxPath))
    {
        OutError = FString::Printf(TEXT("Rigged FBX does not exist: %s"), *RiggedFbxPath);
        return false;
    }

    if (!ReferenceSkeletalMesh || !ReferenceSkeletalMesh->GetSkeleton())
    {
        OutError = TEXT("Cannot import rigged FBX because the reference Skeletal Mesh or Skeleton is invalid.");
        return false;
    }

    UAssetImportTask* ImportTask = NewObject<UAssetImportTask>();
    ImportTask->Filename = RiggedFbxPath;
    ImportTask->DestinationPath = DestinationContentPath;
    ImportTask->DestinationName = FPaths::GetBaseFilename(RiggedFbxPath);
    ImportTask->bAutomated = true;
    ImportTask->bAsync = false;
    ImportTask->bReplaceExisting = true;
    ImportTask->bSave = true;

    UFbxImportUI* ImportUI = NewObject<UFbxImportUI>();
    ImportUI->MeshTypeToImport = FBXIT_SkeletalMesh;
    ImportUI->OriginalImportType = FBXIT_SkeletalMesh;
    ImportUI->bImportAsSkeletal = true;
    ImportUI->bImportMesh = true;
    ImportUI->bImportAnimations = false;
    ImportUI->bCreatePhysicsAsset = true;
    ImportUI->Skeleton = ReferenceSkeletalMesh->GetSkeleton();
    ImportTask->Options = ImportUI;

    TArray<UAssetImportTask*> ImportTasks;
    ImportTasks.Add(ImportTask);

    FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
    AssetToolsModule.Get().ImportAssetTasks(ImportTasks);

    if (ImportTask->ImportedObjectPaths.Num() == 0)
    {
        OutError = TEXT("FBX import finished but no assets were created.");
        return false;
    }

    OutImportedAssetPath = ImportTask->ImportedObjectPaths[0];
    return true;
}

bool FAutoMannyRigWorkflow::EnsureDirectory(const FString& Directory, FString& OutError)
{
    if (Directory.IsEmpty())
    {
        OutError = TEXT("Working directory is empty.");
        return false;
    }

    if (!IFileManager::Get().MakeDirectory(*Directory, true))
    {
        OutError = FString::Printf(TEXT("Failed to create working directory: %s"), *Directory);
        return false;
    }

    return true;
}
