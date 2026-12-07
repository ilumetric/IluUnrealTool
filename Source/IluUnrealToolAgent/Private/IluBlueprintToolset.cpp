#include "IluBlueprintToolset.h"
#include "IluUnrealToolCore.h"

#include "AssetToolsModule.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/UserDefinedEnum.h"
#include "Factories/EnumFactory.h"
#include "IAssetTools.h"
#include "K2Node_CustomEvent.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/EnumEditorUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "ScopedTransaction.h"
#include "UObject/Script.h"

namespace IluBlueprintEnum
{
	/** Entries must be non-empty and unique. / Элементы — непустые и уникальные. */
	static bool ValidateEntries(const TArray<FString>& Entries, FString& OutError)
	{
		if (Entries.IsEmpty())
		{
			OutError = TEXT("Error: Entries is empty.");
			return false;
		}
		if (Entries.Num() > 255)
		{
			OutError = TEXT("Error: a Blueprint enum holds at most 255 entries.");
			return false;
		}
		TSet<FString> Seen;
		for (const FString& Entry : Entries)
		{
			if (Entry.TrimStartAndEnd().IsEmpty())
			{
				OutError = TEXT("Error: an entry is empty.");
				return false;
			}
			bool bAlreadySeen = false;
			Seen.Add(Entry, &bAlreadySeen);
			if (bAlreadySeen)
			{
				OutError = FString::Printf(TEXT("Error: duplicate entry '%s'."), *Entry);
				return false;
			}
		}
		return true;
	}

	/** Number of entries without the hidden _MAX. / Число элементов без скрытого _MAX. */
	static int32 NumEntries(const UEnum* Enum)
	{
		return Enum->NumEnums() - (Enum->ContainsExistingMax() ? 1 : 0);
	}

	static FString Describe(const UEnum* Enum)
	{
		TArray<FString> Parts;
		for (int32 Index = 0; Index < NumEntries(Enum); ++Index)
		{
			Parts.Add(FString::Printf(TEXT("%d=%s (%s)"), Index,
				*Enum->GetDisplayNameTextByIndex(Index).ToString(), *Enum->GetNameStringByIndex(Index)));
		}
		return FString::Join(Parts, TEXT(", "));
	}

	static FString ApplyEntries(UUserDefinedEnum* Enum, const TArray<FString>& Entries)
	{
		while (NumEntries(Enum) < Entries.Num())
		{
			FEnumEditorUtils::AddNewEnumeratorForUserDefinedEnum(Enum);
		}
		while (NumEntries(Enum) > Entries.Num())
		{
			FEnumEditorUtils::RemoveEnumeratorFromUserDefinedEnum(Enum, NumEntries(Enum) - 1);
		}

		// Сначала временные имена: иначе перестановка (A, B → B, A) упрётся в проверку уникальности.
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			FEnumEditorUtils::SetEnumeratorDisplayName(Enum, Index, FText::FromString(FString::Printf(TEXT("__IluTmp_%d"), Index)));
		}
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			if (!FEnumEditorUtils::SetEnumeratorDisplayName(Enum, Index, FText::FromString(Entries[Index])))
			{
				return FString::Printf(TEXT("Error: the engine rejected display name '%s' (index %d)."), *Entries[Index], Index);
			}
		}

		Enum->MarkPackageDirty();
		return FString();
	}
}

