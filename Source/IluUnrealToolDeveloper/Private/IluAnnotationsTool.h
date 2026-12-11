#pragma once

#include "CoreMinimal.h"

/**
 * Master switch for Unreal Canvas spatial annotations (UE 5.9+): when off, annotations are neither drawn nor clickable
 * in the level viewport. The engine plugin only hides the overlay and leaves the boxes clickable, so they block
 * selection of what is behind them. The switch is transient for the level (nothing is saved into actors) and
 * persistent as a setting (EditorPerProjectUserSettings).
 * Общий выключатель пространственных аннотаций Unreal Canvas (UE 5.9+): выключено — аннотации не рисуются и не ловят
 * клик во вьюпорте. Штатный плагин при скрытии убирает только картинку, коробки остаются кликабельными и перехватывают
 * выбор объектов за ними. В акторы ничего не записывается; сама настройка хранится в EditorPerProjectUserSettings.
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
