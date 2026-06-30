#pragma once

#include "CoreMinimal.h"

class FSlateStyleSet;

class FAutoMannyRigStyle
{
public:
    static void Initialize();
    static void Shutdown();
    static FName GetStyleSetName();

private:
    static TSharedPtr<FSlateStyleSet> StyleSet;
};
