#include "AutoMannyRigModule.h"

#include "AutoMannyRigStyle.h"
#include "SAutoMannyRigPanel.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

static const FName AutoMannyRigTabName(TEXT("AutoMannyRig"));

#define LOCTEXT_NAMESPACE "FAutoMannyRigModule"

void FAutoMannyRigModule::StartupModule()
{
    FAutoMannyRigStyle::Initialize();

    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
        AutoMannyRigTabName,
        FOnSpawnTab::CreateRaw(this, &FAutoMannyRigModule::OnSpawnPluginTab))
        .SetDisplayName(LOCTEXT("AutoMannyRigTabTitle", "Auto Manny Rig"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);

    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FAutoMannyRigModule::RegisterMenus));
}

void FAutoMannyRigModule::ShutdownModule()
{
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);

    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(AutoMannyRigTabName);
    FAutoMannyRigStyle::Shutdown();
}

void FAutoMannyRigModule::OpenPluginWindow()
{
    FGlobalTabmanager::Get()->TryInvokeTab(AutoMannyRigTabName);
}

TSharedRef<SDockTab> FAutoMannyRigModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
    return SNew(SDockTab)
        .TabRole(ETabRole::NomadTab)
        [
            SNew(SAutoMannyRigPanel)
        ];
}

void FAutoMannyRigModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);

    UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
    FToolMenuSection& Section = ToolsMenu->FindOrAddSection(TEXT("AutoMannyRig"));
    Section.AddMenuEntry(
        TEXT("OpenAutoMannyRig"),
        LOCTEXT("OpenAutoMannyRigLabel", "Auto Manny Rig"),
        LOCTEXT("OpenAutoMannyRigTooltip", "Open the Auto Manny Rig MVP editor panel."),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateRaw(this, &FAutoMannyRigModule::OpenPluginWindow)));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FAutoMannyRigModule, AutoMannyRig)
