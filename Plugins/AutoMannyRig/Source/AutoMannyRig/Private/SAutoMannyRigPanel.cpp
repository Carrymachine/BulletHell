#include "SAutoMannyRigPanel.h"

#include "AutoMannyRigWorkflow.h"
#include "AssetRegistry/AssetData.h"
#include "ContentBrowserModule.h"
#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "IContentBrowserSingleton.h"
#include "Misc/Paths.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SAutoMannyRigPanel"

void SAutoMannyRigPanel::Construct(const FArguments& InArgs)
{
    BlenderExecutablePath = FAutoMannyRigWorkflow::FindDefaultBlenderExecutable();
    ReferenceSkeletalMeshPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny");
    DestinationContentPath = TEXT("/Game/AutoMannyRig");
    WorkingDirectory = FPaths::ConvertRelativePathToFull(FPaths::ProjectIntermediateDir() / TEXT("AutoMannyRig"));
    StatusText = TEXT("Select an unrigged A-pose Static Mesh and SKM_Manny/SKM_Quinn in the Content Browser, then click Refresh Selection.");

    RefreshSelection();

    ChildSlot
    [
        SNew(SBorder)
        .Padding(12.0f)
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            [
                SNew(STextBlock)
                .Text(LOCTEXT("Title", "Auto Manny Rig MVP"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 8.0f, 0.0f, 6.0f)
            [
                SNew(STextBlock)
                .AutoWrapText(true)
                .Text(LOCTEXT("Subtitle", "Binds a selected Static Mesh to the actual UE mannequin Skeleton by exporting the target mesh and reference Manny/Quinn Skeletal Mesh, running Blender automatic weights, and importing against the reference USkeleton."))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 8.0f)
            [
                SNew(SSeparator)
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("SelectedMeshLabel", "Selected Static Mesh"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .Text(this, &SAutoMannyRigPanel::GetSelectedMeshText)
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("ReferenceMeshLabel", "Reference Skeletal Mesh"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .Text(this, &SAutoMannyRigPanel::GetReferenceMeshText)
            ]
            + SScrollBox::Slot()
            [
                SNew(SUniformGridPanel)
                .SlotPadding(FMargin(4.0f))
                + SUniformGridPanel::Slot(0, 0)
                [
                    SNew(SButton)
                    .Text(LOCTEXT("RefreshSelection", "Refresh Selection"))
                    .OnClicked(this, &SAutoMannyRigPanel::RefreshSelection)
                ]
                + SUniformGridPanel::Slot(1, 0)
                [
                    SNew(SButton)
                    .Text(LOCTEXT("Analyze", "Analyze"))
                    .OnClicked(this, &SAutoMannyRigPanel::AnalyzeSelection)
                ]
                + SUniformGridPanel::Slot(2, 0)
                [
                    SNew(SButton)
                    .Text(LOCTEXT("Generate", "Generate Rigged Mesh"))
                    .OnClicked(this, &SAutoMannyRigPanel::GenerateRig)
                ]
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 12.0f, 0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("SettingsLabel", "Settings"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("BlenderPathLabel", "Blender executable"))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SAssignNew(BlenderPathTextBox, SEditableTextBox)
                .Text(FText::FromString(BlenderExecutablePath))
                .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
                {
                    BlenderExecutablePath = NewText.ToString();
                })
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("ReferencePathLabel", "Reference Skeletal Mesh object path"))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SAssignNew(ReferenceMeshPathTextBox, SEditableTextBox)
                .Text(FText::FromString(ReferenceSkeletalMeshPath))
                .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
                {
                    ReferenceSkeletalMeshPath = NewText.ToString();
                    ReferenceSkeletalMesh.Reset();
                    ReferenceSkeletalMesh = ResolveReferenceSkeletalMesh();
                })
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("DestinationLabel", "Destination content path"))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SAssignNew(DestinationPathTextBox, SEditableTextBox)
                .Text(FText::FromString(DestinationContentPath))
                .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
                {
                    DestinationContentPath = NewText.ToString();
                })
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("WorkingDirLabel", "Working directory"))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SAssignNew(WorkingDirTextBox, SEditableTextBox)
                .Text(FText::FromString(WorkingDirectory))
                .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
                {
                    WorkingDirectory = NewText.ToString();
                })
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 8.0f)
            [
                SNew(SSeparator)
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("AnalysisLabel", "Analysis"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .AutoWrapText(true)
                .Text(this, &SAutoMannyRigPanel::GetAnalysisText)
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("StatusLabel", "Status"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SNew(STextBlock)
                .AutoWrapText(true)
                .Text(this, &SAutoMannyRigPanel::GetStatusText)
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 4.0f)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("LogLabel", "Run Log"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
            ]
            + SScrollBox::Slot()
            .Padding(0.0f, 2.0f, 0.0f, 8.0f)
            [
                SNew(SBox)
                .MinDesiredWidth(720.0f)
                .MinDesiredHeight(180.0f)
                [
                    SAssignNew(LogTextBox, SMultiLineEditableTextBox)
                    .IsReadOnly(true)
                    .AutoWrapText(true)
                    .Text(FText::FromString(LogText))
                ]
            ]
        ]
    ];
}

