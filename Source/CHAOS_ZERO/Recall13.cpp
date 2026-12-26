#include "Recall13.h"
#include "Zero.h"
#include "Algo/BinarySearch.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Recall13
{
constexpr float Ahead=.8f,After=.5f; // Real speed around a throw.
constexpr float Opening=2.6f,Closing=4.4f;
constexpr int32 MostSamples=7000;
double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
}

void FRecall13::Reset()
{
 if(On)return;
 Tape.Reset();Falls.Reset();Stops.Reset();Knots.Reset();
 Clock=Idle=0.f;Done=Buried=false;Play=Length=Real=0.f;DueAct=DueFall=Forced=Thrown=0;Set=false;
}
void FRecall13::Sample(AZeroRunner& G)
{
 if(On||Done||G.Versus8||G.Free||G.Crushed||G.Screen!=EScreen::Run||!G.Echo11||Tape.Times.Num()>=Recall13::MostSamples)return;
 // Close enough for a run seen from above, closer around a throw.
 const float Every=G.Charging||G.Release>.02f?.05f:.1f;
 if(Tape.Times.Num()&&Clock-Tape.Times.Last()<Every-.004f)return;
 G.Echo11->Write(G,0,Tape,Clock);
}
void FRecall13::Note(AZeroRunner& G,const FShot& A,float Late)
{
 if(On||Done||G.Versus8||G.Free||A.Side)return;
 auto& Act=Tape.Acts.AddDefaulted_GetRef();
 Act.At=Clock+Late;Act.Tool=A.Tool;Act.Power=A.Power;Act.P=A.P;Act.V=A.V;Act.Aim=A.AimPoint;Act.Attitude=A.Attitude;
}
void FRecall13::Fell(AZeroRunner& G,int32 Section)
{
 if(!On&&!Done&&!G.Versus8&&!G.Free&&G.Screen==EScreen::Run)Falls.Add({Clock,Section,0});
}
// The throws are thrown again for real, and a stone may bounce another way. The numbers on the screen are those of the round.
bool FRecall13::Spares(const AZeroRunner& G,int32 Section) const
{
 if(!On)return false;
 const auto Type=G.City[Section].Type;
 return (Type==EBlockType::Tower||Type==EBlockType::Span)&&!Falls.ContainsByPredicate([&](const FEcho11::FFall& F){return F.Section==Section;});
}
bool FRecall13::Wanted(const AZeroRunner& G) const
{
 return !Done&&!G.Crushed&&Ready(G);
}
bool FRecall13::Ready(const AZeroRunner& G) const
{
 if(On||G.Versus8||G.Free||G.Test||G.Demo||G.KeyTest||(G.Capture&&G.Reel42!=TEXT("Recall13"))||G.PerfTitle||G.ScaleProbe7)return false;
 if(!G.Echo11||!G.NovaBody6||Tape.Acts.IsEmpty()||Tape.Times.Num()<20)return false;
 return Falls.ContainsByPredicate([&](const FEcho11::FFall& F){
  return G.City.IsValidIndex(F.Section)&&(G.City[F.Section].Type==EBlockType::Tower||G.City[F.Section].Type==EBlockType::Span);});
}
void FRecall13::Begin(AZeroRunner& G)
{
 if(!Done)Buried=G.Crushed;
 const FTold Before13{G.Score,G.Towers,G.Spans,G.Fixtures,G.PropsBroken,G.Peak,G.MaxCombo,G.TotalShots,G.Ammo};
 if(!Done)Told=Before13; // Seen a second time the numbers are the same.
 On=Done=true;Holds=false;Play=Real=0.f;DueAct=DueFall=Forced=Thrown=0;Set=false;
 Tape.End=Tape.Times.Last();
 G.Cue42("Echo_Rewind","time_back",{},.8f,4);
 G.Start(G.Seed); // The same street, the same numbers.
 G.Ammo=0;G.Clean=true;G.Charging=false;
 G.GetCharacterMovement()->DisableMovement();
 Walked.Reset();
 G.Echo11->Build(G);
 G.Echo11->Conceal(G);
 if(G.PC)G.PC->HiddenActors.Remove(&G); // Smoke and fire belong to the pawn.
 Plan(G);
 if(G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 UE_LOG(LogTemp,Display,TEXT("Recall13 begins: round %.1f s, %d throws, %d falls, %d samples, shown in %.1f s"),Clock,Tape.Acts.Num(),Falls.Num(),Tape.Times.Num(),Length);
}
void FRecall13::Stop(AZeroRunner& G)
{
 if(!On)return;
 On=false;
 if(G.Echo11){
  G.Echo11->Hide(0);
  if(auto* C=G.Echo11->Trail.Get()){C->ClearInstances();C->SetVisibility(false);}
 }
 // The drone stays up there while the results are read. A new round puts everything back.
 Holds=true;
 for(auto& A:G.Shots)if(A.Model.IsValid())A.Model->Destroy();
 G.Shots.Reset();
 G.Score=Told.Score;G.Towers=Told.Towers;G.Spans=Told.Spans;G.Fixtures=Told.Fixtures;G.PropsBroken=Told.Props;
 G.Peak=Told.Peak;G.MaxCombo=Told.MaxCombo;G.TotalShots=Told.TotalShots;G.Ammo=Told.Ammo;G.Clean=false;
 UE_LOG(LogTemp,Display,TEXT("Recall13 ends at %.1f of %.1f s, thrown %d of %d, brought down by the tape %d"),Play,Length,Thrown,Tape.Acts.Num(),Forced);
 G.Enter(EScreen::Results);
 if(G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
float FRecall13::At(float P) const
{
 if(Knots.IsEmpty())return 0.f;
 for(int32 I=1;I<Knots.Num();++I)if(P<Knots[I].Play){
  const auto& A=Knots[I-1];const auto& B=Knots[I];
  return FMath::Lerp(A.Tape,B.Tape,FMath::Clamp((P-A.Play)/FMath::Max(1.e-3f,B.Play-A.Play),0.f,1.f));
 }
 return Knots.Last().Tape;
}
int32 FRecall13::Now() const
{
 int32 Best=0;
 for(int32 I=1;I<Stops.Num()&&Stops[I].Play-1.7f<=Play;++I)if(!Stops[I].Stay)Best=I;
 return Best;
}
FVector FRecall13::Ran(float T) const
{
 if(Tape.Roots.IsEmpty())return FVector::ZeroVector;
 const int32 I=FMath::Clamp(int32(Algo::LowerBound(Tape.Times,T)),0,Tape.Roots.Num()-1);
 return FVector(Tape.Roots[I].GetTranslation());
}
double FRecall13::Roof(const AZeroRunner& G,const FVector& P,double Edge) const
{
 double Top=0.;
 for(const auto& B:G.City)if(B.Type==EBlockType::Tower&&!B.Down){
  const FVector L=B.R.UnrotateVector(P-B.P);
  if(FMath::Abs(L.X)<476.+Edge&&L.Y>-Edge&&L.Y<1131.+Edge)Top=FMath::Max(Top,double(B.H)+90.);
 }
 return Top;
}

// ---------------------------------------------------------------- the plan of the flight
void FRecall13::Choose(AZeroRunner& G,FStop& S,double Before) const
{
 // Many places in the air are asked what they would see: the front of the house, the street it falls on, the runner.
 const UWorld* World=G.GetWorld();
 FCollisionQueryParams Skip(NAME_None,false,&G);
 // What is down by then does not stand in the way.
 for(const auto& F:Falls)if(F.At<S.Tape-1.f&&G.City.IsValidIndex(F.Section))for(const auto& C:G.City[F.Section].Solid)if(C.IsValid())Skip.AddIgnoredComponent(C.Get());
 struct FMark{FVector P;double Worth;};
 TArray<FMark,TInlineAllocator<12>> Marks;
 const FVector Side=FVector::CrossProduct(FVector::UpVector,S.Out);
 if(S.Section!=INDEX_NONE){
  const auto& B=G.City[S.Section];
  const double Tall=S.Big?FMath::Min(double(B.H),3600.):0.;
  for(double X:{-300.,300.}){
   Marks.Add({S.Foot+Side*X-S.Out*190.+FVector(0.,0.,150.),.09});
   Marks.Add({S.Foot+Side*X+S.Out*240.+FVector(0.,0.,40.),.11});
   if(S.Big){
    Marks.Add({S.Foot+Side*X-S.Out*190.+FVector(0.,0.,.30*Tall),.10});
    Marks.Add({S.Foot+Side*X-S.Out*190.+FVector(0.,0.,.58*Tall),.07});
   }
  }
 }else Marks.Add({S.Foot+FVector(0.,0.,120.),.30});
 Marks.Add({S.Runner+FVector(0.,0.,100.),.16});
 Marks.Add({Ran(S.Tape+1.6f)+FVector(0.,0.,60.),.10});
 const auto Sees=[&](const FVector& P){
  double Sum=0.,All=0.;
  for(const auto& M:Marks){
   All+=M.Worth;
   FHitResult Hit;
   if(!World->LineTraceSingleByChannel(Hit,P,M.P,ECC_Visibility,Skip)||FVector::DistSquared(Hit.ImpactPoint,M.P)<150.*150.)Sum+=M.Worth;
  }
  return Sum/FMath::Max(.01,All);
 };
 // How much of the picture is roof or wall right in front of the lens?
 const auto Open=[&](const FVector& P,const FVector& To){
  const FRotationMatrix Turn13((To-P).Rotation());
  const double Way=FVector::Dist(P,To);
  double Sum=0.;
  for(int32 X=-2;X<=2;++X)for(int32 Y=-1;Y<=1;++Y){
   const FVector Ray=Turn13.TransformVector(FVector(1.,X*.31,Y*.27)).GetSafeNormal();
   FHitResult Hit;
   Sum+=World->LineTraceSingleByChannel(Hit,P,P+Ray*Way,ECC_Visibility,Skip)?FMath::Clamp(Hit.Distance/(.72*Way),0.,1.):1.;
  }
  return Sum/15.;
 };
 struct FTry{double Az,Far,High,Merit;};
 TArray<FTry> Tries;
 for(int32 K=0;K<24;++K)for(const double Far:{1300.,2000.,2800.,3600.})for(const double High:{1700.,2400.,3200.,4200.}){
  const double Az=15.*K;
  const FVector P=S.Foot*FVector(1.,1.,0.)+FRotator(0.,Az,0.).Vector()*Far+FVector(0.,0.,High);
  if(FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>4850.||Roof(G,P,260.)>High-240.)continue;
  if(World->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(150.f),Skip))continue;
  const double Steep=FMath::RadiansToDegrees(FMath::Atan2(High,Far)),Way=FMath::Sqrt(Far*Far+High*High);
  double Merit=Sees(P);
  Merit-=.0075*FMath::Abs(Steep-44.);
  Merit-=.00016*FMath::Abs(Way-(S.Big?3700.:2900.));
  Merit-=.0009*FMath::Abs(FRotator::NormalizeAxis(Az-Before)); // No somersaults from one to the next.
  Tries.Add({Az,Far,High,Merit});
 }
 Tries.Sort([](const FTry& A,const FTry& B){return A.Merit>B.Merit;});
 double Best=-1.e9;
 const FStop Bare=S;
 for(int32 I=0;I<FMath::Min(14,Tries.Num());++I){
  FStop A=Bare;
  A.Az=Tries[I].Az;A.Far=Tries[I].Far;A.High=Tries[I].High;
  for(double Drift:{-7.,7.}){
   A.Drift=Drift/FMath::Max(3.,double(A.Need));
   double Later=0.;
   for(float U:{.35f,1.f})Later+=.5*Sees(Place(A,A.Play+U*A.Need));
   const FVector P=Place(A,A.Play+.4f*A.Need);
   const double Merit=.45*Tries[I].Merit+.55*Later+.75*Open(P,A.At);
   if(Merit>Best){Best=Merit;S=A;S.Merit=Merit;}
  }
 }
}
void FRecall13::Plan(AZeroRunner& G)
{
 using namespace Recall13;
 Stops.Reset();Knots.Reset();
 TArray<bool> Taken;
 Taken.Init(false,Falls.Num());
 for(const auto& Act:Tape.Acts){
  auto& S=Stops.AddDefaulted_GetRef();
  S.Tape=Act.At;
  S.At=Act.Aim;S.At.Z=FMath::Clamp(S.At.Z,60.,900.);
  if(FVector::Dist2D(S.At,Act.P)>4200.)S.At=Act.P+(S.At-Act.P).GetSafeNormal2D()*2200.+FVector(0.,0.,200.);
  S.Runner=Act.P*FVector(1.,1.,0.);
  int32 Hit=INDEX_NONE;
  for(int32 I=0;I<Falls.Num()&&Hit==INDEX_NONE;++I){
   const auto& F=Falls[I];
   if(Taken[I]||F.At<Act.At-.05f||F.At>Act.At+3.6f||!G.City.IsValidIndex(F.Section))continue;
   const auto Type=G.City[F.Section].Type;
   if(Type==EBlockType::Tower||Type==EBlockType::Span)Hit=I;
  }
  if(Hit!=INDEX_NONE){
   const float When=Falls[Hit].At;
   for(int32 I=Hit;I<Falls.Num()&&Falls[I].At<When+1.f;++I)Taken[I]=true;
   const auto& B=G.City[Falls[Hit].Section];
   S.Section=Falls[Hit].Section;S.Big=B.Type==EBlockType::Tower;
   S.Out=B.R.RotateVector(FVector(0.,-1.,0.));
   S.Foot=S.Big?B.P+S.Out*330.:B.P*FVector(1.,1.,0.);
   S.At=S.Big?S.Foot+FVector(0.,0.,FMath::Min(760.,B.H*.24)):B.P*FVector(1.,1.,.7);
  }else S.Foot=S.At*FVector(1.,1.,0.);
  S.Need=S.Big?5.6f:S.Section!=INDEX_NONE?3.2f:1.1f;
 }
 // A long round is not shown at length: the falls keep their time as far as it goes.
 float Sum=0.f;
 for(int32 I=0;I<Stops.Num();++I){
  const float Gap=I+1<Stops.Num()?Stops[I+1].Tape-Stops[I].Tape:Stops[I].Need;
  Sum+=FMath::Min(Gap,Ahead+After+Stops[I].Need);
 }
 const float Share=FMath::Clamp(46.f/FMath::Max(1.f,Sum),.52f,1.f);
 for(auto& S:Stops)S.Need*=Share;
 const double Began13=FPlatformTime::Seconds();
 const float First=FMath::Max(0.f,Stops[0].Tape-Ahead);
 Knots.Add({0.f,FMath::Max(0.f,First-Opening*1.6f)});
 float P=Opening;
 Knots.Add({P,First});
 for(int32 I=0;I<Stops.Num();++I){
  auto& S=Stops[I];
  S.Play=P+(S.Tape-Knots.Last().Tape);
  const float End=S.Tape+After;
  P=S.Play+After;
  Knots.Add({P,End});
  if(I+1<Stops.Num()){
   const float Next=FMath::Max(End+.02f,Stops[I+1].Tape-Ahead),Gap=Next-End;
   P+=Gap<=S.Need?Gap:S.Need+FMath::Min(1.4f,(Gap-S.Need)*.12f);
   Knots.Add({P,Next});
  }else{
   P+=S.Need+1.4f;
   Knots.Add({P,End+S.Need+1.4f});
  }
 }
 Length=P+Closing;
 FBox All(ForceInit);
 for(const auto& S:Stops){All+=S.At;All+=S.Runner;}
 Middle=All.GetCenter()*FVector(1.,1.,0.);
 double Before=200.;
 int32 Had=INDEX_NONE;
 for(int32 I=0;I<Stops.Num();++I){
  auto& S=Stops[I];
  // A miss is seen from where the lens is. So is a house that goes a moment after another one near by.
  S.Stay=Had!=INDEX_NONE&&(S.Section==INDEX_NONE||(S.Play-Stops[Had].Play<2.8f&&FVector::Dist2D(S.At,Stops[Had].At)<2600.));
  if(S.Stay)continue;
  Choose(G,S,Before);
  Before=S.Az;
  if(Had!=INDEX_NONE){
   // Over the roofs between the two places, never through a house.
   const auto& Last=Stops[Had];
   const FVector A=Place(Last,S.Play),B=Place(S,S.Play);
   for(int32 K=1;K<16;++K){
    const double U=K/16.,Shape=1.-FMath::Pow(2.*U-1.,4.);
    const FVector Over=FMath::Lerp(A,B,U);
    if(const double Top=Roof(G,Over,320.);Top>0.)S.Lift=FMath::Max(S.Lift,(Top+420.-Over.Z)/FMath::Max(.3,Shape));
   }
   S.Lift=FMath::Clamp(S.Lift,.12*FVector::Dist2D(A,B),4200.);
  }
  UE_LOG(LogTemp,Display,TEXT("Recall13 throw %d tape %.1f play %.1f section %d big %d az %.0f far %.0f high %.0f merit %.2f lift %.0f"),I,S.Tape,S.Play,S.Section,int32(S.Big),S.Az,S.Far,S.High,S.Merit,S.Lift);
  Had=I;
 }
 Rise(G);
 UE_LOG(LogTemp,Display,TEXT("Recall13 planned in %.0f ms"),(FPlatformTime::Seconds()-Began13)*1000.);
}
void FRecall13::Rise(AZeroRunner& G)
{
 // The place from which most of the rubble and of the way of the runner is seen, with everything down that fell.
 const UWorld* World=G.GetWorld();
 FCollisionQueryParams Skip(NAME_None,false,&G);
 for(const auto& F:Falls)if(G.City.IsValidIndex(F.Section))for(const auto& C:G.City[F.Section].Solid)if(C.IsValid())Skip.AddIgnoredComponent(C.Get());
 TArray<FVector> Marks;
 for(const auto& S:Stops)if(S.Section!=INDEX_NONE)for(int32 K=0;K<3;++K)Marks.Add(S.Foot+S.Out*(500.*K-300.)+FVector(0.,0.,120.));
 for(int32 K=0;K<=14;++K)Marks.Add(Ran(Tape.End*K/14.f));
 double Best=-1.e9;
 for(int32 K=0;K<24;++K)for(const double Far:{500.,1300.,2200.,3100.})for(const double High:{3800.,4800.,5900.}){
  const FVector Off=FRotator(0.,15.*K,0.).Vector()*Far+FVector(0.,0.,High),P=Middle+Off;
  if(FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>4850.||Roof(G,P,200.)>High-240.)continue;
  double Seen=0.;
  for(const FVector& M:Marks){
   FHitResult Hit;
   Seen+=!World->LineTraceSingleByChannel(Hit,P,M,ECC_Visibility,Skip)||FVector::DistSquared(Hit.ImpactPoint,M)<200.*200.;
  }
  const FRotationMatrix Turn13((Middle-P).Rotation());
  const double Reach=FVector::Dist(P,Middle);
  double Open=0.;
  for(int32 X=-2;X<=2;++X)for(int32 Y=-1;Y<=1;++Y){
   FHitResult Hit;
   const FVector Ray=Turn13.TransformVector(FVector(1.,X*.31,Y*.18)).GetSafeNormal();
   Open+=World->LineTraceSingleByChannel(Hit,P,P+Ray*Reach,ECC_Visibility,Skip)?FMath::Clamp(Hit.Distance/(.72*Reach),0.,1.):1.;
  }
  const double Merit=Seen/FMath::Max(1,Marks.Num())+.9*Open/15.+.00003*High;
  if(Merit>Best){Best=Merit;Crown=Off;}
 }
 UE_LOG(LogTemp,Display,TEXT("Recall13 last look %s merit %.2f"),*Crown.ToCompactString(),Best);
}
FVector FRecall13::Place(const FStop& S,float P) const
{
 // It hangs beside the fall, drifts round it and comes a little closer.
 const double T=double(P-S.Play),U=Recall13::Ease(-1.5,double(S.Need)+1.,T);
 return S.Foot*FVector(1.,1.,0.)+FRotator(0.,S.Az+S.Drift*FMath::Clamp(T,-2.,double(S.Need)+3.),0.).Vector()*S.Far*FMath::Lerp(1.06,.88,U)+FVector(0.,0.,S.High*FMath::Lerp(1.05,.90,U));
}
bool FRecall13::View(AZeroRunner& G,FMinimalViewInfo& V)
{
 using namespace Recall13;
 if(!On&&!(Holds&&G.Screen==EScreen::Results))return false;
 if(Stops.IsEmpty())return false;
 if(!On){Play=Length;Real+=FMath::Clamp(G.GetWorld()->GetDeltaSeconds(),0.f,.1f);}
 const int32 I=Now();
 const auto& S=Stops[I];
 const double Hover=On?0.:Real-Length; // It goes on round the ruins, very slowly.
 // The runner pulls the look a little, as far as they are near.
 const auto Watch=[&](const FStop& A){
  const FVector Man=Ran(FMath::Min(At(Play),Tape.End));
  const double Near=1.-Ease(900.,2600.,FVector::Dist2D(Man,A.Foot));
  return A.At+(Man-A.At)*FVector(.24,.24,.10)*Near;
 };
 // The flight begins high over the open street before the first house, so that no roof slides through the picture.
 const auto& First13=Stops[0];
 const FVector High=First13.Foot*FVector(1.,1.,0.)+FRotator(0.,First13.Az-16.+3.*Play,0.).Vector()*First13.Far*1.05+FVector(0.,0.,FMath::Max(5200.,First13.High+2300.));
 const float Rest=Length-Closing;
 FVector P=Place(S,Play),To=Watch(S);
 double Quick=2.8;
 if(I==0&&Play<S.Play-.1f){
  // Down from over the roofs to the first throw.
  const double U=Ease(.3,double(S.Play)-.1,Play);
  P=FMath::Lerp(High,P,U);To=FMath::Lerp(To*FVector(1.,1.,0.),To,U);
  Quick=6.;
 }else if(I>0){
  // Up and over from the last one.
  int32 From=I-1;
  while(From>0&&Stops[From].Stay)--From;
  const auto& Last=Stops[From];
  const double Begin=double(S.Play)-1.7,Go=FMath::Clamp(.0006*FVector::Dist2D(Last.Foot,S.Foot),1.7,2.6),U=Ease(Begin,Begin+Go,Play);
  P=FMath::Lerp(Place(Last,Play),P,U)+FVector(0.,0.,S.Lift*(1.-FMath::Pow(2.*U-1.,4.)));
  To=FMath::Lerp(Watch(Last),To,U);
  Quick=FMath::Lerp(2.8,6.,FMath::Min(1.,4.*U*(1.-U)));
 }
 if(Play>Rest){
  // Away again, straight up, until the whole field of rubble and the whole way of the runner are in the picture.
  const double U=Ease(double(Rest),double(Length)-.2,Play);
  P=FMath::Lerp(P,Middle+FRotator(0.,9.*U-9.+1.2*FMath::Min(20.,FMath::Max(0.,Hover)),0.).RotateVector(Crown),U);
  To=FMath::Lerp(To,Middle+FVector(0.,0.,100.),U);
 }
 if(const double Top=Roof(G,P,200.);Top>P.Z-200.)P.Z=Top+200.; // Never through a house.
 const float D=FMath::Clamp(G.GetWorld()->GetDeltaSeconds(),0.f,.1f);
 if(!Set){Lens=P;Look13=To;Set=true;}
 else{
  Lens+=(P-Lens)*(1.-FMath::Exp(-Quick*D));
  Look13+=(To-Look13)*(1.-FMath::Exp(-3.4*D));
 }
 // The air is never quite still up there.
 const double T=Real;
 const FVector Sway(9.*FMath::Sin(T*.83),8.*FMath::Sin(T*.71+1.3),6.*FMath::Sin(T*1.07+.4));
 V.Location=Lens+Sway;
 V.Rotation=(Look13-V.Location).Rotation();
 V.Rotation.Roll=1.1*FMath::Sin(T*.47);
 V.FOV=68.f;
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.PerspectiveNearClipPlane=20.f;
 V.PostProcessSettings.bOverride_MotionBlurAmount=true;
 V.PostProcessSettings.MotionBlurAmount=.18f;
 // The street is lit for eyes that stand in it. From up here it needs more.
 V.PostProcessSettings.bOverride_AutoExposureBias=true;
 V.PostProcessSettings.AutoExposureBias=1.15f;
 G.Eye=V.Location;
 return true;
}

// ---------------------------------------------------------------- frame by frame
void FRecall13::Trail(AZeroRunner& G,float T)
{
 auto* C=G.Echo11?G.Echo11->Trail.Get():nullptr;
 if(!C)return;
 C->SetVisibility(true);
 C->ClearInstances();
 const int32 N=Tape.Roots.Num();
 if(N<4)return;
 const int32 Head=FMath::Clamp(int32(Algo::LowerBound(Tape.Times,T)),1,N-1);
 // In the end the whole way of the round lies on the street.
 const float Whole=FMath::SmoothStep(Length-Recall13::Closing,Length-Recall13::Closing+1.8f,Play);
 const int32 Tail=FMath::Max(0,int32(Algo::LowerBound(Tape.Times,FMath::Lerp(T-12.f,0.f,Whole)))-1);
 const int32 Pieces=FMath::RoundToInt32(FMath::Lerp(72.f,220.f,Whole));
 if(Whole>0.f&&Walked.Num()!=N){
  // Laid over whatever covers the street by now.
  Walked.SetNumUninitialized(N);
  double Was=0.;
  for(int32 I=0;I<N;++I){
   FVector P(Tape.Roots[I].GetTranslation());
   FHitResult Hit;
   P.Z=G.PavingZ(P)+14.;
   if(G.GetWorld()->LineTraceSingleByChannel(Hit,FVector(P.X,P.Y,860.),P,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&G))&&!Hit.bStartPenetrating)P.Z=FMath::Max(P.Z,Hit.ImpactPoint.Z+24.);
   // A ribbon, not a saw.
   P.Z=Was=I?FMath::Max(P.Z,Was-34.):P.Z;
   Walked[I]=P;
  }
  for(int32 I=N-2;I>=0;--I)Walked[I].Z=FMath::Max(Walked[I].Z,Walked[I+1].Z-34.);
 }
 const auto Point=[&](double X){
  const double K=FMath::Lerp(double(Head),double(Tail),X);
  const int32 I=FMath::Clamp(int32(K),0,N-2);
  FVector P=FMath::Lerp(FVector(Tape.Roots[I].GetTranslation()),FVector(Tape.Roots[I+1].GetTranslation()),K-I);
  if(Whole>0.f&&Walked.Num()==N)return FMath::Lerp(Walked[I],Walked[I+1],K-I);
  P.Z=G.PavingZ(P)+14.;
  return P;
 };
 for(int32 I=0;I<Pieces;++I){
  const double X=double(I)/Pieces;
  const FVector A=Point(X),B=Point(double(I+1)/Pieces),Along=B-A;
  if(Along.SizeSquared()<9.)continue;
  // Flat on the street: seen from above it is the way that was run.
  const int32 Id=C->AddInstance(FTransform(FRotationMatrix::MakeFromYZ(Along,FVector::UpVector).ToQuat(),(A+B)*.5,FVector(1.15*(1.-.45*X*(1.-Whole)),Along.Size()*.0135,1.)),true);
  const float Level=float(FMath::Lerp(FMath::Pow(1.-X,1.4)*1.7,1.3,double(Whole)));
  C->SetCustomDataValue(Id,0,Level,false);
  C->SetCustomDataValue(Id,1,1.f,false);
  C->SetCustomDataValue(Id,2,.40f,false);
  C->SetCustomDataValue(Id,3,.09f,false);
 }
 // A pool of light under the runner, so that the eye finds them from up there.
 const FVector Man=Ran(T);
 const FVector Under(Man.X,Man.Y,(Whole>0.f&&Walked.Num()==N?Walked[Head].Z:G.PavingZ(Man)+16.)+3.);
 const double Pulse=1.+.10*FMath::Sin(Real*5.);
 for(double Turn13:{0.,60.,120.}){
  const int32 Id=C->AddInstance(FTransform(FRotator(0.,Turn13+Real*20.,0.),Under,FVector(2.7*Pulse,2.7*Pulse,1.)),true);
  const float Pool[]={.30f,1.f,.46f,.12f};
  C->SetCustomData(Id,Pool,false);
 }
 C->MarkRenderStateDirty();
}
void FRecall13::Tick(AZeroRunner& G,float D)
{
 if(!Bound&&G.NovaBody6){
  Bound=true;
  G.NovaBody6->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(&G,[this,&G]{Sample(G);}));
 }
 if(!On){
  if(!G.Versus8&&!G.Free&&G.Screen==EScreen::Run&&!G.Crushed)Clock+=D;
  return;
 }
 if(G.Versus8){On=false;return;}
 if(G.Screen!=EScreen::Run)return;
 const float Was=At(Play);
 Play+=D;Real+=D;
 const float T=At(Play);
 G.Echo11->Show(G,0,Tape,FMath::Min(T,Tape.End),FMath::SmoothStep(0.f,.5f,Play)*(1.f-FMath::SmoothStep(Length-1.f,Length-.2f,Play)),0.f);
 Trail(G,FMath::Min(T,Tape.End));
 while(DueAct<Tape.Acts.Num()&&Tape.Acts[DueAct].At<=T){
  const auto& Act=Tape.Acts[DueAct++];
  const auto* Like=G.Echo11->Thing(G,0,Act.Tool==1?4:Act.Tool==2?5:Act.Tool);
  if(!Like)continue;
  auto* Copy=G.GetWorld()->SpawnActor<AStaticMeshActor>(Act.P,Act.Attitude);
  auto* M=Copy->GetStaticMeshComponent();
  M->SetMobility(EComponentMobility::Movable);
  M->SetCollisionProfileName(TEXT("NoCollision"));
  M->SetGenerateOverlapEvents(false);
  M->SetStaticMesh(Like->GetStaticMesh());
  // From forty metres a stone is a grain of sand. It glows, and it is a little larger.
  M->SetWorldScale3D(Like->GetComponentScale()*(Act.Tool==0?3.2:2.4));
  auto* Ink=UMaterialInstanceDynamic::Create(G.Mat("Ghost11"),Copy);
  Ink->SetVectorParameterValue("Tint",FLinearColor(1.f,.40f,.09f,1.f)*2.2f);
  for(int32 I=0;I<M->GetNumMaterials();++I)M->SetMaterial(I,Ink);
  auto& A=G.Shots.AddDefaulted_GetRef();
  A.Side=2;A.Tool=Act.Tool;A.Power=Act.Power;A.P=Act.P;A.V=Act.V;A.AimPoint=Act.Aim;A.Attitude=Act.Attitude;
  A.Windup=0.f;A.Model=Copy;
  ++Thrown;
 }
 // What came down then comes down now, even if a throw met something else this time.
 while(DueFall<Falls.Num()&&Falls[DueFall].At+.45f<=T){
  const auto& F=Falls[DueFall++];
  if(!G.City.IsValidIndex(F.Section)||G.City[F.Section].Down||G.City[F.Section].Delay>=0.f)continue;
  const auto Type=G.City[F.Section].Type;
  ++Forced;
  G.QueueSection(F.Section,Type==EBlockType::Tower?2.f:.12f);
 }
 if(Play>=Length||(G.PC&&!G.Capture&&Real>.6f&&G.PC->WasInputKeyJustPressed(EKeys::AnyKey)))Stop(G);
 (void)Was;
}
