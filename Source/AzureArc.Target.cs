using UnrealBuildTool;
public class AzureArcTarget : TargetRules {
 public AzureArcTarget(TargetInfo target):base(target) {
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.V8;
  IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
  ExtraModuleNames.Add("AzureArc");
 }
}
