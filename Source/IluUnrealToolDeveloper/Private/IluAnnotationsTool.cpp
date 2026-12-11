#include "IluAnnotationsTool.h"
#include "IluUnrealToolCore.h"

#include "Containers/Ticker.h"
#include "Editor.h"
#include "Components/PrimitiveComponent.h"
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

	static const TCHAR* SubsystemClassPath = TEXT("/Script/UnrealCanvasAnnotationsEditor.UnrealCanvasSpatialAnnotationEditorSubsystem");

	// Calls the plugin's own "void F(bool)" switch by name: flips a flag, costs nothing.
	// Зовёт штатный переключатель плагина «void F(bool)» по имени: это смена флага, мгновенно.
	static void CallSubsystemBool(const TCHAR* FunctionName, bool bValue)
	{
		UClass* SubsystemClass = FindObject<UClass>(nullptr, SubsystemClassPath);
		UObject* Subsystem = (SubsystemClass && GEditor) ? GEditor->GetEditorSubsystemBase(SubsystemClass) : nullptr;
		UFunction* Function = Subsystem ? Subsystem->FindFunction(FName(FunctionName)) : nullptr;
		if (!Function || Function->ParmsSize != sizeof(bool))
		{
			return;
		}
		bool bParam = bValue;
		Subsystem->ProcessEvent(Function, &bParam);
	}

	/**
	 * Drawing goes through the plugin's own overlay and label switches (instant). Clicks: the plugin has no switch,
	 * so the proxy meshes of the annotation actors are made non-selectable; not marked dirty, re-applied on every load.
	 * Отрисовка — штатными переключателями заливки и подписей плагина (мгновенно). Клик: своего переключателя у плагина нет,
	 * поэтому прокси-меши акторов-аннотаций делаются невыбираемыми; пакет не пачкается, состояние применяется при каждой загрузке.
	 * @return number of components changed / сколько компонентов изменено.
	 */
	static int32 Apply(bool bVisible, bool bForceRedraw)
	{
		UWorld* World = GetEditorWorld();
		if (!World || (GEditor && GEditor->PlayWorld))
		{
			return 0;
		}
		CallSubsystemBool(TEXT("SetOverlayVisible"), bVisible);
		CallSubsystemBool(TEXT("SetLabelsVisible"), bVisible);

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
				TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
				for (UPrimitiveComponent* Primitive : Primitives)
				{
					if (Primitive && static_cast<bool>(Primitive->bSelectable) != bVisible)
					{
						Primitive->bSelectable = bVisible;
						Primitive->MarkRenderStateDirty();
						++Changed;
					}
				}
			}
		}
		if (GEditor && (bForceRedraw || Changed > 0))
		{
			GEditor->RedrawLevelEditingViewports();
		}
		return Changed;
	}

	// While hidden, re-apply: the plugin turns its overlay on by itself once a level with annotations loads, and
	// streamed-in or newly placed annotations arrive selectable.
	// Пока скрыто — применяем заново: плагин сам включает заливку, когда загрузился уровень с аннотациями, а
	// подгруженные и новые аннотации приходят выбираемыми.
	static bool Tick(float)
	{
		if (!GVisible)
		{
			Apply(false, /*bForceRedraw*/ false);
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
			IluAnnotations::Apply(false, /*bForceRedraw*/ true);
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
	const int32 Changed = IluAnnotations::Apply(bVisible, /*bForceRedraw*/ true);
	UE_LOG(LogIluUnrealTool, Display, TEXT("Annotations: аннотации %s, компонентов изменено: %d."),
		bVisible ? TEXT("показаны") : TEXT("скрыты и не ловят клик"), Changed);
}
