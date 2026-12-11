#include "IluAnnotationsTool.h"
#include "IluUnrealToolCore.h"

#include "Containers/Ticker.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/UObjectHash.h"

namespace IluAnnotations
{
	static const TCHAR* SettingsSection = TEXT("IluUnrealTool.Annotations");
	static bool GVisible = true;
	static bool GSettingsLoaded = false;
	static FDelegateHandle GMapOpenedHandle;
	static FTSTicker::FDelegateHandle GTickerHandle;

	// The plugin is optional and absent before UE 5.9, so its actor classes are found by path, without a module dependency.
	// Плагин необязателен и до UE 5.9 отсутствует — классы акторов ищем по пути, без зависимости от модуля.
	static const TCHAR* ActorClassPaths[] = {
		TEXT("/Script/UnrealCanvasAnnotations.UnrealCanvasSpatialAnnotationActor"),
		TEXT("/Script/UnrealCanvasAnnotations.UnrealCanvasSpatialAnnotationTargetActor"),
	};

	static void LoadSettings()
	{
		if (GSettingsLoaded || !GConfig)
		{
			return;
		}
		GSettingsLoaded = true;
		GConfig->GetBool(SettingsSection, TEXT("bVisible"), GVisible, GEditorPerProjectIni);
	}

	static UWorld* GetEditorWorld()
	{
		return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	}

	/**
	 * Registers or unregisters the components of every annotation actor of the editor world. Unregistered, an annotation
	 * leaves the plugin's registry (no overlay, no label) and has no scene proxy (no click). Registration is not serialized.
	 * Регистрирует или снимает с регистрации компоненты всех акторов-аннотаций мира редактора. Без регистрации аннотация
	 * выпадает из реестра плагина (нет заливки и подписи) и не имеет прокси сцены (нет клика). Регистрация не сохраняется.
	 * @return number of actors changed / сколько акторов изменено.
	 */
	static int32 Apply(bool bVisible)
	{
		UWorld* World = GetEditorWorld();
		if (!World || (GEditor && GEditor->PlayWorld))
		{
			return 0;
		}
		int32 Changed = 0;
		for (const TCHAR* ClassPath : ActorClassPaths)
		{
			UClass* ActorClass = FindObject<UClass>(nullptr, ClassPath);
			if (!ActorClass)
			{
				continue;
			}
			TArray<UObject*> Objects;
			GetObjectsOfClass(ActorClass, Objects, /*bIncludeDerivedClasses*/ true, RF_ClassDefaultObject | RF_ArchetypeObject);
			for (UObject* Object : Objects)
			{
				AActor* Actor = Cast<AActor>(Object);
				if (!IsValid(Actor) || Actor->GetWorld() != World)
				{
					continue;
				}
				const USceneComponent* Root = Actor->GetRootComponent();
				const bool bRegistered = Root && Root->IsRegistered();
				if (bVisible && !bRegistered)
				{
					Actor->RegisterAllComponents();
					++Changed;
				}
				else if (!bVisible && bRegistered)
				{
					Actor->UnregisterAllComponents();
					++Changed;
				}
			}
		}
		if (Changed > 0 && GEditor)
		{
			GEditor->RedrawLevelEditingViewports();
		}
		return Changed;
	}

	// While hidden, re-hide what the editor registered again (undo, streaming, a newly placed annotation).
	// Пока скрыто — заново прячем то, что редактор зарегистрировал снова (отмена, стриминг, новая аннотация).
	static bool Tick(float)
	{
		if (!GVisible)
		{
			Apply(false);
		}
		return true;
	}
}

void FIluAnnotationsTool::Startup()
{
	IluAnnotations::LoadSettings();
	IluAnnotations::GMapOpenedHandle = FEditorDelegates::OnMapOpened.AddLambda([](const FString&, bool)
	{
		if (!IluAnnotations::GVisible)
		{
			IluAnnotations::Apply(false);
		}
	});
	IluAnnotations::GTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&IluAnnotations::Tick), 1.0f);
}

void FIluAnnotationsTool::Shutdown()
{
	FEditorDelegates::OnMapOpened.Remove(IluAnnotations::GMapOpenedHandle);
	FTSTicker::RemoveTicker(IluAnnotations::GTickerHandle);
}

bool FIluAnnotationsTool::IsAvailable()
{
	return FindObject<UClass>(nullptr, IluAnnotations::ActorClassPaths[0]) != nullptr;
}

bool FIluAnnotationsTool::GetVisible()
{
	IluAnnotations::LoadSettings();
	return IluAnnotations::GVisible;
}

void FIluAnnotationsTool::SetVisible(bool bVisible)
{
	IluAnnotations::LoadSettings();
	IluAnnotations::GVisible = bVisible;
	if (GConfig)
	{
		GConfig->SetBool(IluAnnotations::SettingsSection, TEXT("bVisible"), bVisible, GEditorPerProjectIni);
		GConfig->Flush(false, GEditorPerProjectIni);
	}
	const int32 Changed = IluAnnotations::Apply(bVisible);
	UE_LOG(LogIluUnrealTool, Display, TEXT("Annotations: аннотации %s, акторов изменено: %d."),
		bVisible ? TEXT("показаны") : TEXT("скрыты и не ловят клик"), Changed);
}