namespace IluBlueprintVariable
{
	/** Turns a type string into a Blueprint pin type. / Строка типа → тип пина Blueprint. */
	static bool ResolvePinType(const FString& Type, FEdGraphPinType& OutType, FString& OutError)
	{
		const FString Key = Type.TrimStartAndEnd();
		const FString Lower = Key.ToLower();

		static const TMap<FString, FName> Primitives = {
			{ TEXT("bool"), UEdGraphSchema_K2::PC_Boolean },
			{ TEXT("byte"), UEdGraphSchema_K2::PC_Byte },
			{ TEXT("int"), UEdGraphSchema_K2::PC_Int },
			{ TEXT("int64"), UEdGraphSchema_K2::PC_Int64 },
			{ TEXT("name"), UEdGraphSchema_K2::PC_Name },
			{ TEXT("string"), UEdGraphSchema_K2::PC_String },
			{ TEXT("text"), UEdGraphSchema_K2::PC_Text },
		};
		if (const FName* Category = Primitives.Find(Lower))
		{
			OutType.PinCategory = *Category;
			return true;
		}
		if (Lower == TEXT("float") || Lower == TEXT("double") || Lower == TEXT("real"))
		{
			// В Blueprint UE5 float — это real/double.
			OutType.PinCategory = UEdGraphSchema_K2::PC_Real;
			OutType.PinSubCategory = UEdGraphSchema_K2::PC_Double;
			return true;
		}

		// Путь без имени объекта (/Game/X/E_Y) дополняем до /Game/X/E_Y.E_Y.
		FString ObjectPath = Key;
		if (!ObjectPath.Contains(TEXT(".")))
		{
			ObjectPath = ObjectPath + TEXT(".") + FPackageName::GetShortName(ObjectPath);
		}
		UObject* TypeObject = FSoftObjectPath(ObjectPath).TryLoad();
		if (const UBlueprint* TypeBlueprint = Cast<UBlueprint>(TypeObject))
		{
			TypeObject = TypeBlueprint->GeneratedClass;
		}

		if (const UEnum* Enum = Cast<UEnum>(TypeObject))
		{
			if (!UEdGraphSchema_K2::IsAllowableBlueprintVariableType(Enum))
			{
				OutError = FString::Printf(TEXT("Error: enum %s is not a Blueprint type."), *Key);
				return false;
			}
			OutType.PinCategory = UEdGraphSchema_K2::PC_Byte;
			OutType.PinSubCategoryObject = const_cast<UEnum*>(Enum);
			return true;
		}
		if (const UScriptStruct* Struct = Cast<UScriptStruct>(TypeObject))
		{
			if (!UEdGraphSchema_K2::IsAllowableBlueprintVariableType(Struct))
			{
				OutError = FString::Printf(TEXT("Error: struct %s is not a Blueprint type."), *Key);
				return false;
			}
			OutType.PinCategory = UEdGraphSchema_K2::PC_Struct;
			OutType.PinSubCategoryObject = const_cast<UScriptStruct*>(Struct);
			return true;
		}
		if (const UClass* Class = Cast<UClass>(TypeObject))
		{
			if (!UEdGraphSchema_K2::IsAllowableBlueprintVariableType(Class))
			{
				OutError = FString::Printf(TEXT("Error: class %s is not a Blueprint type."), *Key);
				return false;
			}
			OutType.PinCategory = UEdGraphSchema_K2::PC_Object;
			OutType.PinSubCategoryObject = const_cast<UClass*>(Class);
			return true;
		}

		OutError = FString::Printf(TEXT("Error: unknown type '%s' (expected bool, byte, int, int64, float, name, string, text, ")
			TEXT("or a path to an enum, struct or class)."), *Key);
		return false;
	}
}

