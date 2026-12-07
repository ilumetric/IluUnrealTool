#include "IluCategoryOrderCustomization.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "GameFramework/Actor.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

TSet<FName> FIluCategoryOrderCustomization::RegisteredClassNames;
FDelegateHandle FIluCategoryOrderCustomization::AssetLoadedHandle;
FDelegateHandle FIluCategoryOrderCustomization::PreCompileHandle;
FDelegateHandle FIluCategoryOrderCustomization::PostEngineInitHandle;

namespace IluCategoryOrder
{
	/** Category key: no spaces, lower case / Ключ категории: без пробелов, в нижнем регистре. */
	static FString MakeKey(const FString& Category)
	{
		FString Key = Category;
		Key.ReplaceInline(TEXT(" "), TEXT(""));
		Key.ToLowerInline();
		return Key;
	}

	/** User order of the class and its parents, derived first / Порядок класса и его родителей, сначала потомок. */
	static TArray<FString> CollectOrder(const UClass* Class)
	{
		TArray<FString> Order;
#if WITH_EDITORONLY_DATA
		for (const UClass* Current = Class; Current; Current = Current->GetSuperClass())
		{
			if (const UBlueprint* Blueprint = Cast<UBlueprint>(Current->ClassGeneratedBy))
			{
				for (const FName& Category : Blueprint->CategorySorting)
				{
					Order.AddUnique(MakeKey(Category.ToString()));
				}
			}
		}
#endif
		return Order;
	}
}

TSharedRef<IDetailCustomization> FIluCategoryOrderCustomization::MakeInstance()
{
	return MakeShared<FIluCategoryOrderCustomization>();
}

void FIluCategoryOrderCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	const TArray<FString> Order = IluCategoryOrder::CollectOrder(DetailBuilder.GetBaseClass());
	if (Order.IsEmpty())
	{
		return;
	}

	DetailBuilder.SortCategories([Order](const TMap<FName, IDetailCategoryBuilder*>& AllCategories)
	{
		// Anchor: right after the Transform-priority categories, else above everything.
		// Якорь: сразу после категорий с приоритетом Transform, иначе выше всех.
		static const FName TransformCategory(TEXT("TransformCommon"));
		int32 Base = 0;
		if (IDetailCategoryBuilder* const* Transform = AllCategories.Find(TransformCategory))
		{
			Base = (*Transform)->GetSortOrder() + 100;
		}
		else
		{
			int32 MinOrder = MAX_int32;
			for (const TPair<FName, IDetailCategoryBuilder*>& Pair : AllCategories)
			{
				MinOrder = FMath::Min(MinOrder, Pair.Value->GetSortOrder());
			}
			Base = (MinOrder == MAX_int32 ? 0 : MinOrder) - Order.Num() - 1;
		}

		for (const TPair<FName, IDetailCategoryBuilder*>& Pair : AllCategories)
		{
			const FString Name = Pair.Key.ToString();
			int32 Index = Order.IndexOfByKey(IluCategoryOrder::MakeKey(Name));
			if (Index == INDEX_NONE)
			{
				// "Root|Sub" follows its root / «Корень|Подкатегория» идёт за корнем.
				FString Root;
				if (Name.Split(TEXT("|"), &Root, nullptr))
				{
					Index = Order.IndexOfByKey(IluCategoryOrder::MakeKey(Root));
				}
			}
			if (Index != INDEX_NONE)
			{
				Pair.Value->SetSortOrder(Base + Index);
			}
		}
	});
}

void FIluCategoryOrderCustomization::Startup()
{
	AssetLoadedHandle = FCoreUObjectDelegates::OnAssetLoaded.AddStatic(&FIluCategoryOrderCustomization::HandleAssetLoaded);
	PostEngineInitHandle = FCoreDelegates::GetOnPostEngineInit().AddStatic(&FIluCategoryOrderCustomization::HandlePostEngineInit);
}

void FIluCategoryOrderCustomization::Shutdown()
{
	FCoreUObjectDelegates::OnAssetLoaded.Remove(AssetLoadedHandle);
	FCoreDelegates::GetOnPostEngineInit().Remove(PostEngineInitHandle);
	if (GEditor && PreCompileHandle.IsValid())
	{
		GEditor->OnBlueprintPreCompile().Remove(PreCompileHandle);
	}
	PreCompileHandle.Reset();

	if (FPropertyEditorModule* PropertyEditor = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
	{
		for (const FName& ClassName : RegisteredClassNames)
		{
			PropertyEditor->UnregisterCustomClassLayout(ClassName);
		}
	}
	RegisteredClassNames.Reset();
}

void FIluCategoryOrderCustomization::HandlePostEngineInit()
{
	if (GEditor)
	{
		PreCompileHandle = GEditor->OnBlueprintPreCompile().AddStatic(&FIluCategoryOrderCustomization::HandleBlueprintPreCompile);
	}
	for (TObjectIterator<UBlueprint> It; It; ++It)
	{
		RegisterBlueprint(*It);
	}
}

void FIluCategoryOrderCustomization::HandleAssetLoaded(UObject* Asset)
{
	RegisterBlueprint(Cast<UBlueprint>(Asset));
}

void FIluCategoryOrderCustomization::HandleBlueprintPreCompile(UBlueprint* Blueprint)
{
	RegisterBlueprint(Blueprint);
}

void FIluCategoryOrderCustomization::RegisterBlueprint(const UBlueprint* Blueprint)
{
	if (!Blueprint || !Blueprint->GeneratedClass || !Blueprint->GeneratedClass->IsChildOf(AActor::StaticClass()))
	{
		return;
	}

	const FName ClassName = Blueprint->GeneratedClass->GetFName();
	if (RegisteredClassNames.Contains(ClassName))
	{
		return;
	}

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	if (PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(ClassName))
	{
		// Someone else customizes this class: leave it alone / Класс уже кастомизирует кто-то другой: не трогаем.
		return;
	}

	PropertyEditor.RegisterCustomClassLayout(ClassName, FOnGetDetailCustomizationInstance::CreateStatic(&FIluCategoryOrderCustomization::MakeInstance));
	RegisteredClassNames.Add(ClassName);
}
