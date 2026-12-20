// The animated liquid sits behind a single batch of blackened steel and flask clasps.
void DrawOrbGlass(AMillHUD* H,const FRoadGame& Game,float K,float M,float CenterY){
 const auto& P=Game.Units[0];
 H->DrawVesselLight(Game,K,M,CenterY,VesselOffset(1));
 FCanvasTriangleItem Inlay(FCanvasUVTri{},GWhiteTexture);
 Inlay.BlendMode=SE_BLEND_Translucent;
 Inlay.TriangleList.Reset(3000);
 struct OrbPoint {FVector2D At; Col Tint;};
 auto Face=[&](const OrbPoint& A,const OrbPoint& B,const OrbPoint& D){
  auto& Tri=Inlay.TriangleList.AddDefaulted_GetRef();
  Tri.V0_Pos=A.At;Tri.V1_Pos=B.At;Tri.V2_Pos=D.At;
  Tri.V0_Color=A.Tint;Tri.V1_Color=B.Tint;Tri.V2_Color=D.Tint;
 };
 auto Quad=[&](const OrbPoint& A,const OrbPoint& B,const OrbPoint& D,const OrbPoint& E){
  Face(A,B,D);Face(A,D,E);
 };
 for(int I=0;I<2;++I){
  const float Axis=M+VesselOffset(I);
  const float Drink=Sat(1.f-(Game.Time-Game.FlaskAt[I])*1.65f);
  const Col Base=I?Ink("2054d7"):Ink("d32024"),Wine=I?Ink("071956"):Ink("660c20");
  const Col Glow=I?Ink("199cff"):Ink("ff5121"),Gleam=I?Ink("abeaff"):Ink("ffcc80");
  auto Pt=[&](float U,float VPos,Col Tint){return OrbPoint{{K*(Axis+U),K*(CenterY+VPos)},Tint};};
  auto Polar=[&](float Angle,float Radius,Col Tint){return Pt(C(Angle)*Radius,S(Angle)*Radius,Tint);};
#include "VesselIron.inl"
 }
 H->Surface()->DrawItem(Inlay);
}
