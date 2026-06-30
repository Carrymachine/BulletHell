#include "AutoMannyRigStyle.h"

#include "Interfaces/IPluginManager.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"

TSharedPtr<FSlateStyleSet> FAutoMannyRigStyle::StyleSet;

void FAutoMannyRigStyle::Initialize()
{
    if (StyleSet.IsValid())
    {
        return;
    }

    StyleSet = MakeShared<FSlateStyleSet>("AutoMannyRigStyle");
    StyleSet->SetContentRoot(IPluginManager::Get().FindPlugin(TEXT("AutoMannyRig"))->GetBaseDir());
    FSlateStyleRegistry::RegisterSlateStyle(*StyleSet.Get());
}

void FAutoMannyRigStyle::Shutdown()
{
    if (StyleSet.IsValid())
    {
        FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet.Get());
        ensure(StyleSet.IsUnique());
        StyleSet.Reset();
    }
}

FName FAutoMannyRigStyle::GetStyleSetName()
{
    static FName StyleSetName(TEXT("AutoMannyRigStyle"));
    return StyleSetName;
}
