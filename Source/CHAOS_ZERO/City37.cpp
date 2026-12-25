#include "City37.h"
#include "Zero.h"
#include "SoleProbe7.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"

namespace City37 {
void Visual(AZeroRunner& G,UStaticMeshComponent* C,FString Shape,FString Material){
 C->SetupAttachment(G.Block->GetRootComponent());
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionProfileName("NoCollision");C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);C->SetCastShadow(false);
 G.Paint(C,Shape,Material);
}
UInstancedStaticMeshComponent* Batch(AZeroRunner& G,FString Shape,FString Finish){
 auto* C=NewObject<UInstancedStaticMeshComponent>(G.Block);
 Visual(G,C,Shape,Finish);
 C->RegisterComponent();return C;
}
void Draw(UInstancedStaticMeshComponent* C,const TArray<FTransform>& P){
 if(!C)return;
 if(C->GetInstanceCount()!=P.Num()){
  C->ClearInstances();if(P.Num())C->AddInstances(P,false,false,false);
 }else if(P.Num())C->BatchUpdateInstancesTransforms(0,P,false,true,true);
}
FTransform Rod(FVector A,FVector B,double W){
 return FTransform(FRotationMatrix::MakeFromZ(B-A).ToQuat(),(A+B)*.5,FVector(W,W,(A-B).Size()+1.)*.01);
}
}
// The short side streets are built without district spill lights. Hang small
// caged work lamps from the existing canopy and keep each on its own shop circuit.
void FCityLife37::SideStreet38(AZeroRunner& G){
 Strips38=City37::Batch(G,"Cube","EnamelIvory");
 Strips38->SetCastShadow(true);
 for(int i=0;i<G.City.Num();++i){
  auto& B=G.City[i];
  if(B.Type!=EBlockType::Tower||FMath::Abs(FMath::Abs(B.P.X)-880.)>1.||
     FMath::Abs(FMath::Abs(B.P.Y)-2520.)>1.)continue;
  const double Side=FMath::Sign(B.P.X);
  // Outer lip of the 210 cm deep canopy at z=462. Fixture offset leaves
  // service clearance from the projecting sign and the roller-door mechanism.
  const FVector Anchor=B.P+FVector(-Side*177.,105.*Side,443.);
  auto& S=Swings.AddDefaulted_GetRef();
  S.Section=i;S.Pivot=Anchor;S.Load=ELoad::Lantern;S.SideLamp=true;
  S.Tilt=S.Velocity=FVector2D::ZeroVector;
  auto Mount=[&](const FString& Shape,const FString& Finish){
   auto* C=City37::Batch(G,Shape,Finish);S.Parts.Add(C);B.Sources.Add(C);
   C->SetCullDistances(2050,2600);return C;
  };
  auto* Frame=Mount("Cylinder","Trim");
  auto* Glass=Mount("Cylinder","Warm");
  const FVector Centre=Anchor-FVector(0,0,126);
  Frame->SetCastShadow(true);
  Frame->AddInstance(City37::Rod(Anchor,Centre+FVector(0,0,27),2.7));
  for(int z:{-1,1}){
   Frame->AddInstance(FTransform(FQuat::Identity,Centre+FVector(0,0,z*24.),FVector(.33,.33,.052)));
   Frame->AddInstance(FTransform(FQuat::Identity,Centre+FVector(0,0,z*28.),FVector(.19,.19,.034)));
  }
  for(int k=0;k<7;++k){
   const FVector Rim(14.*cos(k*2.*PI/7.),14.*sin(k*2.*PI/7.),0.);
   Frame->AddInstance(City37::Rod(Centre+Rim-FVector(0,0,23),Centre+Rim+FVector(0,0,23),1.35));
  }
  Glass->AddInstance(FTransform(FQuat::Identity,Centre,FVector(.24,.24,.45)));
  auto* L=NewObject<UPointLightComponent>(G.Block);
  L->SetupAttachment(G.Block->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
  S.LightOrigin=Centre+FVector(-Side*14.,0.,-36.);
  L->SetRelativeLocation(S.LightOrigin);L->SetIntensityUnits(ELightUnits::Candelas);
  // At 635 cm the near sides of both pools stopped short of the lane
  // centre. Overlap the falloffs there without adding a second caster.
  L->SetIntensity(NoLight38?0.f:78.f);L->SetAttenuationRadius(805.f);
  L->SetLightColor({1.f,.63f,.35f});L->SetSourceRadius(17.f);
  L->SetCastShadows(false);L->SetShadowBias(.4f);L->ContactShadowLength=.026f;
  L->SetVolumetricScatteringIntensity(.52f);L->RegisterComponent();
  B.Sources.Add(L);S.Light=L;
  for(auto& C:G.Circuits)if(C.Section==i&&!C.Spill.IsValid()){
   C.Spill=L;C.SpillWatts=L->Intensity;
  }
  // Three stitched shop streamers. Each strip is constrained at its top edge.
  for(int k=0;k<3;++k){
   Pennants38.Add({B.P+FVector(-Side*191.,Side*(-219.+k*53.),428.),i,48.,111.+9.*k});
  }
  Drips.Add({i,B.P+FVector(-Side*189.,Side*227.,443.)});
 }
}
void FCityLife37::Cloth38(const AZeroRunner& G,FVector Lens,double T){
 TArray<FTransform> Pieces;
 for(const auto& Cloth:Pennants38){
  if(G.City[Cloth.Section].Down||FVector::DistSquared(Lens,Cloth.Pin)>FMath::Square(2950.))continue;
  const double Phase=Cloth.Pin.Y*.014+Cloth.Pin.X*.003;
  const double Side=FMath::Sign(Cloth.Pin.X);
  const double Segment=Cloth.Height/9.;
  FVector P=Cloth.Pin;
  for(int n=0;n<9;++n){
   const double U=(n+.5)/9.;
   const double Billow=.35+.17*sin(.88*T+Phase)+.18*sin(T*3.7-U*4.1+Phase)+.12*cos(T*6.3-U*6.9-Phase);
   // Positive x on the right is inward. Limit inward excursion to the awning depth.
   const double Bend=FMath::Clamp(Side*G.Wind37.X*.005*(.24+.78*Billow),-.83,.17);
   const FVector Guide(Side*(Bend-.14)*U,.0023*G.Wind37.Y*U,-1.);
   const FVector Q=P+Segment*Guide.GetSafeNormal();
   const FQuat R=FRotationMatrix::MakeFromZY(Q-P,FVector::RightVector).ToQuat();
   Pieces.Emplace(R,(P+Q)*.5,FVector(.011,Cloth.Width*.01,(Segment+.23)*.01));
   P=Q;
  }
 }
 City37::Draw(Strips38.Get(),Pieces);
}
void FCityLife37::Start(AZeroRunner& G){
 Record38=G.Test||G.Demo||G.Capture;
 WindOff38=Record38&&FParse::Param(FCommandLine::Get(),TEXT("ZeroWindOff38"));
 Reverse38=Record38&&FParse::Param(FCommandLine::Get(),TEXT("ZeroReverse38"));
 NoShadow38=Record38&&FParse::Param(FCommandLine::Get(),TEXT("ZeroShadowOff38"));
 NoLight38=Record38&&FParse::Param(FCommandLine::Get(),TEXT("ZeroLightOff38"));
 SideStreet38(G);
 Rain=City37::Batch(G,"Plane","Rain37");Dust=City37::Batch(G,"Plane","Rain37");
 Collars40=City37::Batch(G,"Cylinder","Brass");
 Collars40->SetCullDistances(2700,3300);
 // R9. One pool of bending sheets replaces the rigid cards and tar blobs.
 const bool Sheet9=FPackageName::DoesPackageExist(TEXT("/Game/Zero/Kit/Sheet9"))&&FPackageName::DoesPackageExist(TEXT("/Game/Zero/M_Sheet9"));
 Paper=City37::Batch(G,Sheet9?"Sheet9":"Plane",Sheet9?"Sheet9":"EnamelIvory");
 for(int i=0;i<G.City.Num();++i){
  const auto& B=G.City[i];
  if(B.Type==EBlockType::Span)Roofs.Add(i);
  if(B.Type==EBlockType::Tower){
   // Same rotated 958 x 210 cm canopy and 960 x 1120 cm plan as District.cpp.
   const FVector Across=B.R.Vector().GetAbs(),Along=B.R.RotateVector(FVector::RightVector).GetAbs();
   const FVector Half=Across*479.+Along*652.5;
   Awnings38.Add({B.P+B.R.RotateVector({0.,467.5,0.}),Half,i});
   Walls9.Add({B.P+B.R.RotateVector({0.,560.,0.}),Across*482.+Along*576.,i});
  }
 }
 for(auto& L:Lines)for(int side=0;side<2;++side){
  const int sign=side?1:-1;
  const FVector Hook=L.At(3,6*sign,sign,FVector::ZeroVector);
  double Nearest=555.;
  for(int i=0;i<G.City.Num();++i){
   const auto& B=G.City[i];
   if(B.Type!=EBlockType::Tower||FMath::Abs(B.P.Y-sign*880.)>10.)continue;
   const double Distance=FMath::Abs(B.P.X-Hook.X);
   if(Distance<Nearest){L.Anchor[side]=i;Nearest=Distance;}
  }
 }
 auto Pool=[&](TArray<FMark>& Marks,int Count,FString Name){
  for(int i=0;i<Count;++i){
   auto* C=NewObject<UStaticMeshComponent>(G.Block);
   City37::Visual(G,C,"Plane",Name);C->SetVisibility(false);
   C->RegisterComponent();
   auto& M=Marks.AddDefaulted_GetRef();M.Plane=C;M.Ink=C->CreateDynamicMaterialInstance(0);
  }
 };
 Pool(Boots,16,"Sole37");Pool(Rings,14,"Ring37");
}
FVector FCityLife37::FLine::At(int k,int j,int Half,FVector Wind) const{
 const double U=1.-FMath::Abs(j)/6.;
 FVector P(Along(Row)+23*k+j*17.,j*170.,1290.+85*Row+21*k-(190+16*k)*cos(j*PI/12));
 P+=Wind*(.09*U*(1.+.06*k));
 // An eyelet that comes closer lets the span hang deeper, one that leaves pulls it taut.
 const double Close10=Pull[0].Y-Pull[1].Y,Sag10=190.+16.*k;
 if(Close10!=0.||!Pull[0].IsZero()||!Pull[1].IsZero()){
  const double W=.5+j/12.;
  P+=Pull[1]*W+Pull[0]*(1.-W);
  P.Z-=cos(j*PI/12)*(Close10>0.?FMath::Sqrt(Sag10*Sag10+.375*2040.*Close10)-Sag10:-FMath::Min(.85*Sag10,-1.6*Close10));
 }
 if(Age<0.f)return P;
 // The break opens into two separate free ends. Rotate each half about its
 // own rooftop eyelet so the arc does not stretch out like an elastic band.
 const double T=Age*(1.+k*.041);
 const FVector Pivot=FVector(Along(Row)+23*k+Half*102,Half*1020.,1290.+85*Row+21*k)+Pull[Half>0?1:0];
 // Limit the sweep so that the overshoot does not bury the tips in the shops.
 const double A=.765*(1.-exp(-2.25*T)*(cos(5.*T)+.45*sin(5.*T)));
 FVector Tail=Pivot+FQuat(FVector::ForwardVector,Half*A).RotateVector(P-Pivot);
 Tail.X+=U*(k-2.5)*21.*(1.-exp(-5.*T));
 Tail.Z=FMath::Max(Tail.Z,21.+k*2.);
 const double Drop=Fall[Half>0?1:0];
 if(Drop>=0.){
  const double Rest=FMath::SmoothStep(.15,1.95,Drop);
  // Lay out the lead along the kerb. Keep opposite ends separate and retain
  // their length along the road instead of compressing them into a short stub.
  const double N=FMath::Abs(j)-3.;
  const int Side=Half>0?1:0;
  const double TargetX=Along(Row)+23.*k+Half*(151.*N+18.*sin(N+k));
  const double TargetY=Half*(260.+108.*sin(1.05*N+.19*k)+k*10.);
  Tail.X=FMath::Lerp(Tail.X,TargetX,Rest);
  Tail.Y=FMath::Lerp(Tail.Y,TargetY,Rest)+U*Kick[Side];
  Tail.Z-=490.*Drop*Drop;
 }
 return Tail;
}
FVector FCityLife37::FLine::Supported(const AZeroRunner& G,int k,int j,int Side) const{
 FVector P=At(k,j,Side,G.Wind37);
 if(Fall[Side>0?1:0]>=0.&&P.Z<30.){
  const double Radius=k==3?3.5:1.5;
  const double Contact=G.PavingZ(P)+Radius;
  P.Z=FMath::Max(P.Z,Contact);
 }
 return P;
}
void FCityLife37::FLine::Report38(AZeroRunner& G,const TCHAR* Event,int Subject,FVector P) const{
 if(!G.Life37||!G.Life37->Record38)return;
 G.Life37->WireTrace38+=FString::Printf(TEXT("%d,%.4f,%s,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%.2f,%.2f,%.2f,%.2f\n"),
  G.Frame-1,G.Clock,Event,Section,Anchor[0],Anchor[1],Subject,int(Swept),Blackout.Num(),Age,Fall[0],Fall[1],
  Light.IsValid()?int(Light->Intensity>0):0,P.X,P.Y,P.Z,G.PavingZ(P));
}
void FCityLife37::FLine::Animate(AZeroRunner& G,float Delta){
 if(!Cord.IsValid())return;
 if(Age>=0.f)Age+=Delta;
 for(int s=0;s<2;++s)if(Fall[s]>=0.){
  const int Side=s?1:-1;
  const FVector EndPoint=Supported(G,3,0,Side);
  if(!Touched[s]&&EndPoint.Z<=G.PavingZ(EndPoint)+3.51){
   Touched[s]=true;
   Report38(G,TEXT("ground"),Anchor[s],EndPoint);
  }
  if(Touched[s]){
   // Non-blocking cable end. A shoe can brush it aside but it cannot trip
   // the runner or allocate a new rigid body. Damping returns it to rest.
   if(G.Screen==EScreen::Run&&G.GetCharacterMovement()->IsMovingOnGround()&&
      G.GetVelocity().Size2D()>50.&&FVector::Dist2D(G.GetActorLocation(),EndPoint)<28.&&
      FMath::Abs(EndPoint.Z-G.GetActorLocation().Z)<124.&&G.Clock>LastKick[s]+.4){
    KickSpeed[s]=FMath::Clamp(G.GetVelocity().Y+Side*112.,-190.,190.);
    LastKick[s]=G.Clock;Report38(G,TEXT("brush"),Anchor[s],EndPoint);
   }
   const double D=FMath::Min(.06,double(Delta));
   KickSpeed[s]+=(-88.*Kick[s]-10.*KickSpeed[s])*D;Kick[s]+=KickSpeed[s]*D;
  }
 }
 TArray<FTransform> Links;Links.Reserve(72);
 for(int k=0;k<6;++k)for(int j=-6;j<6;++j){
  const int Side=j<0?-1:1;
  Links.Add(City37::Rod(Supported(G,k,j,Side),Supported(G,k,j+1,Side),k==3?7.:3.));
 }
 City37::Draw(Cord.Get(),Links);
 if(Age<0.f||!Light.IsValid())return;
 // Three short, irregular blue strikes. A darkened circuit stays out until reset.
 if(Age>.62f){
  Light->DestroyComponent();Light.Reset();if(Flash.IsValid())Flash->DestroyComponent();Flash.Reset();
  for(int i:Blackout){G.SetSignLevel(G.Circuits[i],0.f);if(auto* L=G.Circuits[i].Spill.Get())L->SetIntensity(0.f);}
  Report38(G,TEXT("dark"),INDEX_NONE,Supported(G,3,0,-1));return;
 }
 const bool On=Age<.105f||(Age>.148f&&Age<.225f)||(Age>.335f&&Age<.416f);
 const FVector End=At(3,0,-1,G.Wind37);
 Light->SetWorldLocation(End);Light->SetIntensity(On?645.f:0.f);
 for(int i:Blackout)G.SetSignLevel(G.Circuits[i],On?.12f:.56f);
 if(!Flash.IsValid())return;
 Flash->SetVisibility(On);
 if(!On)return;
 FRandomStream Strobe(4192+int(Age*67.f)+Row);
 TArray<FTransform> Arc;
 for(int Side:{-1,1}){
  FVector A=At(3,0,Side,G.Wind37);
  const FVector Start=A;
  FVector B=Age<.20f?At(3,0,-Side,G.Wind37):At(0,0,Side,G.Wind37);
  for(int j=1;j<=8;++j){
   const FVector H=FMath::Lerp(Start,B,j*.125)+Strobe.VRand()*(j==8?0.:17.);
   Arc.Add(City37::Rod(A,H,3.7));A=H;
  }
 }
 City37::Draw(Flash.Get(),Arc);
}
void AZeroRunner::DropLines37(int Tower){
 if(!Life37)return;
 for(auto& L:Life37->Lines){
  const bool Attached=L.Anchor[0]==Tower||L.Anchor[1]==Tower;
  if(Attached)QueueSection(L.Section,.2f);
  L.Report38(*this,Attached?TEXT("attached"):TEXT("unrelated"),Tower,City[Tower].P);
 }
}
// Query the animated visuals. A swept point can break the line without
// turning every decorative segment into a physics body or camera blocker.
bool AZeroRunner::TouchLine37(FVector A,FVector B,double Radius){
 if(!Life37||FMath::Max(A.Z,B.Z)<409.||FMath::Min(A.Z,B.Z)>2000.)return false;
 for(auto& L:Life37->Lines){
  const auto& Span=City[L.Section];
  if(L.Age>=0.f||Span.Down||Span.Delay>=0||
    FMath::Abs(Span.P.X-(A.X+B.X)*.5)>280.+Radius+FMath::Abs(A.X-B.X)*.5)continue;
  for(int k=0;k<6;++k)for(int j=-6;j<6;++j){
   FVector P,Q;
   const int Side=j<0?-1:1;
   FMath::SegmentDistToSegmentSafe(A,B,L.At(k,j,Side,Wind37),L.At(k,j+1,Side,Wind37),P,Q);
   if(FVector::DistSquared(P,Q)<=FMath::Square(Radius+(k==3?3.5:1.5))){
    L.Swept=true;L.Hit=Q;L.Report38(*this,TEXT("swept"),k,Q);
    QueueSection(L.Section,0);return true;
   }
  }
 }
 return false;
}
void AZeroRunner::SnapLine37(int Index){
 if(!Life37)return;
 for(auto& L:Life37->Lines)if(L.Section==Index&&L.Age<0.f&&L.Cord.IsValid()){
  L.Cord->SetVisibility(true);L.Age=0.f;++Cuts37;
  const FVector Cut=L.At(3,0,1,Wind37);
  for(int i=0;i<Circuits.Num();++i){
   auto& C=Circuits[i];
   if(Felled10(C.Section)||C.ReadyAfter>=1.e8f||FVector::Dist2D(Cut,C.Centre)>1090.)continue;
   if(FailingSign==i)FailingSign=INDEX_NONE;
   C.ReadyAfter=1.e9f;L.Blackout.Add(i);Cue42("Sign_Off","power_loss",C.Socket,.55f);
  }
  L.Flash=City37::Batch(*this,"Cylinder","Cyan");
  auto* Lamp=NewObject<UPointLightComponent>(Block);
  Lamp->SetupAttachment(Block->GetRootComponent());Lamp->SetMobility(EComponentMobility::Movable);
  Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetLightColor({.39f,.77f,1.f});
  Lamp->SetAttenuationRadius(845.f);Lamp->SetCastShadows(false);Lamp->RegisterComponent();
  L.Light=Lamp;L.Animate(*this,0.f);
  const FVector Origin38=L.Swept?L.Hit:Cut;
  L.Report38(*this,TEXT("snap"),INDEX_NONE,Origin38);
  FX(3,Origin38,1.65f);++Flashes37;Foley37("Cable",Origin38);return;
 }
}
void AZeroRunner::ResetLife37(){
 if(!Life37)return;
 auto& S=*Life37;
 // BreakProp saves world transforms. Recover each banner's authored pose
 // before Reactions.cpp adds its instances back to the moving batch.
 for(auto& Item:RemovedProps){
  auto* C=Item.Batch.Get();
  if(C&&C->ComponentHasTag("PoleDressing35"))
   Item.Tx=Item.Tx.GetRelativeTransform(C->GetComponentTransform());
 }
 for(auto& A:S.Swings){
  A.Tilt=A.Velocity=FVector2D::ZeroVector;
  for(auto& Part:A.Parts)if(Part.IsValid())Part->SetRelativeTransform(FTransform::Identity);
  if(A.Light.IsValid())A.Light->SetRelativeLocation(A.LightOrigin);
 }
 for(auto& L:S.Lines){
  if(L.Light.IsValid())L.Light->DestroyComponent();
  if(L.Flash.IsValid())L.Flash->DestroyComponent();
  L.Light.Reset();L.Flash.Reset();L.Age=-1.f;
  const bool WasBroken=L.Swept||!L.Blackout.IsEmpty()||L.Fall[0]>=0.||L.Fall[1]>=0.;
  L.Fall[0]=L.Fall[1]=-1.;L.Swept=false;
  for(int s=0;s<2;++s){L.Pull[s]=FVector::ZeroVector;L.Touched[s]=false;L.Kick[s]=L.KickSpeed[s]=0.;L.LastKick[s]=-1.;}
  for(int i:L.Blackout){Cue42("Sign_On","power_restore",Circuits[i].Socket,.52f);Circuits[i].ReadyAfter=0.f;SetSignLevel(Circuits[i],1.f);}
  L.Blackout.Reset();L.Animate(*this,0.f);
  if(WasBroken)L.Report38(*this,TEXT("reset"),INDEX_NONE,L.At(3,0,1,Wind37));
 }
 for(auto* Pool:{&S.Boots,&S.Rings})for(auto& M:*Pool){M.Age=-1.f;if(M.Plane.IsValid())M.Plane->SetVisibility(false);}
 S.LastWet=-1.;S.InAir38=false;S.Landing38=-1.;S.Impact38=0.;
 S.Planted[0]=S.Planted[1]=false;
 S.LastPrint[0]=S.LastPrint[1]=FVector::ZeroVector;
 S.BootCursor=S.RingCursor=0;S.Foam.Reset();
 S.NextMist=S.NextCreak=S.NextFlutter=S.NextDrip=S.NextDrop=StreetClock;
 for(auto& Tap:S.Drips)Tap.Last=-1.;
 Prints37=Cuts37=Flashes37=0;
}

void FCityLife37::Save38(const AZeroRunner& G) const{
 if(!Record38)return;
 auto Flush=[&](FString File,FString Header,const FString& Trace){
  FFileHelper::SaveStringToFile(Header+TEXT("\n")+Trace,*(G.Folder/File));
 };
 Flush("wire38.csv","frame,clock_s,event,line,anchor_l,anchor_r,subject,swept,blackout_count,age_s,fall_l_s,fall_r_s,flash,x,y,z,ground_z",WireTrace38);
 Flush("sole38.csv","frame,clock_s,side,landing,heading_deg,velocity_heading_deg,speed,sole_gap_cm,x,y,floor_z,shelter,film_mm,pressure,ring,wet_trigger",SoleTrace38);
 if(G.Capture)Flush("prints40.csv","frame,slot,age_s,life_s,fade,x,y,z,heading_deg,screen_x,screen_y",PrintTrace40);
 Flush("city38.csv","frame,clock_s,eye_x,eye_y,eye_z,wind_x,wind_y,wind_off,reversed,lighting_off,shadow_off,shadow_count,lamp_x,lamp_y,lamp_z,side_lamp,streamer_parts,shelter_a,shelter_b,city_cpu_ms",CityTrace38);
}
FVector FCityLife37::WindAt(double T) const{
 if(WindOff38)return FVector::ZeroVector;
 // Slowly veering crosswind and intermittent gust fronts. Rain, flames,
 // spray and hanging loads share this clock, including the reverse control.
 const double Gust=.5+.32*sin(T*1.82)+.18*cos(T*.78);
 const double Veer=T*.56+.39*sin(T*.31);
 return FVector(65.+154.*Gust,68.*sin(Veer)+33.*sin(T*2.11),0.)*(Reverse38?-1.:1.);
}
void FCityLife37::Tick(AZeroRunner& G,float Delta){
 const double Cpu38=Record38?FPlatformTime::Seconds():0.;
 const FVector Lens=G.ReviewImpact?G.ReviewEye:G.PC&&G.PC->PlayerCameraManager?G.PC->PlayerCameraManager->GetCameraLocation():G.Eye;
 const double T=G.StreetClock;
 const double Direction38=WindOff38?0.:Reverse38?-1.:1.;
 G.Wind37=WindAt(T);
 // Advect particles by the velocity integral. Changing the control now
 // changes velocity instead of teleporting everything by a fixed distance.
 Draft38+=WindAt(T-.5*Delta)*Delta;
 const int Steps=FMath::Clamp(FMath::CeilToInt(Delta*45.),1,5);
 const double Dt=double(Delta)/Steps;
 FSwing* Shadow=nullptr;
 double Best=1260.;
 for(auto& S:Swings){
  if(G.City[S.Section].Down)continue;
  if(S.Parts.IsEmpty()||!S.Parts[0].IsValid()||S.Parts[0]->GetInstanceCount()==0)continue;
  const double Range=FVector::Dist(Lens,S.Pivot);
  if(Range>3200.)continue;
  const double Seed=.004*S.Pivot.X+.007*S.Pivot.Y;
  const bool Cloth=S.Load==ELoad::Cloth;
  const double MassScale=1.+.106*sin(Seed*1.8);
  const double Rate=(Cloth?10.:S.Load==ELoad::Board?4.8:S.SideLamp?3.16:3.8)*MassScale;
  const double Front=T-.00075*S.Pivot.X*Direction38-.00044*S.Pivot.Y;
  const double Air=Direction38*(.5+.32*sin(Front*1.82)+.18*cos(Front*.78)+
      .37*sin(Front*3.61+Seed)+.23*sin(Front*5.3+Seed*3.));
  const double Drag=Cloth?.35:S.Load==ELoad::Board?.10:S.SideLamp?.242:.187;
  const double Flutter39=FMath::Clamp(double(G.Wind37.X)/145.,-1.,1.)*sin(T*2.37+S.Pivot.Y*.013+S.Pivot.X*.006);
  const FVector2D Target(G.Wind37.Y*.005+Air*.34+.095*Flutter39,
                         Air*-.62-G.Wind37.X*.0016+.088*Flutter39);
  for(int step=0;step<Steps;++step){
   S.Velocity+=((Target*Drag-S.Tilt)*Rate*Rate-S.Velocity*(.98*Rate))*Dt;
   S.Tilt+=S.Velocity*Dt;
  }
  const FQuat Q=FQuat(FVector::ForwardVector,S.Tilt.X)*FQuat(FVector::RightVector,S.Tilt.Y);
  const FTransform Motion(Q,S.Pivot-Q.RotateVector(S.Pivot));
  for(auto& Part:S.Parts)if(Part.IsValid())Part->SetRelativeTransform(Motion);
  if(auto* L=S.Light.Get()){
   L->SetRelativeLocation(Motion.TransformPosition(S.LightOrigin));
   // Rank by the moving emitter. Keep the current shadow until a second
   // lamp is appreciably closer, so a swaying pair cannot trade every tick.
   const double LampRange=FVector::Dist(Lens,L->GetComponentLocation());
   const double Rank=LampRange*(L->CastShadows?.89:1.);
   if(LampRange<1260.&&Rank<Best&&L->Intensity>.1f){Shadow=&S;Best=Rank;}
   if(T>NextCreak&&S.Velocity.Size()>.15&&Range<1480.){
    G.Foley37("Lantern",S.Pivot,.52f);NextCreak=T+Foam.FRandRange(4.3f,7.4f);
   }
  }
  if(Cloth&&T>NextFlutter&&S.Velocity.Size()>.42&&Range<1270.){
   G.Foley37("Paper",S.Pivot,.37f);NextFlutter=T+Foam.FRandRange(2.8f,6.f);
  }
 }
 // Limit moving shadow maps to one nearby fixture, and only above Low.
 for(auto& S:Swings)if(auto* L=S.Light.Get()){
  const bool Cast=&S==Shadow&&G.Quality>0&&!NoShadow38;
  if(bool(L->CastShadows)!=Cast)L->SetCastShadows(Cast);
 }
 TArray<FTransform> Collars;
 Collars.Reserve(Lines.Num()*4);
 for(auto& L:Lines){
  bool Falling=L.Age>=0.f&&L.Age<2.2;
  if(L.Age>=0.f)for(int side=0;side<2;++side){
   const int Support=L.Anchor[side];
   if(G.City.IsValidIndex(Support)&&G.City[Support].Down){
    Falling|=L.Fall[side]<2.2;
    if(L.Fall[side]<0.)L.Report38(G,TEXT("release"),Support,L.At(3,0,side?1:-1,G.Wind37));
    L.Fall[side]=FMath::Max(0.,L.Fall[side])+Delta;
   }
  }
  if(Falling||FMath::Abs(Lens.X-G.City[L.Section].P.X)<2900.){
   L.Animate(G,Delta);
   // Keep a pair of brass sleeves on the visible side of each anchorage.
   // Release carries them along the same rendered link. Thin the sleeve
   // to the line diameter as it settles, so it stays above the paving.
   for(int Side:{-1,1}){
    const FVector A=L.Supported(G,3,Side*4,Side);
    const FVector B=L.Supported(G,3,Side*5,Side);
    const FVector Tangent=(B-A).GetSafeNormal();
    const double Width=7.+8.*FMath::SmoothStep(24.,110.,FMath::Min(A.Z,B.Z));
    for(double Reach:{13.,41.}){
     const FVector End=B-Tangent*Reach;
     Collars.Add(City37::Rod(End,End-Tangent*15.,Width));
    }
   }
  }
 }
 City37::Draw(Collars40.Get(),Collars);
 if(T>=NextMist){
  NextMist=T+.083;
  for(int i=0;i<Origins.Num();++i)if(auto* C=G.MistBanks[i].Get())
   C->SetRelativeLocation(Origins[i]+G.Wind37*.39+Direction38*FVector(86.*sin(.61*T+i),41.*sin(.49*T-i),8.*cos(.79*T+i)));
  for(auto& Vent:Vents)if(auto* V=Vent.Get()){
   V->SetVariableVec3("User.Wind",G.Wind37);
   V->SetWorldRotation(FRotationMatrix::MakeFromZ(G.Wind37+FVector(0,0,485)).Rotator());
  }
 }
 Cloth38(G,Lens,T);
 Weather(G,Lens,Delta);
 // The last short sample is the tick that advances to the save stage.
 const bool EveryFrame38=G.Ambient37&&FParse::Param(FCommandLine::Get(),TEXT("ZeroMotion38"));
 const bool CaptureAir=G.Ambient37&&G.Ticks37>0&&
     (EveryFrame38?G.Phase<=90:(G.Phase<90&&G.Ticks37%10==1));
 if(Record38&&(CaptureAir||(!G.Ambient37&&G.Clock>=NextSample38))){
  NextSample38=G.Clock+.098f;
  int ShadowCount=0;
  for(auto& S:Swings)if(auto* Lamp=S.Light.Get())ShadowCount+=Lamp->CastShadows?1:0;
  FVector LightPoint=Shadow&&Shadow->Light.IsValid()?Shadow->Light->GetComponentLocation():FVector::ZeroVector;
  auto Instances=[](const FBatch& B){return B.IsValid()?B->GetInstanceCount():0;};
  const double Cost=(FPlatformTime::Seconds()-Cpu38)*1000.;
  CityTrace38+=FString::Printf(TEXT("%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%d,%d,%d,%.5f\n"),
   G.Frame-1,G.Clock,Lens.X,Lens.Y,Lens.Z,G.Wind37.X,G.Wind37.Y,int(WindOff38),int(Reverse38),
   int(NoLight38),int(NoShadow38),ShadowCount,LightPoint.X,LightPoint.Y,LightPoint.Z,
   int(Shadow&&Shadow->SideLamp),Instances(Strips38),
   int(Dry(G,{680,2520,1})),int(Dry(G,{714,2520,1})),Cost);
  if(CaptureAir)G.Breeze37+=FString::Printf(TEXT("%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d\n"),
   G.Frame-1,G.Clock-2.4333333,Lens.X,Lens.Y,Lens.Z,G.Wind37.X,G.Wind37.Y,
   LightPoint.X,LightPoint.Y,LightPoint.Z,ShadowCount,Instances(Rain),Instances(Dust),Instances(Paper),Instances(Wrappers));
 }
}

bool FCityLife37::Dry(const AZeroRunner& G,FVector P) const{
 // Test extant deck footprints, not a distance from the player. A lost span
 // immediately opens the street to rain. Include the first storey awnings.
 for(int i:Roofs){
  const auto& B=G.City[i];
  if(!B.Down&&P.Z<B.P.Z&&FMath::Abs(P.X-B.P.X)<210.&&FMath::Abs(P.Y)<885.)return true;
 }
 if(FMath::Abs(P.X)<694.||FMath::Abs(P.Y)<694.)return false;
 for(const auto& Roof:Awnings38){
  if(FMath::Abs(P.X-Roof.Center.X)>Roof.Half.X||FMath::Abs(P.Y-Roof.Center.Y)>Roof.Half.Y)continue;
  if(!G.City[Roof.Section].Down)return true;
 }
 return false;
}
double FCityLife37::Film38(const AZeroRunner& G,FVector P,double Floor) const{
 // Millimetres of surface film, approximated by static low spots and runoff.
 // Rough asphalt drains slowly. Raised walkways carry a thin sheen only.
 if(Dry(G,P)||(G.Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroDry38"))))return 0.;
 if(Floor>.5)return .34;
 const double Hollow=.51+.24*sin(.019*P.X+.021*P.Y)+.21*cos(.017*P.Y-.009*P.X)+.12*sin(.063*P.X);
 return .4+3.75*FMath::SmoothStep(.32,.94,Hollow);
}
// Use the final camera at screenshot delivery. During Weather the view
// cache can still describe the previous exposure on a moving camera.
void FCityLife37::Expose40(AZeroRunner& G){
 // Projection is a crop hint only. Occlusion, render lag and visibility
 // still need checking against the captured frame. Never run this in play.
 if(G.Capture&&G.PC&&!G.Ambient37){
  for(int i=0;i<Boots.Num();++i){
   const auto& M=Boots[i];
   if(M.Age<0.f||!M.Plane.IsValid()||!M.Ink.IsValid())continue;
   const FVector Point=M.Plane->GetComponentLocation();
   FVector2D XY;
   if(!G.PC->ProjectWorldLocationToScreen(Point,XY))continue;
   const float Life=5.2f*M.Decay;
   PrintTrace40+=FString::Printf(TEXT("%d,%d,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f\n"),
    G.Frame-1,i,M.Age,Life,M.Strength*(1.f-FMath::SmoothStep(.19f,1.f,M.Age/Life)),Point.X,Point.Y,Point.Z,
    M.Plane->GetComponentRotation().Yaw,XY.X,XY.Y);
  }
 }
}

void FCityLife37::Weather(AZeroRunner& G,FVector Lens,float Delta){
 const double T=G.StreetClock;
 constexpr float SoleLife=5.2f;
 auto Fade=[](const FMark& M,float H,bool Ring){
  return M.Strength*(1.f-FMath::SmoothStep(Ring?.06f:.19f,1.f,H));
 };
 auto Evolve=[&](TArray<FMark>& Marks,float Life,bool Circular){
  for(auto& M:Marks)if(M.Age>=0.f&&M.Plane.IsValid()){
   M.Age+=Delta;const float H=M.Age/(Life*M.Decay);
   if(H>=1.f){M.Age=-1.f;M.Plane->SetVisibility(false);continue;}
   if(Circular){
    const double Width=.048+.42*H*(1.42-.42*H)*M.Spread;
    M.Plane->SetRelativeScale3D({Width,Width*M.Shape,.01});
   }
   if(auto* Ink=M.Ink.Get()){
    Ink->SetScalarParameterValue("Fade",Fade(M,H,Circular));
    if(!Circular&&M.Age-Delta<.11f){
     // The first few frames carry a narrow impression. Water reaches
     // the outer lugs before the sole lifts. Keep the contact point fixed.
     const float Load=FMath::SmoothStep(0.f,.11f,M.Age);
     Ink->SetScalarParameterValue("Pressure38",M.Spread*(.64f+.36f*Load));
    }
   }
  }
 };
 Evolve(Boots,SoleLife,false);Evolve(Rings,.47f,true);
 auto Mark=[&](TArray<FMark>& Pool,int& Cursor,FVector P,double Yaw,FVector Scale,double Film,double Pressure){
  auto& M=Pool[Cursor++%Pool.Num()];M.Age=0.f;
  const bool Ring=&Pool==&Rings;
  const float Wetness=FMath::Clamp(float(.17+Film*.21),.18f,1.f);
  const float Variation=Foam.FRand();
  // Ring spread and full sole pressure share the existing pool field.
  M.Spread=Ring?float(.48+.51*Wetness+.26*Pressure):float(Pressure);
  M.Shape=.78f+.21f*Variation;
  // A pressure print transfers a darker tread against reflected light.
  // Deep pools disturb more water but refill faster than coarse asphalt.
  M.Strength=Ring?float(.34*(.52+.48*Wetness)*(.51+.49*Pressure)):
                   float(.96*(.71+.29*Wetness)*(.68+.32*Pressure));
  M.Decay=Ring?.69f+.34f*Wetness+.21f*Variation:
               .97f-.29f*Wetness+.17f*Variation;
  if(auto* Ink=M.Ink.Get()){
   Ink->SetScalarParameterValue("Fade",M.Strength);
   // Water squeezed into the grooves saturates faster than the surrounding
   // film. Keep left/right tread geometry stable from one stride to the next.
   const float Transfer=1.f-(1.f-Wetness)*(1.f-Wetness);
   Ink->SetScalarParameterValue("Wetness38",Ring?Wetness:Transfer);
   Ink->SetScalarParameterValue("Pressure38",float(Pressure)*(Ring?1.f:.64f));
   Ink->SetScalarParameterValue("Variation38",Ring?Variation:.42f+.16f*Variation);
  }
  if(auto* Plane=M.Plane.Get()){
   Plane->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),P,Scale));Plane->SetVisibility(true);
  }
 };
 auto Ripple=[&](FVector P,double Pressure){
  const double Base=G.PavingZ(P),Film=Film38(G,P,Base);
  if(Film<1.85)return false;
  P.Z=Base+.61;
  const double Yaw=Foam.FRandRange(-180.f,180.f);
  const double Drift=FMath::Clamp(G.Wind37.Size2D()/250.,0.,1.);
  Mark(Rings,RingCursor,P,G.Wind37.Rotation().Yaw+Yaw*(1.-Drift),FVector(.054,.054,.01),Film,Pressure);
  return true;
 };
 const bool Playing=G.Screen==EScreen::Run&&G.NovaBody6&&!G.Crushed;
 const bool Falling=Playing&&G.GetCharacterMovement()->IsFalling();
 if(Falling)Impact38=FMath::Max(Impact38,-G.GetVelocity().Z);
 if(Playing&&InAir38&&G.GetCharacterMovement()->IsMovingOnGround())Landing38=T;
 InAir38=Falling;
 const bool Landing=Landing38>=0.&&T-Landing38<.09;
 if(!Landing&&!Falling)Impact38=0.;
 const double Speed38=G.GetVelocity().Size2D();
 const bool Moving=Playing&&G.GetCharacterMovement()->IsMovingOnGround()&&(Speed38>36.||Landing);
 for(int i=0;i<2;++i){
  if(!Moving){Planted[i]=false;continue;}
  const FVector Sole=G.NovaBody6->GetBoneLocation(i?"ball_r":"ball_l");
  const FVector Ankle=G.NovaBody6->GetBoneLocation(i?"foot_r":"foot_l");
  FVector Contact7;
  if(!SoleProbe7::Lowest(G.NovaBody6.Get(),i,Contact7)){Planted[i]=false;continue;}
  const FVector Axis=(Sole-Ankle).GetSafeNormal2D();
  // Place the mark halfway between heel and toe contact, projected onto
  // the ground. Do not assume every character has the same forefoot.
  FVector P=FMath::Lerp(Ankle-Axis*7.,Sole,.5);
  const double Floor=G.PavingZ(P);
  const double Gap=Contact7.Z-G.PavingZ(Contact7);
  if(Gap>5.2||Gap<-3.5||Axis.IsNearlyZero()){Planted[i]=false;continue;}
  if(!Planted[i]&&Gap<.72&&(Landing||FVector::Dist2D(P,LastPrint[i])>27.)){
   Planted[i]=true;LastPrint[i]=P;P.Z=Floor+.76;
   const double Film=Film38(G,P,Floor);
   const double Pressure=FMath::Clamp(.39+.00071*Speed38-.052*Gap+(Landing?.00094*Impact38:0.),.25,1.);
   const double Heading=Axis.Rotation().Yaw;
   bool Ring=false,Triggered=false;
   if(Film>0.){
    // Sole37 is two-sided. Mirror its lateral UV across the direction of
    // travel for the opposite arch without reversing heel and toe.
    const double Across=(i?-1.:1.)*(.111+.016*Pressure);
    Mark(Boots,BootCursor,P,Heading,FVector(.28+.016*Pressure,Across,.01),Film,Pressure);
    Ring=Ripple(P,Pressure);
    ++G.Prints37;
    const FVector Base38=G.GetActorLocation();
    const double Y38=FMath::Abs(Base38.Y);
    const bool WetLane=Y38<=510.||(Y38>=550.&&FMath::Abs(Base38.X)<=800.);
    if(T-LastWet>.145&&WetLane&&!Dry(G,Base38)){
     LastWet=T;Triggered=FMath::Abs(G.Stride42[i]-G.Clock)<.04f;
    }
   }
   if(Record38)SoleTrace38+=FString::Printf(TEXT("%d,%.4f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%d,%.4f,%.4f,%d,%d\n"),
    G.Frame-1,G.Clock,i,int(Landing),Heading,G.GetVelocity().Rotation().Yaw,Speed38,Gap,P.X,P.Y,Floor,
    int(Dry(G,P)),Film,Pressure,int(Ring),int(Triggered));
  }
 }
 if(T>NextDrop){
  NextDrop=T+(G.Quality?.067:.148);
  const FVector P=Lens+FVector(Foam.FRandRange(-717,717),Foam.FRandRange(-605,605),0.);
  Ripple(P,.26);
 }
 // Stable, world-anchored cells wrap outside the near view. No history of
 // particle actors and no accumulating textures, even in a long menu take.
 TArray<FTransform> Drops,Motes;
 FRandomStream Noise(81073);
 auto Wrap=[](double X,double Origin,double Size){
  return X-Size*FMath::FloorToDouble((X-Origin)/Size+.5);
 };
 auto Streak=[&](FVector P,FVector V,double Width,double Length){
  const FQuat Q=FRotationMatrix::MakeFromYZ(V,(Lens-P).GetSafeNormal()).ToQuat();
  Drops.Emplace(Q,P,FVector(Width,Length,1.)*.01);
 };
 // The same rain front drives visible streaks, runoff and the audio bed.
 // Hysteresis prevents retriggering a crossfade on individual gusts.
 const double Rain42=FMath::Clamp(.5+.38*sin(.113*T)+.0012*(G.Wind37.Size2D()-150.),0.,1.);
 if(Rain42>.82)RainState42=1;
 else if(Rain42<.20)RainState42=-1;
 else if(Rain42>.34&&Rain42<.68)RainState42=0;
 const int Count=G.Quality<1?94:G.Quality==1?182:306;
 const int NearCount=G.Screen==EScreen::Title&&!G.Opening36()&&G.MenuIn36>.57f?(G.Quality?128:68):0;
 Drops.Reserve(Count+NearCount+Drips.Num()+Rings.Num()*4);
 const FVector Drift=G.Wind37*.81;
 for(int j=0;j<Count;++j){
  const double Speed=Noise.FRandRange(.78,1.16);
  const double Z=FMath::Frac(T*Speed+Noise.FRand());
  const FVector P(Wrap(Noise.FRand()*2310.+Draft38.X*.81,Lens.X,2310.),
                  Wrap(Noise.FRand()*2310.+Draft38.Y*.81,Lens.Y,2310.),(1.-Z)*750.);
  const FVector Fall=Drift+FVector(0,0,-750.*Speed);
  const double Length=Noise.FRandRange(.017,.036)*Fall.Size();
  const bool Visible=P.Z>Length&&FVector::DistSquared(P,Lens)>FMath::Square(100.)&&!Dry(G,P);
  Streak(P,Fall,Visible?.36+.84*Rain42:.001,Visible?Length*(.74+.52*Rain42):.001);
 }
 if(NearCount){
  // A denser curtain on the camera side of the station, inside the existing
  // Rain37 batch. A separate seed keeps street drops and gameplay unchanged.
  FRandomStream NearRain(74301);
  const double Reveal=FMath::SmoothStep(.57,.91,double(G.MenuIn36));
  for(int j=0;j<NearCount;++j){
   const double Speed=NearRain.FRandRange(545.f,785.f);
   const double Down=FMath::Frac(T*Speed/265.+NearRain.FRand());
   const double X=Wrap(NearRain.FRand()*224.+Draft38.X*.81,0.,224.);
   const double Y=Wrap(NearRain.FRand()*557.+Draft38.Y*.81,0.,557.);
   const FVector P=G.Home+FVector(-173.+X,-224.+Y,167.-265.*Down);
   const FVector V=Drift+FVector(0.,0.,-Speed);
   // Fade the depth wrap before a drop moves to the far side of its cell.
   const double DropFade=Reveal*(1.-FMath::SmoothStep(81.,112.,FMath::Abs(X)))*FMath::SmoothStep(1.,18.,P.Z);
   const double Width=NearRain.FRandRange(.24f,.48f)*(.78+.39*Rain42);
   const double Length=NearRain.FRandRange(.010f,.022f)*V.Size();
   Streak(P,V,FMath::Max(.001,Width*DropFade),Length);
  }
 }
 for(int j=0;j<Drips.Num();++j){
  auto& Tap=Drips[j];
  const double Phase=FMath::Frac(T/(1.22+.26*(j%4))+j*.71);
  const double Age=Phase*(1.22+.26*(j%4));
  const double H=Tap.Mouth.Z-490.*Age*Age;
  FVector P=Tap.Mouth+G.Wind37*(.22*Age*Age);P.Z=H;
  if(!G.City[Tap.Section].Down&&FVector::Dist2D(Lens,Tap.Mouth)<1870.){
   if(H>18.)Streak(P,G.Wind37*.44+FVector(0.,0.,-980.),.98,3.+Age*14.);
   if(Tap.Last>18.&&H<=18.){
    Ripple(P,.26+.42*Rain42);
    if(T>=NextDrip&&FVector::Dist2D(P,Lens)<1030.){G.Foley37("Drip",P,.38f);NextDrip=T+G.AudioRand.FRandRange(2.f,6.f);}
   }
  }
  Tap.Last=H;
 }
 for(auto& M:Rings)if(M.Age>=0.f&&M.Age<.143f&&M.Plane.IsValid()){
  for(int j=0;j<4;++j){
   const double A=j*1.571+FMath::DegreesToRadians(M.Plane->GetRelativeRotation().Yaw);
   const FVector V=FVector(71.*cos(A),71.*sin(A),72.)+G.Wind37*(.22*M.Age);
   const FVector P=M.Plane->GetComponentLocation()+M.Age*V-FVector(0,0,490.*M.Age*M.Age);
   Streak(P,V-FVector(0,0,980.*M.Age),.98,2.4);
  }
 }
 // Stable suspended particles in both axes of the district. They stay near
 // ground level in camera cells, with no synchronized lateral oscillation.
 for(int j=0;j<52;++j){
  const double A=j*.82+T*(.49+.04*(j%7));
  const FVector P(Wrap(j*313.+Draft38.X*.19,Lens.X,1570.),
                  Wrap(j*592.+Draft38.Y*.27,Lens.Y,1560.),184.+137.*sin(A));
  if(FVector::DistSquared(P,Lens)<FMath::Square(108.)||Dry(G,P))continue;
  Motes.Emplace(FRotationMatrix::MakeFromZ(Lens-P).ToQuat(),P,FVector(.012,.013,.01));
 }
 Paper9(G,Lens,Delta);
 City37::Draw(Rain.Get(),Drops);City37::Draw(Dust.Get(),Motes);
}