FString UIluBlueprintToolset::CreateEnum(const FString& AssetPath, const TArray<FString>& Entries)
{
	FString Error;
	if (!IluBlueprintEnum::ValidateEntries(Entries, Error))
	{
		return Error;
	}

	const FString PackageName = FPackageName::ObjectPathToPackageName(AssetPath.TrimStartAndEnd());
	FText Reason;
	if (!FPackageName::IsValidLongPackageName(PackageName, false, &Reason))
	{
		return FString::Printf(TEXT("Error: invalid asset path '%s': %s"), *AssetPath, *Reason.ToString());
	}
	if (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName))
	{
		return FString::Printf(TEXT("Error: %s already exists. Use SetEnumEntries to change it."), *PackageName);
	}

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	UEnumFactory* Factory = NewObject<UEnumFactory>();
	UUserDefinedEnum* Enum = Cast<UUserDefinedEnum>(AssetTools.CreateAsset(
		FPackageName::GetShortName(PackageName), FPackageName::GetLongPackagePath(PackageName), UUserDefinedEnum::StaticClass(), Factory));
	if (!Enum)
	{
		return FString::Printf(TEXT("Error: the engine did not create %s."), *PackageName);
	}

	Error = IluBlueprintEnum::ApplyEntries(Enum, Entries);
	if (!Error.IsEmpty())
	{
		return Error;
	}

	UE_LOG(LogIluUnrealTool, Log, TEXT("Создан энум %s: %d элементов."), *PackageName, Entries.Num());
	return FString::Printf(TEXT("OK: created %s (not saved): %s"), *Enum->GetPathName(), *IluBlueprintEnum::Describe(Enum));
}

FString UIluBlueprintToolset::SetEnumEntries(UUserDefinedEnum* Enum, const TArray<FString>& Entries)
{
	if (!Enum)
	{
		return TEXT("Error: Enum is not a Blueprint enum (UserDefinedEnum).");
	}
	FString Error;
	if (!IluBlueprintEnum::ValidateEntries(Entries, Error))
	{
		return Error;
	}

	const int32 Before = IluBlueprintEnum::NumEntries(Enum);
	Error = IluBlueprintEnum::ApplyEntries(Enum, Entries);
	if (!Error.IsEmpty())
	{
		return Error;
	}

	UE_LOG(LogIluUnrealTool, Log, TEXT("Энум %s: элементов было %d, стало %d."), *Enum->GetPathName(), Before, Entries.Num());
	return FString::Printf(TEXT("OK: %s (was %d entries, not saved): %s"), *Enum->GetPathName(), Before, *IluBlueprintEnum::Describe(Enum));
}

FString UIluBlueprintToolset::GetEnumEntries(UEnum* Enum)
{
	if (!Enum)
	{
		return TEXT("Error: Enum is null.");
	}
	return FString::Printf(TEXT("OK: %s, %d entries: %s"), *Enum->GetPathName(), IluBlueprintEnum::NumEntries(Enum),
		*IluBlueprintEnum::Describe(Enum));
}

FString UIluBlueprintToolset::SetVariableType(UBlueprint* Blueprint, FName VariableName, const FString& Type)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}
	const int32 VarIndex = FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VariableName);
	if (VarIndex == INDEX_NONE)
	{
		return FString::Printf(TEXT("Error: %s has no member variable '%s' (inherited and local variables are not supported)."),
			*Blueprint->GetName(), *VariableName.ToString());
	}

	const FEdGraphPinType OldType = Blueprint->NewVariables[VarIndex].VarType;
	if (OldType.IsMap())
	{
		return TEXT("Error: map variables are not supported (the value type is ambiguous).");
	}

	FEdGraphPinType NewType;
	FString Error;
	if (!IluBlueprintVariable::ResolvePinType(Type, NewType, Error))
	{
		return Error;
	}
	NewType.ContainerType = OldType.ContainerType;
	if (OldType == NewType)
	{
		return FString::Printf(TEXT("OK: '%s' already has this type, nothing changed."), *VariableName.ToString());
	}

	// Если переменная уже стоит в графах, движок спрашивает подтверждение модальным окном — через MCP оно повесит редактор.
	// На время вызова помечаем диалог подавленным (как галка «не спрашивать»), потом возвращаем как было.
	const TCHAR* DialogSection = TEXT("SuppressableDialogs");
	const TCHAR* DialogKey = TEXT("ChangeVariableType_Warning");
	bool bWasSuppressed = false;
	const bool bHadKey = GConfig->GetBool(DialogSection, DialogKey, bWasSuppressed, GEditorPerProjectIni);
	GConfig->SetBool(DialogSection, DialogKey, true, GEditorPerProjectIni);

	FBlueprintEditorUtils::ChangeMemberVariableType(Blueprint, VariableName, NewType);

	if (bHadKey)
	{
		GConfig->SetBool(DialogSection, DialogKey, bWasSuppressed, GEditorPerProjectIni);
	}
	else
	{
		GConfig->RemoveKey(DialogSection, DialogKey, GEditorPerProjectIni);
	}

	const int32 NewIndex = FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VariableName);
	if (NewIndex == INDEX_NONE || Blueprint->NewVariables[NewIndex].VarType != NewType)
	{
		UE_LOG(LogIluUnrealTool, Warning, TEXT("%s: тип переменной «%s» не сменился."), *Blueprint->GetName(), *VariableName.ToString());
		return FString::Printf(TEXT("Error: the engine did not change the type of '%s'."), *VariableName.ToString());
	}

	UE_LOG(LogIluUnrealTool, Log, TEXT("%s: переменная «%s» → %s."), *Blueprint->GetName(), *VariableName.ToString(), *Type);
	return FString::Printf(TEXT("OK: %s.%s is now %s. Compile and save the Blueprint; instance values of this variable were reset."),
		*Blueprint->GetName(), *VariableName.ToString(), *Type);
}

