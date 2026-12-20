// A single vector batch keeps Frostborn's divided ice faces and the
// sapphire in its guard legible from tiny loot labels to the paper doll.
void DrawFrostIcon(AMillHUD* H,float A,float B,float R,float K){
 FCanvasTriangleItem Picture(FCanvasUVTri{},GWhiteTexture);
 Picture.BlendMode=SE_BLEND_Translucent;
 Picture.TriangleList.Reset(142);
 using Point=FVector2D;
 const auto Night=Ink("0a101c"),Iron=Ink("142840"),Steel=Ink("3d6281"),
  Pearl=Ink("edffff"),Floe=Ink("a9f8ff"),Cold=Ink("41cffa"),Ice=Ink("2585c6"),DeepIce=Ink("0c4579");
 auto Pixel=[&](Point P){return (Point(A-R,B-R)+P*(R/32.f))*K;};
 auto Tri=[&](Point P,Point Q,Point End,Col Color){
  auto& T=Picture.TriangleList.AddDefaulted_GetRef();
  T.V0_Pos=Pixel(P);T.V1_Pos=Pixel(Q);T.V2_Pos=Pixel(End);
  T.V0_Color=T.V1_Color=T.V2_Color=Color;
 };
 auto Quad=[&](Point P,Point Q,Point D,Point E,Col Color){
  Tri(P,Q,D,Color);Tri(P,D,E,Color);
 };
 auto Facet=[&](Point Center,double Width,double Height,Col Top,Col Bottom){
  const Point X(Width,0),Y(0,Height);
  Tri(Center-X,Center-Y,Center+X,Top);
  Tri(Center-X,Center+Y,Center+X,Bottom);
 };
 // The upper right is reserved for the quality marker.
 for(int J=0;J<4;++J){
  Point C0(29+2*J,29+2*J);
  Facet(C0,29-J*6,29-J*6,Fade(Ice,.15f),Fade(Cold,.11f));
 }
 auto At=[](double Width,double Height){
  const double Along=43-(Height-17)*.31;
  return Point(Along+.47*Width,Along-.47*Width);
 };
 Quad(At(-5,17),At(5,17),At(5,-32),At(-5,-32),Night);
 Quad(At(-2,17),At(3,17),At(3,-32),At(-2,-32),Steel);
 for(int I=0;I<4;++I){
  const double H0=3-I*8;
  Quad(At(-4,H0+1),At(4,H0-1),At(4,H0-4),At(-4,H0-2),Iron);
 }
 Facet(At(0,-31),4.7,4.7,Steel,Night);
 Facet(At(0,-31),2.7,2.7,Pearl,Ice);
 // Broad silhouette on one side, chipped steps on the other. Use an
 // offset ridge so that the two faces do not share a uniform value.
 for(double Side:{-1.,1.}){
  const Col Bright=Side<0?Floe:Cold;
  const Col Base=Side<0?Ice:DeepIce;
  const auto P=[&](double W,double Z){return At(Side*W,Z);};
  Tri(P(0,144),P(16,107),P(0,88),Bright);
  Tri(P(0,144),P(9,105),P(0,74),Base);
  Quad(P(0,25),P(12,31),P(11,107),P(0,109),Base);
  Tri(P(10,87),P(15,105),P(5,104),Ice);
  Tri(P(12,87),P(7,94),P(12,106),Bright);
  Tri(P(11,88),P(6,75),P(10,59),Bright);
  Tri(P(10,72),P(14,52),P(6,48),Bright);
  Tri(P(16,42),P(5,25),P(9,56),Bright);
  Tri(P(8,47),P(6,83),P(1,47),Ice);
  Tri(P(13,105),P(4,97),P(7,92),Iron);
  Tri(P(11,77),P(5,68),P(8,68),Floe);
  Quad(P(0,25),P(4,27),P(3.7,107),P(0,122),Night);
  // Swept, forked iron guard with ice at the outer hooks.
  Quad(P(0,26),P(19,17),P(23,3),P(0,7),Night);
  Quad(P(18,4),P(33,13),P(37,33),P(18,19),Iron);
  Tri(P(20,10),P(33,15),P(37,33),Bright);
  Tri(P(19,12),P(25,24),P(17,32),Steel);
  Tri(P(3,14),P(19,40),P(11,11),Night);
  Tri(P(4,15),P(17,38),P(8,16),Steel);
  Tri(P(19,4),P(30,3),P(17,13),Steel);
 }
 for(int J=0;J<4;++J){
  const double Z=43+J*17;
  const double Side=J%2?1.:-1.;
  Tri(At(0,Z+13),At(-2.9*Side,Z+5),At(.8*Side,Z+6),Floe);
  Tri(At(-1.3*Side,Z+7),At(2.7*Side,Z+9),At(0,Z),Cold);
 }
 Facet(At(0,17),10,10,Steel,Night);
 Facet(At(0,17),7.8,8,Iron,Steel);
 Facet(At(0,17),6,6.8,Floe,Ice);
 Tri(At(0,17),Point(43,36.2),Point(49,43),Cold);
 Tri(At(0,17),Point(43,49.8),Point(37,43),DeepIce);
 Facet(Point(42,41),2.2,2.3,Pearl,Floe);
 if(R*K>=19){
  for(Point Star:{Point(13,10),Point(26,38),Point(53,26),Point(41,39)}){
   Facet(Star,.94,4,Pearl,Cold);
   Facet(Star,3.3,.79,Pearl,Floe);
  }
 }
 H->Surface()->DrawItem(Picture);
}
