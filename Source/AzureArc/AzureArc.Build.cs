using UnrealBuildTool;
public class AzureArc:ModuleRules {
 public AzureArc(ReadOnlyTargetRules target):base(target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent"});
 }
}

