#include "Pall11.h"
#include "Zero.h"
#include "Topple10.h"
#include "City37.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHI.h"
#include "RHIStats.h"

namespace Pall11
{
constexpr int32 Own=12; // Numbers that travel with each cloud.
const FTransform Away(FQuat::Identity,FVector(0.,0.,-400.),FVector(.0001));
}

int32 FPall11::Limit(const AZeroRunner& G)
{
 static constexpr int32 Most[]={12,22,36,52},Deeper[]={18,38,68,104};
 const int32 Q=FMath::Clamp(int32(G.Quality),0,3);
 return Deep(const_cast<AZeroRunner&>(G))?Deeper[Q]:Most[Q];
}
bool FPall11::Deep(AZeroRunner& G)
{
#if UE_BUILD_DEVELOPMENT
 static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ZeroOldSmoke13"));
 if(Old)return false;
#endif
 return G.Mat("Smoke13")!=nullptr;
}
FPall11::FPuff* FPall11::Room(AZeroRunner& G)
{
 const int32 Most=Limit(G);
 if(Puffs.Num()>=Most){
  // The oldest gives way, but in its own time. It thins out faster instead of vanishing.
  int32 Old=INDEX_NONE;
  float Worn=.3f;
  for(int32 J=0;J<Puffs.Num();++J){
   const float U=Puffs[J].Age/Puffs[J].Life;
   if(Puffs[J].Rush<2.f&&U>Worn){Worn=U;Old=J;}
  }
  if(Old!=INDEX_NONE)Puffs[Old].Rush=6.f;
  if(Puffs.Num()>=Most+6)return nullptr;
 }
 ++Released;
 auto& A=Puffs.AddDefaulted_GetRef();
 Peak=FMath::Max(Peak,Puffs.Num());
 A.Pick=Dice.FRandRange(.001f,.999f);
 return &A;
}