FReply SAutoMannyRigPanel::RefreshSelection()
{
    SelectedMesh = FindSelectedStaticMesh();
    if (USkeletalMesh* FoundReference = FindSelectedReferenceSkeletalMesh())
    {
        ReferenceSkeletalMesh = FoundReference;
        ReferenceSkeletalMeshPath = FoundReference->GetPathName();
        if (ReferenceMeshPathTextBox.IsValid())
        {
            ReferenceMeshPathTextBox->SetText(FText::FromString(ReferenceSkeletalMeshPath));
        }
    }
    else
    {
        ReferenceSkeletalMesh = ResolveReferenceSkeletalMesh();
    }

    if (SelectedMesh.IsValid())
    {
        Analysis = FAutoMannyRigWorkflow::AnalyzeStaticMesh(SelectedMesh.Get());
        SetStatus(FString::Printf(TEXT("Selected target %s. Reference: %s."), *SelectedMesh->GetName(), ReferenceSkeletalMesh.IsValid() ? *ReferenceSkeletalMesh->GetName() : TEXT("None")));
        AppendLog(FString::Printf(TEXT("Selected mesh: %s"), *Analysis.AssetPath));
        if (ReferenceSkeletalMesh.IsValid())
        {
            AppendLog(FString::Printf(TEXT("Reference skeletal mesh: %s"), *ReferenceSkeletalMesh->GetPathName()));
        }
    }
    else
    {
        Analysis = FAutoMannyRigAnalysis();
        SetStatus(TEXT("No Static Mesh selected. Select a target Static Mesh and a Manny/Quinn Skeletal Mesh in the Content Browser."));
    }
    return FReply::Handled();
}

FReply SAutoMannyRigPanel::AnalyzeSelection()
{
    if (!SelectedMesh.IsValid())
    {
        RefreshSelection();
    }

    if (!SelectedMesh.IsValid())
    {
        SetStatus(TEXT("Analyze failed: no Static Mesh selected."));
        return FReply::Handled();
    }

    Analysis = FAutoMannyRigWorkflow::AnalyzeStaticMesh(SelectedMesh.Get());
    AppendLog(BuildAnalysisText());
    SetStatus(TEXT("Analysis complete."));
    return FReply::Handled();
}

FReply SAutoMannyRigPanel::GenerateRig()
{
    if (BlenderPathTextBox.IsValid())
    {
        BlenderExecutablePath = BlenderPathTextBox->GetText().ToString();
    }
    if (DestinationPathTextBox.IsValid())
    {
        DestinationContentPath = DestinationPathTextBox->GetText().ToString();
    }
    if (WorkingDirTextBox.IsValid())
    {
        WorkingDirectory = WorkingDirTextBox->GetText().ToString();
    }
    if (ReferenceMeshPathTextBox.IsValid())
    {
        ReferenceSkeletalMeshPath = ReferenceMeshPathTextBox->GetText().ToString();
        ReferenceSkeletalMesh.Reset();
    }

    if (!SelectedMesh.IsValid())
    {
        RefreshSelection();
    }

    if (!SelectedMesh.IsValid())
    {
        SetStatus(TEXT("Generate failed: no Static Mesh selected."));
        return FReply::Handled();
    }

    ReferenceSkeletalMesh = ResolveReferenceSkeletalMesh();
    if (!ReferenceSkeletalMesh.IsValid())
    {
        SetStatus(TEXT("Generate failed: no reference Manny/Quinn Skeletal Mesh selected or loaded."));
        return FReply::Handled();
    }

    SetStatus(TEXT("Generating rig with the reference mannequin Skeleton. Unreal may pause while Blender runs."));
    AppendLog(TEXT("Starting rig generation..."));

    const FAutoMannyRigRunResult Result = FAutoMannyRigWorkflow::GenerateRiggedSkeletalMesh(
        SelectedMesh.Get(),
        ReferenceSkeletalMesh.Get(),
        BlenderExecutablePath,
        DestinationContentPath,
        WorkingDirectory);

    if (!Result.Log.IsEmpty())
    {
        AppendLog(Result.Log);
    }

    if (Result.bSucceeded)
    {
        AppendLog(FString::Printf(TEXT("Exported source FBX: %s"), *Result.ExportedFbxPath));
        AppendLog(FString::Printf(TEXT("Exported reference FBX: %s"), *Result.ReferenceFbxPath));
        AppendLog(FString::Printf(TEXT("Rigged FBX: %s"), *Result.RiggedFbxPath));
        AppendLog(FString::Printf(TEXT("Report JSON: %s"), *Result.ReportJsonPath));
        AppendLog(FString::Printf(TEXT("Imported asset: %s"), *Result.ImportedAssetPath));
        SetStatus(TEXT("Rig generation complete. The imported mesh is assigned to the reference mannequin Skeleton."));
    }
    else
    {
        AppendLog(FString::Printf(TEXT("ERROR: %s"), *Result.Error));
        SetStatus(Result.Error);
    }

    return FReply::Handled();
}

