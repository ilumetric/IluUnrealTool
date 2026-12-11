# Changelog

Формат — [Keep a Changelog](https://keepachangelog.com/ru/1.1.0/), версии — [SemVer](https://semver.org/lang/ru/).
Теги релизов — `v<версия>-ue<движок>`, см. [Docs/Versioning.md](Docs/Versioning.md).

## [Unreleased]

### Удалено (UE 5.9: есть штатные инструменты; линия под 5.8 — ветка `ue5.8`)
- `IluBlueprintToolset`: `CreateEnum`, `SetEnumEntries`, `GetEnumEntries` → `EditorToolset.UserDefinedEnumToolset`; `SetVariableType` →
  `BlueprintToolset.ChangeVariableType`; `Set/GetVariableMetadata` → `SetVariableFlags` / `SetVariableTooltip`; `Set/GetFunctionMetadata` →
  `Set/GetFunctionFlags`. Остались `Get/SetCategoryOrder` и `CallFunction`.
- `IluMaterialToolset.SetLinearColorCurveKeys` → `EditorToolset.CurveAtlasToolset.SetColorStops`.
- `IluMeshToolset.SetCollisionProjectDefault` → `EditorToolset.StaticMeshToolset.SetCollisionComplexity` (пункт меню Mesh Ops остался).
- `IluAssetEditorToolset.CloseAssetEditor` → `EditorToolset.EditorAppToolset.CloseEditorForAsset`.
- Инструкция агенту (`IluAgentSkill`) переведена на имена тулсетов UE 5.9.

### Исправлено
- Сборка под UE 5.9: `UToolsetRegistrySubsystem` переехал в модуль `ToolsetRegistryEditor` — зависимость добавляется
  для 5.9 и новее, под 5.8 сборка прежняя (`IluUnrealToolAgent.Build.cs`).

### Добавлено
- **Show annotations** — кнопка-глаз на тулбаре рядом с Place Actor и галочка в «⋮» → Annotations (UE 5.9+, только при загруженном плагине Unreal Canvas Annotations): общий выключатель
  пространственных аннотаций. Выключено — не рисуются и не ловят клик во вьюпорте (штатное скрытие убирает только картинку,
  коробки продолжают перехватывать выбор). Отрисовка — штатными флагами Overlay/Labels плагина, клик — `bSelectable` прокси-мешей;
  настройка запоминается для проекта (`IluAnnotationsTool`).
- Панель Details акторов-блюпринтов соблюдает порядок категорий блюпринта и для разделов с кнопками Call In Editor:
  такие разделы встают сразу после Transform, а не ниже Lighting (`IluCategoryOrderCustomization`, модуль Developer).
- `IluBlueprintToolset.SetCategoryOrder` / `GetCategoryOrder` — порядок категорий Blueprint (поднять раздел настроек актора
  наверх Details), `GetFunctionMetadata` — чтение Call In Editor, категории и описания функции, `CallFunction` — вызов
  функции без параметров у объекта (кнопка Call In Editor расставленного актора) без кликов по интерфейсу.
- `IluMeshToolset.InspectSeams` — топология исходного LOD0: острова и швы UV-каналов, перевёрнутые треугольники, растяжение,
  жёсткие рёбра и открытые края; проверка развёртки и сглаживания после Geometry Script.
- `IluBlueprintToolset.SetVariableMetadata` / `GetVariableMetadata` — метаданные переменной Blueprint (подсказка `tooltip`,
  диапазон `ClampMin`/`ClampMax`, ползунок `UIMin`/`UIMax`, `Units` и др.) и `IluBlueprintToolset.SetFunctionMetadata` —
  Call In Editor, описание и категория функции или custom event: штатный `BlueprintTools` этого не умеет.
- MCP-тулсет `IluUnrealToolAgent.IluAssetToolset`: `ImportFile` — импорт файла любого формата, который умеет редактор
  (USD через Interchange, FBX, glTF, текстуры), с настройками по умолчанию и без диалога (`UAssetImportTask`);
  штатный `StaticMeshTools.import_file` берёт только FBX и OBJ.
- MCP-тулсет `IluUnrealToolAgent.IluAssetEditorToolset` — управление открытым редактором ассета через Slate, без
  зависимости от модулей редакторов: `SelectGraphNodes` (выделить ноды графа; в PCG / Procedural Vegetation превью
  переключается на них), `CapturePreview` (PNG вьюпорта превью с ракурса Yaw/Pitch, кадр по содержимому, свет и экспозиция
  как у пользователя, плюс текст оверлея вьюпорта со статистикой), `ExecuteEditorCommand` (команда редактора, например Force Regen),
  `CloseAssetEditor`.
- `IluMeshToolset.InspectUVs` (только чтение: диапазоны U/V каждого канала в исходнике и в собранном LOD0, настройки
  лайтмапы) и `IluMeshToolset.DisableLightmapUVs` (выключить генерацию лайтмап-UV, сохранив все каналы) — для мешей
  с данными в UV1+ (вертекс-колор, запечённый в UV).
- MCP-тулсет `IluUnrealToolAgent.IluPCGToolset`: `GetHLSLSource`, `SetHLSLSource`, `SetHLSLFunctions` — чтение
  и запись HLSL-кода нод Custom HLSL (тело ядра, свои функции, сгенерированные объявления пинов) и ассетов PCG Compute Source.
  Через рефлексию, без зависимости от плагина PCG; запись — как в HLSL Source Editor (с отменой и перекомпиляцией графа).
  `ListNodeTypes` и `AddNodeByClass` — список и установка PCG-нод из любых модулей, включая плагины (Mesh Partition и др.),
  которых не видит штатный `PCGToolset.AddNode`.
- Запекание мешей акторов (`FIluMeshBake` в Core): видимые компоненты Dynamic Mesh (блокауты на Geometry Script)
  и Static Mesh сливаются в один меш со слотом на уникальный материал. MCP: `IluMeshToolset.BakeActorsToStaticMesh`
  (новый ассет статик-меша) и `IluMeshToolset.ExportActorsToFile` (сразу в .fbx/.obj). Меню «⋮» → Mesh Ops:
  **Export selected to FBX/OBJ...** с окном «Сохранить как» и галка пивота **Export: pivot at bottom center**.
- MCP-тулсет `IluUnrealToolAgent.IluBlueprintToolset`: `CreateEnum`, `SetEnumEntries`, `GetEnumEntries` —
  Blueprint-энумы; `SetVariableType` — смена типа переменной Blueprint (в том числе на энум, структуру, класс)
  без модального диалога подтверждения.
- Свои иконки кнопок Play Here и Place Actor (SVG из [Tabler Icons](https://github.com/tabler/tabler-icons), MIT —
  `Resources/Icons/LICENSE-tabler-icons.txt`) и Slate-стиль `IluUnrealToolStyle`.

### Изменено
- README: убран способ установки в проект (клон/junction в `Plugins/`) — плагин ставится только в движок, как в CLAUDE.md.
- README: убран совет выключать плагин строкой `"Enabled": false` в `.uproject` — проекты плагин не правит.

## [0.2.0] — 2026-10-15 — UE 5.8

Первый выпуск под именем IluUnrealTool: универсальный плагин, не привязанный к проекту.

### Изменено
- Плагин разделён на модули: `IluUnrealToolCore` (общий слой), `IluUnrealToolAgent` (MCP-тулсеты для ИИ-агентов),
  `IluUnrealToolDeveloper` (инструменты тулбара).
- «Vehicle Here» → **Play Here**: ставит любого дефолтного павна из GameMode, не только машину.
- «Gabarit» → **Place Actor**: имя переменной варианта (было жёстко `Type`) и число вариантов (было 0/1)
  настраиваются в «⋮»; поддержаны int, byte и enum.
- Play Here и Place Actor работают на общей базе `FIluPlacementToolBase` вместо двух копий кода.
- Операции над мешами вынесены в `FIluMeshOperations` — их вызывают и меню «⋮», и MCP-тулсет.
- MCP-тулсеты переименованы: `IluUnrealToolAgent.IluMeshToolset`, `IluUnrealToolAgent.IluMaterialToolset`.
- Лог-категория — `LogIluUnrealTool`, секции настроек — `IluUnrealTool.*` (настройки прежнего плагина не переносятся).

### Добавлено
- `IluMeshToolset.RemoveLods` — удаление LOD теперь доступно и агентам.
- Agent skill `UIluUnrealToolAgentSkill` с инструкцией по тулсетам.
- `Agent/` — справка для агентов, CLI-обёртки MCP (`mcp.sh`, `run.sh`, адрес через `ILU_MCP_URL`), пример скрипта.
- `Scripts/Package.ps1` и `Scripts/Install.ps1` — сборка пакета под движок и установка в движок.

### Удалено
- Проектные скрипты сборки материалов и палитр (остались в своём проекте).
