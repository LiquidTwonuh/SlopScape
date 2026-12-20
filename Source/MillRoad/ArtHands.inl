// Arm accents are in shoulder space. They feed the same anatomical
// reach limits and elbow poles as the basic attacks.
 if(ArtId>=0){
  const float DriveArt=StrikeWeight, PullArt=Coil;
  auto Tilt=[&](double Lift,double YawOffset){
   Blade=FRotator(Lift,YawOffset,0).RotateVector(Blade);
  };
  auto LiftShield=[&](V AimAt,float Angle,float T){
   B=Mix(B,AimAt,T);
   ShieldYaw=ShieldYaw+(Angle-ShieldYaw)*T;
   ShieldRoll+=(Angle*.4f-ShieldRoll)*T;
  };
  switch(ArtId){
   case 2:A+=V(-5,7,9)*PullArt+V(7,2,-12)*DriveArt;Tilt(-19*DriveArt,0);break;
   case 3:A+=V(5,-11,-8)*DriveArt;Tilt(-12*DriveArt,-26*DriveArt);break;
   case 4:A+=V(8,-8,9)*DriveArt;Tilt(17*DriveArt,25*DriveArt);break;
   case 5:A+=V(1,3,-8)*PullArt+V(2,-11,14)*DriveArt;Tilt(18*DriveArt,-12*DriveArt);break;
   case 6:A+=V(-4,0,8)*PullArt+V(12,9,-11)*DriveArt;Tilt(-21*DriveArt,8*DriveArt);break;
   case 9:A+=V(10,18,-12)*PullArt+V(9,-11,11)*DriveArt;Tilt(11*DriveArt,-39*DriveArt);break;
   case 10:LiftShield({51,-12,-41},-6,DriveArt);A+=V(-16,13,32)*PullArt;break;
   case 11:LiftShield({67,-15,1},-3,DriveArt);A+=V(-18,14,-11)*DriveArt;break;
   case 12:LiftShield({41,-9,4},-5,Blend);A=Mix(A,V(28,27,48),DriveArt);Blade=ArcMix(Blade,Up,DriveArt);break;
   case 13:LiftShield({17,-53,-12},-62,DriveArt);Tilt(9*DriveArt,26*DriveArt);break;
   case 14:case 54:LiftShield({60,-10,-5},-4,Blend);A+=V(-22,14,7)*DriveArt;break;
   case 15:LiftShield({30,-58,-12},-69,DriveArt);A+=V(18,14,4)*DriveArt;break;
   case 16:LiftShield({42,-16,34},-15,Blend);A=Mix(A,V(44,15,12),DriveArt);Blade=ArcMix(Blade,V(-.64,-.72,.2),DriveArt);break;
   case 17:A+=V(12,-7,3)*DriveArt;LiftShield({8,-54,-13},-53,DriveArt);break;
   case 18:A+=V(-11,2,32)*PullArt+V(8,-9,-13)*DriveArt;Tilt(-25*DriveArt,0);break;
   case 19:LiftShield({47,-6,20},-7,Blend);A=Mix(A,V(38,10,-8),Blend);Blade=ArcMix(Blade,Up,Blend);break;
   case 30:A+=V(8,14,-12)*PullArt;B+=V(-21,-7,12)*DriveArt;break;
   case 31:case 35:case 39:{
    const float Spread=ArtId==35?-18:ArtId==39?54:16;
    A=Mix(A,V(55,Spread,ArtId==35?-13:1),DriveArt);
    B=Mix(B,V(53,-Spread,ArtId==35?12:1),DriveArt);
    Blade=ArcMix(Blade,V(1,Spread*.021,-.04),DriveArt);
    Other=ArcMix(Other,V(1,-Spread*.021,-.04),DriveArt);break;
   }
   case 32:A=Mix(A,V(-26,44,-28),PullArt);B=Mix(B,V(64,-21,-9),DriveArt);break;
   case 33:A=Mix(A,V(61,6,-31),DriveArt);Tilt(-37*DriveArt,0);break;
   case 34:B+=V(-16,-6,26)*DriveArt;A+=V(16,0,-25)*DriveArt;break;
   case 36:A+=V(3,6,-21)*PullArt+V(-4,4,43)*DriveArt;Blade=ArcMix(Blade,V(.4,.21,.91),DriveArt);break;
   case 37:A+=V(14,-12,4)*DriveArt;B+=V(21,6,14)*DriveArt;break;
   case 38:A+=V(0,0,19)*DriveArt;B-=V(0,0,19)*DriveArt;break;
   case 50:case 55:
    A=Mix(A,V(11,31,47),PullArt);A=Mix(A,V(54,17,ArtId==55?-26:-4),DriveArt);
    Blade=ArcMix(Blade,V(.82,.02,ArtId==55?-.58:-.23),DriveArt);break;
   case 51:case 58:A=Mix(A,V(43,34,ArtId==51?-50:38),DriveArt);Blade=ArcMix(Blade,ArtId==51?-Up:Up,DriveArt);break;
   case 52:A=Mix(A,V(28,3,-8),Blend);LiftShield({24,-48,-25},-43,Blend);break;
   case 53:A=Mix(A,V(14,29,58),DriveArt);Blade=ArcMix(Blade,Up,DriveArt);break;
   case 56:LiftShield({49,-16,34},-6,DriveArt);A=Mix(A,V(36,18,13),Blend);break;
   case 57:Tilt(5*DriveArt,54*DriveArt);LiftShield({12,-51,-24},-53,DriveArt);break;
   case 59:A+=V(-31,0,20)*PullArt+V(14,-12,-6)*DriveArt;Tilt(-42*DriveArt,6*DriveArt);break;
   case 60:case 69:A=Mix(A,V(62,28,ArtId==69?-19:6),DriveArt);Blade=ArcMix(Blade,Front,DriveArt);break;
   case 61:B=Mix(B,V(54,-31,-40),DriveArt);break;
   case 62:case 67:B=Mix(B,V(59,-29,8),PullArt);B=Mix(B,V(17,-9,ArtId==62?6:-29),DriveArt);break;
   case 63:B=Mix(B,V(8,-46,49),DriveArt);Tilt(11*DriveArt,31*DriveArt);break;
   case 64:A+=V(0,8,33)*DriveArt;B=Mix(B,V(42,-31,43),DriveArt);break;
   case 65:case 68:B=Mix(B,V(21,-37,32),PullArt);B=Mix(B,V(42,-28,-36),DriveArt);Tilt((ArtId==65?-40:-15)*DriveArt,0);break;
   case 66:Tilt(-33*Blend,72*Blend);A+=V(-21,4,-27)*Blend;break;
   default:break;
  }
 }
