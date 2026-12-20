// The title and its settings live above the same scenic camera.
 bool FrontOptions=false,AddressPage=false,AddressSelected=false;
 bool SavePicker=false;
 int Resetting=-1;
 struct PortraitSlot {int Level=0,RegionId=0; Road::Gear Weapon;};
 PortraitSlot SaveRows[5];
 void ReadProfiles();
 int FrontChoice=0,AddressCaret=0;
 double TitleOpened=0;
 FVector2D FrontCursor=FVector2D(-1,-1);
 FString PeerAddress,EntryError;
 bool TitleVisible()const{return Menu==Road::TitleScreen||(FrontOptions&&(Menu==Road::Options||Menu==Road::Confirm||Menu==Road::Bindings));}
 void ShowTitle();
 void FrontAction(int Code);
 void FrontInput(const FKey& Key);
 void TitleProof();
