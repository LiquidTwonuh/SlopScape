using UnrealBuildTool;
public class MillRoad : ModuleRules {
 public MillRoad(ReadOnlyTargetRules target) : base(target) {
  bUseUnity=false;
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new string[]{"Sockets","MoviePlayer","ApplicationCore"});
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","MeshDescription","StaticMeshDescription","Slate","SlateCore","AudioMixer","RenderCore","RHI","PhysicsCore","AnimationCore","ImageCore"});
 }
}
