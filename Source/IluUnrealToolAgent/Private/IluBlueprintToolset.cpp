#include "IluBlueprintToolset.h"
#include "IluUnrealToolCore.h"

#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "ScopedTransaction.h"
#include "UObject/Script.h"

FString UIluBlueprintToolset::GetCategoryOrder(UBlueprint* Blueprint)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}
	TArray<FString> Names;
	for (const FName& Category : Blueprint->CategorySorting)
	{
		Names.Add(Category.ToString());
	}
	return FString::Printf(TEXT("OK: %s, %d categories in the user order: %s"), *Blueprint->GetName(), Names.Num(), *FString::Join(Names, TEXT("; ")));
}

FString UIluBlueprintToolset::SetCategoryOrder(UBlueprint* Blueprint, const TArray<FString>& Categories)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}

	TArray<FName> NewOrder;
	for (const FString& Category : Categories)
	{
		const FString Trimmed = Category.TrimStartAndEnd();
		if (Trimmed.IsEmpty())
		{
			return TEXT("Error: a category name is empty.");
		}
		NewOrder.AddUnique(FName(*Trimmed));
	}

	Blueprint->Modify();
	Blueprint->CategorySorting = NewOrder;
	FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

	UE_LOG(LogIluUnrealTool, Log, TEXT("%s: порядок категорий — %s."), *Blueprint->GetName(), *FString::Join(Categories, TEXT("; ")));
	return FString::Printf(TEXT("OK: %s: %d categories in the user order. Compile and save the Blueprint."), *Blueprint->GetName(), NewOrder.Num());
}

FString UIluBlueprintToolset::CallFunction(UObject* Object, FName FunctionName)
{
	if (!Object)
	{
		return TEXT("Error: Object is null.");
	}
	UFunction* Function = Object->FindFunction(FunctionName);
	if (!Function)
	{
		return FString::Printf(TEXT("Error: %s (%s) has no function '%s'."), *Object->GetName(), *Object->GetClass()->GetName(), *FunctionName.ToString());
	}
	if (Function->NumParms != 0)
	{
		return FString::Printf(TEXT("Error: %s.%s takes parameters or returns a value; only functions without parameters are supported."),
			*Object->GetClass()->GetName(), *FunctionName.ToString());
	}

	{
		const FScopedTransaction Transaction(FText::FromString(FString::Printf(TEXT("Call %s"), *FunctionName.ToString())));
		FEditorScriptExecutionGuard ScriptGuard;
		Object->ProcessEvent(Function, nullptr);
	}

	UE_LOG(LogIluUnrealTool, Log, TEXT("%s: вызвана функция «%s»."), *Object->GetName(), *FunctionName.ToString());
	return FString::Printf(TEXT("OK: %s.%s called."), *Object->GetName(), *FunctionName.ToString());
}
