using UnrealBuildTool;
public class MillRoadTarget : TargetRules {
 public MillRoadTarget(TargetInfo target) : base(target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
  ExtraModuleNames.Add("MillRoad");
 }
}