UStaticMesh* SAutoMannyRigPanel::FindSelectedStaticMesh() const
{
    FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
    TArray<FAssetData> SelectedAssets;
    ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);

    for (const FAssetData& AssetData : SelectedAssets)
    {
        if (AssetData.GetClass() == UStaticMesh::StaticClass() || AssetData.GetClass()->IsChildOf(UStaticMesh::StaticClass()))
        {
            return Cast<UStaticMesh>(AssetData.GetAsset());
        }
    }

    if (GEditor)
    {
        USelection* Selection = GEditor->GetSelectedObjects();
        if (Selection)
        {
            for (FSelectionIterator It(*Selection); It; ++It)
            {
                if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(*It))
                {
                    return StaticMesh;
                }
            }
        }
    }

    return nullptr;
}

USkeletalMesh* SAutoMannyRigPanel::FindSelectedReferenceSkeletalMesh() const
{
    FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
    TArray<FAssetData> SelectedAssets;
    ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);

    for (const FAssetData& AssetData : SelectedAssets)
    {
        if (AssetData.GetClass() == USkeletalMesh::StaticClass() || AssetData.GetClass()->IsChildOf(USkeletalMesh::StaticClass()))
        {
            return Cast<USkeletalMesh>(AssetData.GetAsset());
        }
    }

    if (GEditor)
    {
        USelection* Selection = GEditor->GetSelectedObjects();
        if (Selection)
        {
            for (FSelectionIterator It(*Selection); It; ++It)
            {
                if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(*It))
                {
                    return SkeletalMesh;
                }
            }
        }
    }

    return nullptr;
}

USkeletalMesh* SAutoMannyRigPanel::ResolveReferenceSkeletalMesh() const
{
    if (ReferenceSkeletalMesh.IsValid())
    {
        return ReferenceSkeletalMesh.Get();
    }

    FString ObjectPath = ReferenceSkeletalMeshPath.TrimStartAndEnd();
    if (ObjectPath.IsEmpty())
    {
        return nullptr;
    }

    if (USkeletalMesh* Loaded = LoadObject<USkeletalMesh>(nullptr, *ObjectPath))
    {
        return Loaded;
    }

    if (!ObjectPath.Contains(TEXT(".")))
    {
        const FString AssetName = FPaths::GetBaseFilename(ObjectPath);
        const FString FullObjectPath = FString::Printf(TEXT("%s.%s"), *ObjectPath, *AssetName);
        return LoadObject<USkeletalMesh>(nullptr, *FullObjectPath);
    }

    return nullptr;
}

void SAutoMannyRigPanel::SetStatus(const FString& NewStatus)
{
    StatusText = NewStatus;
}

void SAutoMannyRigPanel::AppendLog(const FString& Line)
{
    if (!LogText.IsEmpty())
    {
        LogText += TEXT("\n");
    }
    LogText += Line;

    if (LogTextBox.IsValid())
    {
        LogTextBox->SetText(FText::FromString(LogText));
    }
}

FString SAutoMannyRigPanel::BuildAnalysisText() const
{
    if (!Analysis.bHasMesh)
    {
        return TEXT("No analysis available.");
    }

    FString Text = FString::Printf(
        TEXT("Asset: %s\nBounds min: %s\nBounds max: %s\nSize: width %.2f, depth %.2f, height %.2f"),
        *Analysis.AssetPath,
        *Analysis.BoundsMin.ToString(),
        *Analysis.BoundsMax.ToString(),
        Analysis.Width,
        Analysis.Depth,
        Analysis.Height);

    for (const FString& Warning : Analysis.Warnings)
    {
        Text += FString::Printf(TEXT("\nWarning: %s"), *Warning);
    }

    return Text;
}

FText SAutoMannyRigPanel::GetSelectedMeshText() const
{
    return SelectedMesh.IsValid()
        ? FText::FromString(SelectedMesh->GetPathName())
        : LOCTEXT("NoMeshSelected", "None");
}

FText SAutoMannyRigPanel::GetReferenceMeshText() const
{
    return ReferenceSkeletalMesh.IsValid()
        ? FText::FromString(ReferenceSkeletalMesh->GetPathName())
        : FText::FromString(FString::Printf(TEXT("None loaded (%s)"), *ReferenceSkeletalMeshPath));
}

FText SAutoMannyRigPanel::GetAnalysisText() const
{
    return FText::FromString(BuildAnalysisText());
}

FText SAutoMannyRigPanel::GetStatusText() const
{
    return FText::FromString(StatusText);
}

#undef LOCTEXT_NAMESPACE
