# IluUnrealTool

Editor toolkit for Unreal Engine with two sections: tools for the developer and MCP toolsets for AI agents.

Набор инструментов редактора Unreal Engine из двух разделов: инструменты для разработчика и MCP-тулсеты для ИИ-агентов.
Плагин не привязан к проекту: ставится в движок и работает в любом проекте этой версии движка.

| | |
|---|---|
| Движок | Unreal Engine 5.8 (ветка `main`; другие версии — см. [версии](Docs/Versioning.md)) |
| Платформа | Win64, только редактор (в сборку игры не попадает) |
| Зависимость | `ToolsetRegistry` (Experimental, идёт с движком) — включается автоматически |

## Что внутри

**Раздел разработчика** — тулбар уровня, сразу за блоком Play ([подробно](Docs/Developer.md)):

- **Play Here** — превью дефолтного павна из GameMode ходит под курсором, ЛКМ запускает PIE с этой точки и с этим курсом.
- **Place Actor** — расставляет актор выбранного класса под курсором (с undo), клавиша Z листает его вариант (int/byte/enum-переменная).
- **«⋮»** — настройки инструментов и **Mesh Ops**: пакетные операции над статик-мешами выделенных акторов
  (слить слоты материалов, обнулить вертекс-колор, запечь AO в альфу, оставить UV0, удалить LOD, коллизия Project Default)
  и экспорт выделенных акторов (в том числе динамических мешей-блокаутов) одним мешем в FBX/OBJ.
- **Порядок разделов Details** — у акторов-блюпринтов порядок категорий блюпринта соблюдается и для разделов с кнопками
  Call In Editor: раздел настроек встаёт сразу после Transform (без кнопок на тулбаре, работает само).
- **Time Of Day** — бесконечное колесо времени суток на тулбаре вьюпорта (Ultra Dynamic Sky и любой BP с переменной `Time of Day`).

**Раздел для ИИ-агентов** — MCP-тулсеты через `ToolsetRegistry` ([подробно](Agent/README.md)):

- `IluUnrealToolAgent.IluMeshToolset` — те же операции над статик-мешами плюс диагностика вертекс-колора, UV и топологии
  (острова, швы, жёсткие рёбра), запекание мешей акторов (в том числе динамических) в один статик-меш и экспорт в FBX/OBJ.
- `IluUnrealToolAgent.IluMaterialToolset` — Named Reroute, размер Comment, ключи Linear Color Curve.
- `IluUnrealToolAgent.IluBlueprintToolset` — Blueprint-энумы (создать, задать и прочитать элементы), смена типа переменной Blueprint,
  метаданные переменных (подсказка, диапазон ползунка) и функций (Call In Editor, описание), порядок категорий в Details,
  вызов функции объекта без параметров (кнопки Call In Editor).
- `IluUnrealToolAgent.IluPCGToolset` — чтение и запись HLSL-кода нод Custom HLSL и ассетов PCG Compute Source,
  список и установка PCG-нод из плагинов, которых не видит штатный `PCGToolset`.
- `IluUnrealToolAgent.IluAssetEditorToolset` — открытый редактор ассета без кликов: выделить ноды графа (в PCG / PVE —
  переключить превью), снимок окна превью своей камерой, команды тулбара (Force Regen), закрыть редактор.
- `IluUnrealToolAgent.IluAssetToolset` — импорт файла любого поддерживаемого формата (USD, FBX, glTF, текстуры) без диалога.
- Agent skill `IluUnrealToolAgentSkill` — инструкция для агента, находится через `AgentSkillToolset.ListSkills`.
- `Agent/Scripts` — CLI-обёртки для вызова MCP из терминала (`mcp.sh`, `run.sh`), `Agent/Examples` — пример скрипта.

ИИ-агенту, которого попросили изменить сам плагин, — порядок работы в [CLAUDE.md](CLAUDE.md).

## Структура

```
IluUnrealTool/
├─ IluUnrealTool.uplugin
├─ Source/
│  ├─ IluUnrealToolCore/       общий слой: лог LogIluUnrealTool, уведомления, операции над мешами (FIluMeshOperations)
│  ├─ IluUnrealToolAgent/      раздел для ИИ-агентов: MCP-тулсеты, их регистрация, agent skill
│  └─ IluUnrealToolDeveloper/  раздел разработчика: тулбар, Play Here, Place Actor, Time Of Day, меню Mesh Ops
├─ Agent/                      для агентов и MCP-клиентов: справка, CLI-скрипты, примеры
├─ Docs/                       документация разработчика и схема версий
├─ Resources/Icons/            SVG-иконки кнопок (Tabler Icons, MIT — см. LICENSE-tabler-icons.txt)
├─ Scripts/                    сборка пакета (Package.ps1) и установка в движок (Install.ps1)
└─ Config/FilterPlugin.ini     что ещё попадает в собранный пакет
```

Модули Agent и Developer друг от друга не зависят и делят только Core. Операция над мешем пишется один раз
в `FIluMeshOperations` — её видят и меню «⋮», и MCP-тулсет.

## Установка

### В движок (все проекты этой версии)

Закрыть редакторы этой версии движка и выполнить в PowerShell из корня репозитория:

```powershell
.\Scripts\Install.ps1 -EngineDir "D:\Software\UE_5.8"
```

Скрипт собирает плагин (`RunUAT BuildPlugin`) и кладёт его в `<Engine>\Engine\Plugins\Marketplace\IluUnrealTool`.
Плагин включён по умолчанию (`EnabledByDefault`), поэтому появляется во всех проектах.

### Не в проект

Плагин ставится **только в движок**. В проекты его не добавлять: ни копией, ни junction/symlink в `Plugins/`,
ни строкой в `.uproject` — в рабочих проектах посторонние плагины запрещены. Правки самого плагина тоже проверяются
установкой в движок (`Install.ps1`), Live Coding не используется. Порядок правки — [CLAUDE.md](CLAUDE.md).

### Готовый пакет

`.\Scripts\Package.ps1 -EngineDir <путь к движку>` собирает `Build\IluUnrealTool-<версия>-UE<x.y>-Win64.zip`
для GitHub Release; содержимое zip распаковать в `<Engine>\Engine\Plugins\Marketplace\`.

## Версии и движки

`main` — разработка под актуальный движок, ветки `ue5.8`, `ue5.9`, … — линии под конкретные движки, релизы помечаются
тегами `v<версия>-ue<движок>`. Подробно — в [Docs/Versioning.md](Docs/Versioning.md).

## Настройки

Настройки инструментов хранятся per-project в `Saved/Config/<Platform>Editor/EditorPerProjectUserSettings.ini`,
секции `IluUnrealTool.*`. Логи — категория `LogIluUnrealTool`.