void FPall11::Emit(AZeroRunner& G,const FVector& P,const FVector& Out,float Size,int32 Count)
{
 if(P.ContainsNaN()||G.InShowcase())return;
 const bool Volume=Deep(G);
 for(int32 I=0;I<Count;++I){
  auto* Puff=Room(G);
  if(!Puff)return;
  auto& A=*Puff;
  const FVector Across=FVector::CrossProduct(FVector::UpVector,Out.GetSafeNormal2D());
  A.P=P+Across*Dice.FRandRange(-380.f,380.f)+Out*Dice.FRandRange(-120.f,160.f)+FVector(0.,0.,Dice.FRandRange(-90.f,150.f));
  A.P.Z=FMath::Max(A.P.Z,G.PavingZ(A.P)+Size*.22);
  A.V=Out*Dice.FRandRange(70.f,210.f)+Across*Dice.FRandRange(-90.f,90.f)+FVector(0.,0.,Dice.FRandRange(80.f,230.f));
  A.Life=Dice.FRandRange(25.f,38.f);
  A.Size=Size*Dice.FRandRange(.78f,1.24f);
  A.Lean=Dice.FRandRange(-.55f,.55f);
  A.Spin=Dice.FRandRange(-.022f,.022f);
  A.Dense=Volume?Dice.FRandRange(.34f,.56f):Dice.FRandRange(.50f,.80f);
  A.Climb=Dice.FRandRange(34.f,88.f);
  A.Flat=Dice.FRandRange(.62f,.95f);
  A.Tone=Dice.FRandRange(.25f,.62f);
 }
}
void FPall11::Jet(AZeroRunner& G,const FVector& P,const FVector& Out,double Wide,float Force,int32 Count)
{
 if(P.ContainsNaN()||G.InShowcase())return;
 const FVector N=Out.GetSafeNormal(1.e-4,FVector::ForwardVector);
 const FVector Across=FVector::CrossProduct(FVector::UpVector,N).GetSafeNormal(1.e-4,FVector::RightVector);
 for(int32 I=0;I<Count;++I){
  auto* Puff=Room(G);
  if(!Puff)return;
  auto& A=*Puff;
  const double U=Count>1?(I+Dice.FRand())/Count*2.-1.:Dice.FRandRange(-.6f,.6f);
  const double Small=Dice.FRandRange(.5f,1.35f);
  A.P=P+Across*(U*Wide*.5)+N*Dice.FRandRange(-60.f,110.f)+FVector(0.,0.,Dice.FRandRange(-120.f,120.f));
  A.V=N*Dice.FRandRange(130.f,720.f)*Force+Across*(U*Dice.FRandRange(60.f,320.f)*Force)+FVector(0.,0.,Dice.FRandRange(-160.f,120.f)*Force);
  A.Size=float(FMath::Clamp(.40*Wide,60.,400.)*Small*Dice.FRandRange(.75f,1.15f));
  A.Life=Dice.FRandRange(2.8f,5.6f)*FMath::Lerp(.7f,1.15f,FMath::Clamp(A.Size/380.f,0.f,1.f));
  A.Dense=Dice.FRandRange(.8f,1.15f);A.Grow=Dice.FRandRange(1.5f,2.5f);A.Drag=Dice.FRandRange(1.5f,2.6f);
  A.Climb=Dice.FRandRange(-30.f,55.f);A.Flat=Dice.FRandRange(.72f,1.05f);A.Tone=Dice.FRandRange(0.f,.35f);
  A.Quick=true;
 }
}
void FPall11::Ring(AZeroRunner& G,const FVector& Foot,double Reach,float Force,int32 Count)
{
 if(Foot.ContainsNaN()||G.InShowcase())return;
 const double Start=Dice.FRandRange(0.f,360.f);
 for(int32 I=0;I<Count;++I){
  auto* Puff=Room(G);
  if(!Puff)return;
  auto& A=*Puff;
  const FVector Way=FRotator(0.,Start+360.*(I+Dice.FRandRange(-.3f,.3f))/Count,0.).Vector();
  A.P=Foot+Way*Reach*Dice.FRandRange(.25f,.6f);
  A.V=Way*Dice.FRandRange(430.f,900.f)*Force;
  A.Size=float(FMath::Clamp(Reach*.74,90.,470.))*Dice.FRandRange(.55f,1.35f);
  A.Life=Dice.FRandRange(3.6f,7.f);
  A.Dense=Dice.FRandRange(.7f,1.05f);A.Grow=Dice.FRandRange(1.3f,2.2f);A.Drag=Dice.FRandRange(1.1f,1.9f);
  A.Climb=Dice.FRandRange(0.f,28.f);A.Flat=Dice.FRandRange(.42f,.66f);A.Tone=Dice.FRandRange(0.f,.28f);
  A.Quick=A.Low=true;
 }
}
void FPall11::Thud(AZeroRunner& G,const FVector& P,float Size,float Force)
{
 if(P.ContainsNaN()||G.InShowcase())return;
 auto* Puff=Room(G);
 if(!Puff)return;
 auto& A=*Puff;
 A.P=P;A.V=FVector(Dice.FRandRange(-120.f,120.f),Dice.FRandRange(-120.f,120.f),Dice.FRandRange(20.f,120.f))*Force;
 A.Size=Size*Dice.FRandRange(.75f,1.2f);A.Life=Dice.FRandRange(1.9f,3.8f);
 A.Dense=Dice.FRandRange(.6f,1.f);A.Grow=Dice.FRandRange(1.2f,2.f);A.Drag=2.4f;
 A.Climb=Dice.FRandRange(0.f,40.f);A.Flat=Dice.FRandRange(.5f,.8f);A.Tone=Dice.FRandRange(0.f,.3f);
 A.Quick=A.Low=true;
}