FString UIluBlueprintToolset::SetVariableMetadata(UBlueprint* Blueprint, FName VariableName, FName Key, const FString& Value)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}
	if (Key.IsNone())
	{
		return TEXT("Error: Key is empty.");
	}
	if (FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VariableName) == INDEX_NONE)
	{
		return FString::Printf(TEXT("Error: %s has no member variable '%s' (inherited and local variables are not supported)."),
			*Blueprint->GetName(), *VariableName.ToString());
	}

	if (Value.IsEmpty())
	{
		FBlueprintEditorUtils::RemoveBlueprintVariableMetaData(Blueprint, VariableName, nullptr, Key);
	}
	else
	{
		FBlueprintEditorUtils::SetBlueprintVariableMetaData(Blueprint, VariableName, nullptr, Key, Value);
	}
	FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

	UE_LOG(LogIluUnrealTool, Log, TEXT("%s: переменная «%s», метаданные %s = «%s»."), *Blueprint->GetName(), *VariableName.ToString(),
		*Key.ToString(), *Value);
	return Value.IsEmpty()
		? FString::Printf(TEXT("OK: %s.%s: removed '%s'. Compile and save the Blueprint."), *Blueprint->GetName(), *VariableName.ToString(), *Key.ToString())
		: FString::Printf(TEXT("OK: %s.%s: %s = %s. Compile and save the Blueprint."), *Blueprint->GetName(), *VariableName.ToString(), *Key.ToString(), *Value);
}

FString UIluBlueprintToolset::GetVariableMetadata(UBlueprint* Blueprint, FName VariableName)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}
	const int32 VarIndex = FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VariableName);
	if (VarIndex == INDEX_NONE)
	{
		return FString::Printf(TEXT("Error: %s has no member variable '%s' (inherited and local variables are not supported)."),
			*Blueprint->GetName(), *VariableName.ToString());
	}

	const FBPVariableDescription& Variable = Blueprint->NewVariables[VarIndex];
	TArray<FString> Parts;
	for (const FBPVariableMetaDataEntry& Entry : Variable.MetaDataArray)
	{
		Parts.Add(FString::Printf(TEXT("%s = %s"), *Entry.DataKey.ToString(), *Entry.DataValue));
	}
	return FString::Printf(TEXT("OK: %s.%s, category '%s', %d entries: %s"), *Blueprint->GetName(), *VariableName.ToString(),
		*Variable.Category.ToString(), Parts.Num(), *FString::Join(Parts, TEXT("; ")));
}

