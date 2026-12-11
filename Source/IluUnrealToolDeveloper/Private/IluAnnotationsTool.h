#pragma once

#include "CoreMinimal.h"

/**
 * Master switch for Unreal Canvas spatial annotations (UE 5.9+): when off, annotations are neither drawn nor clickable
 * in the level viewport. Drawing is switched with the plugin's own overlay and label flags; the plugin leaves hidden
 * boxes clickable, so their proxy meshes are also made non-selectable. Persistent as a setting (EditorPerProjectUserSettings).
 * Общий выключатель пространственных аннотаций Unreal Canvas (UE 5.9+): выключено — аннотации не рисуются и не ловят
 * клик во вьюпорте. Отрисовка — штатными флагами заливки и подписей плагина; скрытые коробки плагин оставляет
 * кликабельными, поэтому их прокси-меши заодно делаются невыбираемыми. Настройка хранится в EditorPerProjectUserSettings.
 */
struct FIluAnnotationsTool
{
	/** Subscribes to map changes and applies the saved state / Подписывается на смену карты и применяет сохранённое состояние. */
	static void Startup();
	static void Shutdown();

	/** True when the annotation plugin is loaded / true, если плагин аннотаций загружен. */
	static bool IsAvailable();

	static bool GetVisible();
	static void SetVisible(bool bVisible);
};