double FPall11::Radius(const FPuff& A)
{
 return .46*A.Size*(1.+A.Grow*(A.Quick?1.-FMath::Exp(-2.7*double(A.Age)):FMath::Sqrt(A.Age/A.Life)));
}
// What the smoke may cost. A puff that fills the picture is drawn for every pixel, and with the lens in the middle of a
// collapse there are dozens of them, one over the other: 150 ms were measured. So the near ones come first, whoever stands
// around the lens gets few looks, and what lies behind all that and would not be seen anyway fades away.
void FPall11::Ration(AZeroRunner& G,const FVector& Lens,float Steps,float D)
{
 static constexpr double Most[]={10.,18.,30.,48.};
 static constexpr int32 Round[]={2,2,3,4};
 const int32 Grade=FMath::Clamp(int32(G.Quality),0,3);
 int32 SX=0,SY=0;
 FVector Ahead=G.Look.Vector();
 double Half=.70;
 if(G.PC){
  G.PC->GetViewportSize(SX,SY);
  if(const auto* Eyes=G.PC->PlayerCameraManager.Get()){Ahead=Eyes->GetCameraRotation().Vector();Half=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(Eyes->GetFOVAngle()),20.,130.)*.5));}
 }
 // More pixels cost more, and the frame has the same time.
 const double Fits=Most[Grade]*FMath::Clamp(FMath::Sqrt(2560.*1440./FMath::Max(1.,double(SX)*SY)),.62,1.35);
 const double Corner=FMath::Atan(Half*1.15);
 struct FSight{double Cover;bool Inside;};
 TArray<FSight,TInlineAllocator<128>> Sights;
 Sights.SetNumUninitialized(Puffs.Num());
 double Asked=0.;
 int32 Around=0;
 for(int32 I=Puffs.Num()-1;I>=0;--I){ // From the nearest one outwards.
  auto& A=Puffs[I];
  const double R=Radius(A);
  const FVector To=A.P-Lens;
  const double Far=FMath::Max(1.,To.Size()),Along=To|Ahead;
  auto& Q=Sights[I];
  Q.Cover=0.;Q.Inside=Far<R*1.04;
  if(Q.Inside)Q.Cover=Along>-60.?1.:0.;
  else{
   const double Wide=R/FMath::Sqrt(Far*Far-R*R);
   if(FMath::Acos(FMath::Clamp(Along/Far,-1.,1.))<Corner+FMath::Atan(Wide))Q.Cover=FMath::Min(1.,PI*Wide*Wide/(4.*Half*Half*.5625));
  }
  // Far and small ones need fewer looks, and so does what hangs right before the eye.
  A.Looks=FMath::Max(4.f,float(Steps*FMath::Clamp(R/Far*3.2,.45,1.)));
  if(Far<R*1.7)A.Looks=FMath::Min(A.Looks,FMath::Max(4.f,Steps*.6f));
  if(Q.Inside&&Q.Cover>0.&&++Around>Round[Grade])Q.Cover=-1.;
  else Asked+=Q.Cover*A.Looks;
 }
 // First everybody gets fewer looks. The picture gathers them over several frames.
 const float Goal13=float(FMath::Clamp(Fits/FMath::Max(1.,Asked),.4,1.));
 Thrift+=(Goal13-Thrift)*(Goal13<Thrift?1.f:1.f-FMath::Exp(-2.f*D));
 double Used=0.;
 for(int32 I=Puffs.Num()-1;I>=0;--I){
  auto& A=Puffs[I];
  const auto& Q=Sights[I];
  A.Looks=FMath::Max(4.f,A.Looks*Thrift);
  const double Price=FMath::Abs(Q.Cover)*A.Looks;
  const bool Stays=Q.Cover>=0.&&(Q.Cover<.012||Used+Price<=Fits);
  if(A.Seen<0.f)A.Seen=Stays?1.f:0.f;
  else A.Seen+=((Stays?1.f:0.f)-A.Seen)*(1.f-FMath::Exp(-(Stays?3.f:9.f)*D));
  if(!Stays&&Used>Fits*1.15)A.Seen=0.f; // Nobody sees it behind so much, and it must not cost a frame.
  if(A.Seen>.015f)Used+=Price;
 }
 Cost=FMath::Max(Cost,Used);