FString UIluBlueprintToolset::SetFunctionMetadata(UBlueprint* Blueprint, FName FunctionName, bool bCallInEditor, const FString& Description, const FString& Category)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}

	const TCHAR* Kind = nullptr;
	FKismetUserDeclaredFunctionMetadata* MetaData = nullptr;

	for (UEdGraph* Graph : Blueprint->FunctionGraphs)
	{
		if (Graph && Graph->GetFName() == FunctionName)
		{
			MetaData = FBlueprintEditorUtils::GetGraphFunctionMetaData(Graph);
			if (MetaData)
			{
				FBlueprintEditorUtils::ModifyFunctionMetaData(Graph);
				Kind = TEXT("function");
			}
			break;
		}
	}

	if (!MetaData)
	{
		for (UEdGraph* Graph : Blueprint->UbergraphPages)
		{
			if (!Graph)
			{
				continue;
			}
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				UK2Node_CustomEvent* Event = Cast<UK2Node_CustomEvent>(Node);
				if (Event && Event->CustomFunctionName == FunctionName)
				{
					Event->Modify();
					Event->bCallInEditor = bCallInEditor;
					MetaData = &Event->GetUserDefinedMetaData();
					Kind = TEXT("custom event");
					break;
				}
			}
			if (MetaData)
			{
				break;
			}
		}
	}

	if (!MetaData)
	{
		return FString::Printf(TEXT("Error: %s has no function graph or custom event '%s' (inherited functions are not supported)."),
			*Blueprint->GetName(), *FunctionName.ToString());
	}

	MetaData->bCallInEditor = bCallInEditor;
	MetaData->ToolTip = FText::FromString(Description);
	if (!Category.IsEmpty())
	{
		MetaData->Category = FText::FromString(Category);
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

	UE_LOG(LogIluUnrealTool, Log, TEXT("%s: %s «%s», Call In Editor = %d."), *Blueprint->GetName(), Kind, *FunctionName.ToString(), bCallInEditor ? 1 : 0);
	return FString::Printf(TEXT("OK: %s.%s (%s): Call In Editor = %s, category '%s'. Compile and save the Blueprint."), *Blueprint->GetName(),
		*FunctionName.ToString(), Kind, bCallInEditor ? TEXT("true") : TEXT("false"), *MetaData->Category.ToString());
}

FString UIluBlueprintToolset::GetFunctionMetadata(UBlueprint* Blueprint, FName FunctionName)
{
	if (!Blueprint)
	{
		return TEXT("Error: Blueprint is null.");
	}

	for (UEdGraph* Graph : Blueprint->FunctionGraphs)
	{
		if (Graph && Graph->GetFName() == FunctionName)
		{
			if (const FKismetUserDeclaredFunctionMetadata* MetaData = FBlueprintEditorUtils::GetGraphFunctionMetaData(Graph))
			{
				return FString::Printf(TEXT("OK: %s.%s (function): Call In Editor = %s, category '%s', description: %s"), *Blueprint->GetName(),
					*FunctionName.ToString(), MetaData->bCallInEditor ? TEXT("true") : TEXT("false"), *MetaData->Category.ToString(), *MetaData->ToolTip.ToString());
			}
		}
	}
	for (UEdGraph* Graph : Blueprint->UbergraphPages)
	{
		if (!Graph)
		{
			continue;
		}
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			UK2Node_CustomEvent* Event = Cast<UK2Node_CustomEvent>(Node);
			if (Event && Event->CustomFunctionName == FunctionName)
			{
				const FKismetUserDeclaredFunctionMetadata& MetaData = Event->GetUserDefinedMetaData();
				return FString::Printf(TEXT("OK: %s.%s (custom event): Call In Editor = %s, category '%s', description: %s"), *Blueprint->GetName(),
					*FunctionName.ToString(), Event->bCallInEditor ? TEXT("true") : TEXT("false"), *MetaData.Category.ToString(), *MetaData.ToolTip.ToString());
			}
		}
	}
	return FString::Printf(TEXT("Error: %s has no function graph or custom event '%s' (inherited functions are not supported)."),
		*Blueprint->GetName(), *FunctionName.ToString());
}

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
