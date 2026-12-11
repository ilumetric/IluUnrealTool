#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "IluBlueprintToolset.generated.h"

class UBlueprint;

/**
 * Blueprint helpers for MCP that the stock BlueprintToolsets lack: reading and setting the whole category order and calling
 * parameterless (Call In Editor) functions. Enums, variable types / flags and function flags are stock since UE 5.9.
 * Помощники для Blueprint через MCP — то, чего нет в штатных BlueprintToolsets: порядок категорий целиком и вызов функций
 * без параметров (Call In Editor). Энумы, типы и флаги переменных, флаги функций с UE 5.9 — штатные.
 */
UCLASS()
class UIluBlueprintToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/**
	 * Read-only: the user category order of a Blueprint (what dragging categories in My Blueprint stores). The Details panel
	 * of a placed actor shows the listed categories first, in this order, above every other category.
	 * Только чтение: пользовательский порядок категорий Blueprint (то, что сохраняет перетаскивание категорий в My Blueprint).
	 * Details расставленного актора показывает перечисленные категории первыми, в этом порядке, выше всех остальных.
	 * @param Blueprint The Blueprint.
	 * @return "OK: ..." with the ordered list or an error description.
	 */
	UFUNCTION(meta = (AICallable), Category = "IluBlueprintToolset")
	static FString GetCategoryOrder(UBlueprint* Blueprint);

	/**
	 * Sets the user category order of a Blueprint: the Details panel of a placed actor shows these categories first, in this
	 * order (after Transform and other high-priority sections). Names are display names ("My Category", not "MyCategory");
	 * a nested category is matched by its FULL path, so list every sub-category too: "Module", "Module|Size", "Module|Bevel".
	 * The Blueprint editor rewrites the list when categories are added or removed there. Compile and save afterwards.
	 * Задаёт пользовательский порядок категорий Blueprint: Details расставленного актора показывает эти категории первыми,
	 * в этом порядке (после Transform и других приоритетных разделов). Имена — отображаемые («My Category», не «MyCategory»);
	 * вложенная категория сравнивается по ПОЛНОМУ пути, поэтому перечисляй и подкатегории: «Module», «Module|Size».
	 * Редактор Blueprint переписывает список, когда в нём добавляют или удаляют категории. После — скомпилировать и сохранить.
	 * @param Blueprint The Blueprint.
	 * @param Categories Category display names in the wanted order; an empty array clears the order.
	 * @return "OK: ..." or an error description.
	 */
	UFUNCTION(meta = (AICallable), Category = "IluBlueprintToolset")
	static FString SetCategoryOrder(UBlueprint* Blueprint, const TArray<FString>& Categories);

	/**
	 * Calls a function WITHOUT parameters on an object by name, in the editor — the same as pressing its Call In Editor button
	 * in the Details panel, but without touching the UI. Works for Blueprint and native functions (e.g. a placed actor's
	 * "Save" button). Runs inside an undo transaction. The function does whatever it does: read it first.
	 * Вызывает у объекта функцию БЕЗ параметров по имени, в редакторе — то же, что нажать её кнопку Call In Editor в Details,
	 * но без интерфейса. Подходит для Blueprint- и нативных функций (например, кнопка «Save» расставленного актора).
	 * Выполняется в транзакции Undo. Функция делает то, что делает: сначала прочитай её.
	 * @param Object The object, e.g. a level actor.
	 * @param FunctionName The function name, as in the graph (e.g. SaveWithReplace).
	 * @return "OK: ..." or an error description.
	 */
	UFUNCTION(meta = (AICallable), Category = "IluBlueprintToolset")
	static FString CallFunction(UObject* Object, FName FunctionName);
};