#if UE_BUILD_DEVELOPMENT
 if(G.PerfTitle&&FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())>24.){
  int32 Shown=0;
  double Nearest=1.e9;
  for(const auto& A:Puffs){Shown+=A.Seen>.015f;Nearest=FMath::Min(Nearest,FVector::Dist(A.P,Lens)/Radius(A));}
  UE_LOG(LogTemp,Display,TEXT("Jerk13 gpu %.1f puffs %d shown %d around %d asked %.1f used %.1f thrift %.2f nearest %.2f lens %s eye %s step %.3f solver %.1f ms strain %.2f heavy %d light %d solid %d"),
   FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),Puffs.Num(),Shown,Around,Asked,Used,Thrift,Nearest,*Lens.ToCompactString(),*G.Eye.ToCompactString(),D,G.Warden13?G.Warden13->Ms:0.f,G.Warden13?G.Warden13->Strain():0.f,G.Masonry.Num(),G.Topples10?G.Topples10->Scatter.Active.Num():0,G.Topples10?G.Topples10->Scatter.Solid13:0);
 }
#endif
}
void FPall11::Tick(AZeroRunner& G,float D)
{
 const bool Warm=Warmed<4&&Deep(G);
 if(Puffs.IsEmpty()&&!Warm){
  if(auto* C=Cloud.Get();C&&C->IsVisible())C->SetVisibility(false);
  return;
 }
 const double Begin=FPlatformTime::Seconds();
 const bool Volume=Deep(G);
 const auto* Eyes=G.PC?G.PC->PlayerCameraManager.Get():nullptr;
 // Where the picture is really taken from. Eye is not kept by every camera of the game.
 const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:Eyes?Eyes->GetCameraLocation():G.Eye;
 for(int32 I=Puffs.Num()-1;I>=0;--I){
  auto& A=Puffs[I];
  A.Age+=D*A.Rush;
  if(A.Age>=A.Life){Puffs.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
  if(!A.Quick)Longest=FMath::Max(Longest,A.Age);
  const double U=A.Age/A.Life;
  // Hot at first, then it only drifts. The wind is stronger over the roofs than between them.
  const double High=FMath::SmoothStep(200.,1900.,A.P.Z);
  const FVector Wind=(G.Wind37*(.22+.38*High)).GetClampedToMaxSize(135.);
  const FVector Goal=Wind*(A.Quick?.6:1.)+FVector(0.,0.,A.Climb*(1.-.75*U));
  A.V+=(Goal-A.V)*(1.-FMath::Exp(-double(A.Drag)*D));
  A.P+=A.V*D;
  A.Lean+=A.Spin*D;
 }
 if(Puffs.IsEmpty()&&!Warm)return;
 auto* C=Cloud.Get();
 const int32 Slots=Limit(G)+6;
 if(!C||C->GetInstanceCount()<Slots){
  if(C)C->DestroyComponent();
  auto* Look=G.Mat(Volume?"Smoke13":"Pall11");
  if(!Look||!G.MeshFor("Plane"))return;
  C=NewObject<UInstancedStaticMeshComponent>(&G);
  C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(G.GetRootComponent());
  C->SetAbsolute(true,true,true);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);
  C->SetReceivesDecals(false);
  C->SetNumCustomDataFloats(Volume?Pall11::Own:4);
  C->SetStaticMesh(G.MeshFor("Plane"));
  C->SetMaterial(0,Look);
  C->RegisterComponent();
  TArray<FTransform> Hidden;
  Hidden.Init(Pall11::Away,Slots);
  C->AddInstances(Hidden,false,true,false);
  Cloud=C;
 }
 if(!C->IsVisible())C->SetVisibility(true);
 // Far ones first, so that a near one lies over them.
 Puffs.Sort([&](const FPuff& A,const FPuff& B){return FVector::DistSquared(A.P,Lens)>FVector::DistSquared(B.P,Lens);});
 TArray<FTransform> Draw;
 Draw.Reserve(Slots);
 static constexpr float Looks[]={5.f,7.f,10.f,14.f};
 const float Steps=Looks[FMath::Clamp(int32(G.Quality),0,3)];
 if(Volume)Ration(G,Lens,Steps,D);
 for(int32 I=0;I<Slots;++I){
  if(Warm&&I==Puffs.Num()){
   const FVector Q=Lens+G.Look.Vector()*170.;
   const float Own[]={0.f,.5f,.5f,1.f,float(Q.X),float(Q.Y),float(Q.Z),1.f,0.f,4.f,1.f,0.f};
   static_assert(UE_ARRAY_COUNT(Own)==Pall11::Own);
   Draw.Emplace(FRotationMatrix::MakeFromZ(-G.Look.Vector()).ToQuat(),Q,FVector(.006));
   C->SetCustomData(I,Own,false);
   ++Warmed;
   continue;
  }
  if(!Puffs.IsValidIndex(I)){Draw.Add(Pall11::Away);continue;}
  auto& A=Puffs[I];
  if(Volume&&A.Seen<.015f){Draw.Add(Pall11::Away);continue;}
  const double U=A.Age/A.Life;
  if(Volume){
   const double R=Radius(A);
   if(A.Low)A.P.Z=FMath::Max(A.P.Z,G.PavingZ(A.P)+R*A.Flat*.42);
   const double Away=FMath::Max(1.,FVector::Dist(A.P,Lens));
   const FVector Back=(Lens-A.P).GetSafeNormal(1.e-4,FVector::ForwardVector);
   FVector Right=FVector::CrossProduct(Back,FVector::UpVector).GetSafeNormal();
   if(Right.IsNearlyZero())Right=FVector::RightVector;
   // The outline of a ball seen from near by is wider than the ball.
   const double Wide=2.04*R/FMath::Sqrt(1.-FMath::Min(.84,FMath::Square(R/Away)));
   Draw.Emplace(FRotationMatrix::MakeFromXY(Right,FVector::CrossProduct(Back,Right)).ToQuat(),A.P,FVector(Wide,Wide,1.)*.01);
   const double In=A.Quick?FMath::SmoothStep(0.,.10,double(A.Age)):FMath::SmoothStep(0.,1.1,double(A.Age));
   // It never fills the lens: whoever stands in it sees the street through it.
   const double Level=A.Seen*A.Dense*In*(1.-FMath::SmoothStep(A.Quick?.38:.62,1.,U))*FMath::Lerp(.22,1.,FMath::SmoothStep(.55,1.7,Away/R));
   const float Own[]={float(Level),A.Pick,float(FMath::Pow(U,A.Quick?.9:1.15)),float(R),float(A.P.X),float(A.P.Y),float(A.P.Z),A.Flat,A.Tone,
     A.Looks,A.Quick?A.Age*2.2f:A.Age,A.Warm};
   static_assert(UE_ARRAY_COUNT(Own)==Pall11::Own);
   C->SetCustomData(I,Own,false);
   continue;
  }
  const double Away=FVector::Dist(A.P,Lens),Size=A.Size*(1.+1.55*FMath::Sqrt(U));
  const FVector Back=(Lens-A.P).GetSafeNormal();
  FVector Right=FVector::CrossProduct(Back,FVector::UpVector).GetSafeNormal();
  if(Right.IsNearlyZero())Right=FVector::RightVector;
  const FVector Below=FVector::CrossProduct(Back,Right);
  Draw.Emplace(FRotationMatrix::MakeFromXY(Right,Below).ToQuat(),A.P,FVector(Size,Size*.86,1.)*.01);
  // It opens within the first second, under the bursts, and never fills the lens.
  const double Level=A.Dense*FMath::SmoothStep(0.,.9,double(A.Age))*(1.-FMath::SmoothStep(.66,1.,U))*FMath::SmoothStep(.16,.62,Away/Size);
  const float Own[]={float(Level),A.Pick,A.Lean,float(FMath::Pow(U,1.15))};
  C->SetCustomData(I,Own,false);
 }
 C->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
 WorstMs=FMath::Max(WorstMs,(FPlatformTime::Seconds()-Begin)*1000.);
}

void FPall11::Clear()
{
 Puffs.Reset();
 if(auto* C=Cloud.Get())C->SetVisibility(false);
}
