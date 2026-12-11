using UnrealBuildTool;

/**
 * AI agent section: MCP toolsets (ToolsetRegistry) and the agent skill describing them.
 * Раздел для ИИ-агентов: MCP-тулсеты (ToolsetRegistry) и agent skill с их описанием.
 */
public class IluUnrealToolAgent : ModuleRules
{
	public IluUnrealToolAgent(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RenderCore",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"AssetTools",
			"BlueprintGraph",
			"EditorSubsystem",
			"ToolsetRegistry",
			"IluUnrealToolCore",
		});

		// UE 5.9 moved UToolsetRegistrySubsystem into its own editor module.
		// В UE 5.9 UToolsetRegistrySubsystem переехал в отдельный редакторный модуль.
		if (Target.Version.MajorVersion > 5 || Target.Version.MinorVersion >= 9)
		{
			PrivateDependencyModuleNames.Add("ToolsetRegistryEditor");
		}
	}
}
