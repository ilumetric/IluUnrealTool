#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

class UBlueprint;
class UObject;

/**
 * Makes the Details panel of Blueprint actors honor the Blueprint category order (UBlueprint::CategorySorting)
 * for every category, including the ones that hold Call In Editor buttons. The engine drops such categories
 * out of the user order (EditCategory resets their sort order), so a settings section with buttons sinks down.
 * Categories listed in the order are placed right after Transform; nothing changes for Blueprints without an order.
 *
 * Заставляет панель Details акторов-блюпринтов соблюдать порядок категорий блюпринта (UBlueprint::CategorySorting)
 * для всех категорий, включая те, где лежат кнопки Call In Editor. Движок выкидывает такие категории из
 * пользовательского порядка (EditCategory сбрасывает их sort order), и раздел настроек с кнопками уезжает вниз.
 * Категории из порядка встают сразу после Transform; у блюпринтов без заданного порядка ничего не меняется.
 */
class FIluCategoryOrderCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

	/** Starts watching loaded and compiled Blueprints / Начинает следить за загруженными и компилируемыми блюпринтами. */
	static void Startup();

	/** Removes delegates and registered layouts / Снимает делегаты и зарегистрированные раскладки. */
	static void Shutdown();

private:
	static void HandlePostEngineInit();
	static void HandleAssetLoaded(UObject* Asset);
	static void HandleBlueprintPreCompile(UBlueprint* Blueprint);
	static void RegisterBlueprint(const UBlueprint* Blueprint);

	static TSet<FName> RegisteredClassNames;
	static FDelegateHandle AssetLoadedHandle;
	static FDelegateHandle PreCompileHandle;
	static FDelegateHandle PostEngineInitHandle;
};
