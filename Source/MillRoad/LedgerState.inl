// T opens the active weapon, with its learned arts and layout kept per weapon.
 bool PerkPage=false;
 int PickingArt=-1;
 struct FArtDrag {
  int Source=-1,Family=-1,Art=-1;
  FVector2D Start=FVector2D::ZeroVector;
  bool Moving=false;
 } ArtDrag;
 bool DragInput(const FKey& Raw,EInputEvent E);
 void CancelDrag();
 void DragProof();
 void InspectFamily(int Family);
 bool ChangeLayout(int Family,int Art,int Slot);
