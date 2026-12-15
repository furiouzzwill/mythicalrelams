#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

class FMythicalRealmsModule final : public FDefaultGameModuleImpl
{
#if WITH_EDITOR
public:
    virtual void StartupModule() override
    {
        FCoreDelegates::OnPostEngineInit.AddRaw(this, &FMythicalRealmsModule::CreateRealmMaterial);
    }

    virtual void ShutdownModule() override
    {
        FCoreDelegates::OnPostEngineInit.RemoveAll(this);
    }

private:
    // Generate an editable material using the installed engine's package format.
    // Never replace an existing asset or mutate the project during a cook.
    void CreateRealmMaterial()
    {
        if (!GIsEditor || IsRunningCommandlet())
        {
            return;
        }

        const FString PackageName(TEXT("/Game/M_Realm"));
        if (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName))
        {
            return;
        }

        UPackage* Package = CreatePackage(*PackageName);
        UMaterial* Material = NewObject<UMaterial>(Package, TEXT("M_Realm"),
            RF_Public | RF_Standalone | RF_Transactional);
        Material->PreEditChange(nullptr);
        Material->TwoSided = true;

        auto* Tint = NewObject<UMaterialExpressionVertexColor>(Material);
        Tint->MaterialExpressionEditorX = -600;
        Material->GetExpressionCollection().AddExpression(Tint);
        Material->GetEditorOnlyData()->BaseColor.Connect(0, Tint);

        // Keep a hint of the surface color under roofs and among dense trees.
        auto* Fill = NewObject<UMaterialExpressionMultiply>(Material);
        Fill->MaterialExpressionEditorX = -300;
        Fill->MaterialExpressionEditorY = 240;
        Fill->A.Connect(0, Tint);
        Fill->ConstB = 0.035f;
        Material->GetExpressionCollection().AddExpression(Fill);
        Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Fill);

        Material->PostEditChange();
        FAssetRegistryModule::AssetCreated(Material);
        Material->MarkPackageDirty();

        const FString Filename = FPackageName::LongPackageNameToFilename(
            PackageName, FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        if (!UPackage::SavePackage(Package, Material, *Filename, Args))
        {
            UE_LOG(LogTemp, Error, TEXT("Could not write %s. Save M_Realm in the editor before cooking."), *Filename);
        }
    }
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMythicalRealmsModule, MythicalRealms, "MythicalRealms");
