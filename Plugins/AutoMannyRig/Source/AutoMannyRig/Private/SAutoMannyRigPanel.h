#pragma once

#include "CoreMinimal.h"
#include "AutoMannyRigTypes.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SMultiLineEditableTextBox;
class USkeletalMesh;
class UStaticMesh;

class SAutoMannyRigPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAutoMannyRigPanel) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    FReply RefreshSelection();
    FReply AnalyzeSelection();
    FReply GenerateRig();

    UStaticMesh* FindSelectedStaticMesh() const;
    USkeletalMesh* FindSelectedReferenceSkeletalMesh() const;
    USkeletalMesh* ResolveReferenceSkeletalMesh() const;
    void SetStatus(const FString& NewStatus);
    void AppendLog(const FString& Line);
    FString BuildAnalysisText() const;

    FText GetSelectedMeshText() const;
    FText GetReferenceMeshText() const;
    FText GetAnalysisText() const;
    FText GetStatusText() const;

    TWeakObjectPtr<UStaticMesh> SelectedMesh;
    TWeakObjectPtr<USkeletalMesh> ReferenceSkeletalMesh;
    FAutoMannyRigAnalysis Analysis;
    FString BlenderExecutablePath;
    FString ReferenceSkeletalMeshPath;
    FString DestinationContentPath;
    FString WorkingDirectory;
    FString StatusText;
    FString LogText;

    TSharedPtr<SEditableTextBox> BlenderPathTextBox;
    TSharedPtr<SEditableTextBox> ReferenceMeshPathTextBox;
    TSharedPtr<SEditableTextBox> DestinationPathTextBox;
    TSharedPtr<SEditableTextBox> WorkingDirTextBox;
    TSharedPtr<SMultiLineEditableTextBox> LogTextBox;
};
