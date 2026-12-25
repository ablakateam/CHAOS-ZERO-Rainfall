// AXIOM's decisions. Everything here reads the same city records as the
// rules do. It never sees the player's input, charge level or next target.
#include "Rival8.h"
#include "Duel8.h"
#include "Echo11.h"
#include "Zero.h"
#include "Topple10.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace RivalMind8
{
constexpr float Lower[]={510.f,1460.f,810.f,960.f},Span[]={1720.f,3270.f,2760.f,1900.f};
constexpr float Fill[]={1.f,1.22f,.63f,1.f};
// Local footprint of a falling front: street side is -Y.
const FVector2D SpillLow(-590.,-1210.),SpillHigh(590.,1130.);
constexpr double TipReach=520.; // A corner front also covers part of the crossing.

// The two avenues. Building lines start at 880, kerbs near 490.
double OffStreet(const FVector& P)
{
 const double A=FMath::Max(FMath::Abs(P.Y)-690.,FMath::Abs(P.X)-4780.);
 const double B=FMath::Max(FMath::Abs(P.X)-690.,FMath::Abs(P.Y)-4780.);
 return FMath::Max(0.,FMath::Min(A,B));
}
double Outside(double V,double A,double B) {return FMath::Max3(A-V,V-B,0.);}
float Tuned10(const TCHAR* Name,float V)
{
#if !UE_BUILD_SHIPPING
 FParse::Value(FCommandLine::Get(),Name,V);
#endif
 return V;
}
// Seconds between the blow and the moment a building visibly tips. Balance duels set the value.
float Doubt10()
{
 static const float Seconds=Tuned10(TEXT("ZeroDoubt10="),1.1f);
 return Seconds;
}
// A whole building coming down overhead pins anyone for a moment. He looks up first and runs then.
float Awe10()
{
 static const float Share=Tuned10(TEXT("ZeroAwe10="),1.f);
 return Share;
}
}

void AZeroRival::Observe(float Dt)
{
 Clock+=Dt;
 const FVector Player=Game->GetActorLocation();
 if(Dt>1.e-4f){
  const FVector Rate=(Player-PlayerWas)/Dt;
  PlayerSpeed=FMath::VInterpTo(PlayerSpeed,Rate.GetClampedToMaxSize(760.)*FVector(1.,1.,0.),Dt,5.f);
 }
 PlayerWas=Player;
 // A lesson closes 1.15 s after AXIOM's own strike threatened the player.
 for(int32 I=Open.Num()-1;I>=0;--I){
  auto& L=Open[I];
  L.Age+=Dt;
  if(L.Age<1.15f)continue;
  const double Moved=(Player-L.From).Dot(L.Side);
  if(FMath::Abs(Moved)>95.){
   const float Rate=FTemper8::Get(Level).Learn;
   LeanSide=FMath::Lerp(LeanSide,Moved>0.?1.f:-1.f,Rate);
   LeanFar=FMath::Lerp(LeanFar,float(FMath::Clamp(FMath::Abs(Moved)/420.,0.,1.)),Rate);
   ++Lessons;
  }
  Open.RemoveAtSwap(I);
 }
}

// R11, ECHO. Will this front come down again in this turn, and does he remember it? What he did himself he knows.
// What the player did he remembers if it came down close to him, and not every time. Only the last turn is repeated.
static bool Recalls11(const AZeroRunner& G,int32 Level,int32 Section,float* When=nullptr)
{
 const auto* E=G.Echo11.Get();
 if(!E||!E->On||Level<=0||!G.City.IsValidIndex(Section))return false;
 for(const auto& Old:E->Before){
  if(Old.Section!=Section||(Old.Cause!=0&&Old.Cause!=1))continue;
  if(When)*When=Old.At;
  if(Old.Cause==1)return true;
  const auto& Tape=E->Past[1];
  if(Tape.Roots.IsEmpty())return false;
  const FVector Stood(Tape.Roots[FMath::Clamp(int32(Old.At/FEcho11::Every),0,Tape.Roots.Num()-1)].GetLocation());
  if(FVector::DistSquared2D(Stood,G.City[Section].P)>FMath::Square(2600.))return false;
  const uint32 Lot=HashCombineFast(GetTypeHash(G.Seed),GetTypeHash(E->Turn*1000+Section))%100;
  return Lot<(Level>1?95u:70u);
 }
 return false;
}

// Refresh the danger map ten times a second, after a human reaction delay.
void AZeroRival::Survey()
{
 using namespace RivalMind8;
 const FTemper8 T=FTemper8::Now(Level,Game->Duel8?Game->Duel8->Wins[1]-Game->Duel8->Wins[0]:0);
 Hazards.Reset();
 const FVector Me=Centre();
 for(int32 I=0;I<Game->City.Num();++I){
  const auto& B=Game->City[I];
  if(!Game->Threat10(I)||B.Type==EBlockType::Cable){Noticed.Remove(I);continue;}
  float* Since=Noticed.Find(I);
  if(!Since){
   // Its own strike is expected. The player's needs to be seen or heard.
   // A struck front cracks and groans before it goes. That it is coming down shows when it leans.
   const float Lag=B.Cause8==1||B.Cause8==4?.04f:B.Cause8==3&&Recalls11(*Game,Level,I)?.12f:T.React*Dice.FRandRange(.75f,1.35f)+(B.Type==EBlockType::Tower?Doubt10():0.f);
   Since=&Noticed.Add(I,Clock+Lag);
   if(B.Cause8==1&&B.Type==EBlockType::Tower&&!Game->Crushed){
    const FVector Line=(Game->GetActorLocation()-Me).GetSafeNormal2D();
    auto& L=Open.AddDefaulted_GetRef();
    L.From=Game->GetActorLocation();
    L.Side=FVector::CrossProduct(FVector::UpVector,-Line); // The player's right.
   }
  }
  if(Clock<*Since||FVector::DistSquared2D(B.P,Me)>FMath::Square(3600.))continue;
  auto& H=Hazards.AddDefaulted_GetRef();
  H.P=B.P;
  H.R=B.R.Quaternion();
  if(B.Type==EBlockType::Tower){
   H.Low=SpillLow;H.High=SpillHigh;H.Weight=1.35;
   if(Game->Topples10&&Game->Topples10->Backward(I)){H.Low.Y=-350.;H.High.Y=2330.;}
   double Tip=B.R.UnrotateVector(Game->Lean8(I)).X;
   if(const double Over=Game->Topples10?Game->Topples10->Sideways(I):0.;FMath::Abs(Over)>.4)Tip=Over*1.4;
   if(Tip>.5)H.High.X+=TipReach;else if(Tip<-.5)H.Low.X-=TipReach;
  }
  else if(B.Type==EBlockType::Span){H.Low={-360.,-1130.};H.High={360.,1130.};H.Weight=1.2;}
  else H.Radius=B.Type==EBlockType::Gate?430.:290.;
 }
 // R11, ECHO. He knows no more than the player: where he saw himself die, and what came down in the last turn.
 if(const auto* E=Game->Echo11.Get();E&&E->On&&Game->Duel8){
  const float Now=Game->Duel8->Clock;
  const auto& F=E->Fate[1];
  if(F.Set&&!F.Passed&&F.At-Now<3.4f){
   auto& H=Hazards.AddDefaulted_GetRef();
   H.P=F.P;H.Radius=470.;H.Weight=1.5;
  }
  static constexpr float Recall[]={0.f,1.6f,2.8f};
  for(const auto& Old:E->Before){
   // A front leans for two seconds before it falls. From the player's own he keeps away a little sooner.
   if(Old.At<Now||Old.At-Now>=Recall[FMath::Clamp(Level,0,2)]+(Old.Cause==0?.9f:0.f)||!Recalls11(*Game,Level,Old.Section))continue;
   const auto& B=Game->City[Old.Section];
   if(B.Down||B.Delay>=0.f||B.Type!=EBlockType::Tower)continue;
   auto& H=Hazards.AddDefaulted_GetRef();
   H.P=B.P;H.R=B.R.Quaternion();H.Low=SpillLow;H.High=SpillHigh;H.Weight=.9;
  }
 }
 // A collapse removes its section at once. Keep the front dangerous while
 // its upper courses are still in the air.
 const auto Falling8=[&](AActor* Model,const FVector& Velocity,float Age){
  if(!Model||Age<T.React*.8f)return;
  const auto* C=Cast<UPrimitiveComponent>(Model->GetRootComponent());
  if(!C)return;
  const FVector P=C->Bounds.Origin;
  if(P.Z<190.||FVector::DistSquared2D(P,Me)>FMath::Square(1900.))return;
  const double Rise=Velocity.Z,Fall=(Rise+FMath::Sqrt(FMath::Max(0.,Rise*Rise+2.*980.*(P.Z-90.))))/980.;
  if(Fall>2.6)return;
  auto& H=Hazards.AddDefaulted_GetRef();
  H.P=P+Velocity*FVector(1.,1.,0.)*Fall;
  H.Radius=FMath::Min(340.,C->Bounds.BoxExtent.Size2D())+95.;
  H.Weight=1.15/(.55+Fall);
 };
 for(const auto& F:Game->Masonry)if(F.Large&&F.Model.IsValid())
  Falling8(F.Model.Get(),F.Model->GetVelocity(),F.Age);
 for(const auto& F:Game->Runout)if(F.Large)Falling8(F.Model.Get(),F.Velocity,F.Age+T.React);
}

// Inside the footprint of a leaning or breaking tower that is not of his own making.
bool AZeroRival::Beneath10(int32 Index,const FVector& Feet) const
{
 const auto& B=Game->City[Index];
 if(B.Type!=EBlockType::Tower||!Game->Threat10(Index))return false;
 const FVector L=B.R.UnrotateVector(Feet-B.P);
 const bool Back=Game->Topples10&&Game->Topples10->Backward(Index);
 return FMath::Abs(L.X)<640.&&L.Y>(Back?0.:-1250.)&&L.Y<(Back?2350.:100.);
}
bool AZeroRival::Under10(const FVector& Feet)
{
 for(int32 I=0;I<Game->City.Num();++I){
  const auto& B=Game->City[I];
  if(B.Cause8!=1&&B.Cause8!=4&&Beneath10(I,Feet)){Overhead=B.P+FVector(0.,0.,B.H*.75);return true;}
 }
 return false;
}
double AZeroRival::Threat(const FVector& Feet) const
{
 using namespace RivalMind8;
 double Sum=0.;
 for(const auto& H:Hazards){
  double Gap;
  if(H.Radius>0.)Gap=FVector::Dist2D(Feet,H.P)-H.Radius;
  else{
   const FVector L=H.R.UnrotateVector(Feet-H.P);
   Gap=FMath::Max(Outside(L.X,H.Low.X,H.High.X),Outside(L.Y,H.Low.Y,H.High.Y));
  }
  // Full inside, easing out over two metres so it clears the edge.
  if(Gap<200.)Sum+=H.Weight*(1.-FMath::SmoothStep(0.,200.,Gap));
 }
 return FMath::Min(Sum,6.);
}

double AZeroRival::FreeWay(const FVector& From,const FVector& Direction,double Reach) const
{
 FCollisionObjectQueryParams Solid(ECC_WorldStatic);
 Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
 Solid.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip(NAME_None,false,Driver);
 Skip.AddIgnoredActor(this);
 Skip.AddIgnoredActor(Game);
 if(Game->Source5)Skip.AddIgnoredActor(Game->Source5);
 // Above the kerb. Anything lower is a step or a jump, not a wall.
 FHitResult Hit;
 const FVector A=From+FVector(0.,0.,26.);
 if(!GetWorld()->SweepSingleByObjectType(Hit,A,A+Direction*Reach,FQuat::Identity,Solid,
     FCollisionShape::MakeCapsule(30.f,58.f),Skip))return Reach;
 return Hit.bStartPenetrating?0.:Hit.Distance;
}

void AZeroRival::ChooseGoal()
{
 const FVector Me=Centre(),Player=Game->GetActorLocation();
 double Best=-1.e9;
 for(int32 I=0;I<14;++I){
  const double Yaw=Dice.FRandRange(0.f,360.f),Range=Dice.FRandRange(1750.f,3300.f);
  FVector P=(I<8?Player+FRotator(0.,Yaw,0.).Vector()*Range:Me+FRotator(0.,Yaw,0.).Vector()*Dice.FRandRange(520.f,1350.f));
  P.Z=Me.Z;
  if(RivalMind8::OffStreet(P)>0.)continue;
  const double Gap=FVector::Dist2D(P,Player);
  double Score=Dice.FRandRange(0.f,.55f)-.00016*FVector::Dist2D(P,Me);
  Score-=FMath::Max(0.,1500.-Gap)*.0014+FMath::Max(0.,Gap-3500.)*.0009;
  Score-=1.8*Threat(P);
  // Standing where fewer fronts can reach is worth something, not everything.
  int32 Fronts=0;
  for(const auto& B:Game->City)if(!B.Down&&B.Type==EBlockType::Tower){
   const FVector L=B.R.UnrotateVector(P-B.P);
   if(FMath::Abs(L.X)<560.&&L.Y>-1150.&&L.Y<200.)++Fronts;
  }
  // It fights in the street. Waiting in the open crossing gets dull fast.
  Score-=.05*Fronts*Level;
  if(FMath::Abs(P.X)<760.&&FMath::Abs(P.Y)<760.)Score-=.22+.14*Linger;
  FHitResult Hit;
  FCollisionQueryParams Skip(NAME_None,false,Driver);
  Skip.AddIgnoredActor(Game);
  if(GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0.,0.,60.),Player+FVector(0.,0.,50.),ECC_Visibility,Skip))Score-=.5;
  if(Score>Best){Best=Score;Goal=P;}
 }
 if(Best<-1.e8)Goal=FVector(FMath::Clamp(Me.X,-4200.,4200.),0.,Me.Z);
 GoalAge=Dice.FRandRange(2.4f,4.6f);
}

void AZeroRival::Think(float Dt)
{
 const FTemper8 T=FTemper8::Now(Level,Game->Duel8?Game->Duel8->Wins[1]-Game->Duel8->Wins[0]:0);
 const FVector Stand=Centre();
 Linger=FMath::Abs(Stand.X)<760.&&FMath::Abs(Stand.Y)<760.?Linger+Dt:FMath::Max(0.f,Linger-1.5f*Dt);
 GoalAge-=Dt;Decide-=Dt;Hesitate-=Dt;Dodge-=Dt;Hop-=Dt;Rest-=Dt;
 if(Decide>0.f)return;
 Decide=.1f;
 Survey();
 const FVector Me=Centre();
 Here=Threat(Me);
 const bool Alarmed=Here>.12;
 if(Alarmed&&!Fleeing){
  Fleeing=true;
  Alarm=Clock;
  // People freeze sometimes. This is what makes a good drop pay off.
  if(Dice.FRand()<T.Wander)Hesitate=Dice.FRandRange(.28f,.62f);
  Overhead=FVector::ZeroVector;
  if(Under10(Me)){
   static constexpr float Odds[]={.92f,.80f,.40f},Long[]={1.25f,1.f,.6f};
   const int32 L=FMath::Clamp(Level,0,2);
   if(Dice.FRand()<Odds[L])Hesitate=FMath::Max(Hesitate,Dice.FRandRange(.75f,1.45f)*Long[L]*RivalMind8::Awe10());
  }
  Charging=false;Power=0.f;
  Rest=FMath::Max(Rest,.35f);
 }
 if(Fleeing){
  if(!Alarmed&&Clock-Alarm>.45f){Fleeing=false;++Dodges;GoalAge=0.f;}
  else Goal=Me+Heading*700.;
 }
 // Step off the line of an incoming projectile once it has been seen.
 if(!Fleeing&&Dodge<=-.9f)for(const auto& S:Game->Shots){
  if((S.Side!=0&&S.Side!=2)||S.Windup>0.f||S.Age<T.React*.55f)continue;
  const double Speed8=S.V.Size();
  if(Speed8<200.)continue;
  const FVector Line=S.V/Speed8,To=Chest()-S.P;
  const double Along=To.Dot(Line);
  if(Along<120.||Along/Speed8>1.1||(To-Line*Along).Size()>115.)continue;
  if(Dice.FRand()<.30f+.24f*Level+(Game->Duel8&&Game->Duel8->Life[1]<40.f?.16f:0.f)){ // One more may be the last.
   const FVector Right=FVector::CrossProduct(FVector::UpVector,Line).GetSafeNormal2D();
   Heading=Right*((To-Line*Along).Dot(Right)>=0.?1.:-1.);
   Dodge=.42f;
  }else Dodge=-.2f;
  break;
 }
 if(GoalAge<=0.f&&!Fleeing)ChooseGoal();
 if(Dodge>0.f)return;

 // Context steering. Sixteen headings, danger first, then the goal.
 const FVector Want=(Goal-Me).GetSafeNormal2D();
 const bool Near=FVector::Dist2D(Goal,Me)<170.;
 double Best=1.e9;
 FVector Choice=FVector::ZeroVector;
 for(int32 I=0;I<16;++I){
  const FVector Way=FRotator(0.,22.5*I,0.).Vector();
  const double Reach=Fleeing?900.:430.;
  const double Free=FreeWay(Me,Way,Reach);
  double Cost=1.9*FMath::Square(1.-Free/Reach);
  if(Free<75.)Cost+=3.;
  const double Steps[]={160.,390.,700.,1000.},Weights[]={1.1,1.35,1.5,1.2};
  for(int32 K=0;K<(Fleeing?4:2);++K){
   const FVector P=Me+Way*FMath::Min(Steps[K],Fleeing?Steps[K]:Free);
   Cost+=Weights[K]*Threat(P)+.0045*RivalMind8::OffStreet(P);
  }
  // Leaving danger beats any destination. Keep committed to one way out.
  Cost-=(Fleeing?.10:1.05)*Way.Dot(Want);
  Cost-=(Fleeing?.42:.24)*Way.Dot(Heading);
  if(Cost<Best){Best=Cost;Choice=Way;}
 }
 Heading=Near&&!Fleeing?FVector::ZeroVector:Choice;
}

void AZeroRival::Navigate(float Dt)
{
 const FVector Me=Centre();
 const FVector ToPlayer=Game->GetActorLocation()-Me;
 auto* Move=Driver->GetCharacterMovement();
 const bool Run=Fleeing&&Hesitate<=0.f;
 FVector Way=Hesitate>0.f?FVector::ZeroVector:Heading;
 if(Charging&&!Fleeing&&Dodge<=0.f)Way*=.6;
 Gait=Run?2:Charging?0:1;
 if(!Charging||Fleeing){
  const bool Sprinting=Run&&!Way.IsNearlyZero();
  // The sprint set only covers forward motion. Turn into the escape.
  Wanted=Sprinting?FRotator(-2.,Way.Rotation().Yaw,0.):ToPlayer.Rotation();
  if(!Sprinting){
   Wanted.Pitch=FMath::Clamp(Wanted.Pitch,-12.,12.);
   if(Hesitate>0.f){ // It looks up at what is coming.
    if(!Overhead.IsZero())Wanted=(Overhead-Me).Rotation();
    Wanted.Pitch=Overhead.IsZero()?34.:FMath::Clamp(Wanted.Pitch,24.,52.);
   }
   else Wanted.Yaw+=5.*FMath::Sin(Clock*.83+Weave);
  }
 }
 if(!Way.IsNearlyZero())Driver->AddMovementInput(Way.GetSafeNormal2D(),float(FMath::Min(1.,Way.Size())));
 // A kerb, a low block or a wedged corner.
 Settled+=Dt;
 if(Settled>.34f){
  const double Went=FVector::Dist2D(Anchor,Me);
  Blocked=!Way.IsNearlyZero()&&Went<(Run?70.:32.);
  Stuck=Blocked?Stuck+Settled:0.f;
  Anchor=Me;Settled=0.f;
  if(Blocked&&Hop<=0.f&&Move->IsMovingOnGround()&&FreeWay(Me+FVector(0.,0.,85.),Way.GetSafeNormal2D(),130.)>=130.){
   Driver->Jump();
   Hop=.95f;
  }else if(Stuck>.7f){
   Heading=FRotator(0.,Dice.FRandRange(0.f,360.f),0.).Vector();
   GoalAge=0.f;Dodge=.45f;Stuck=0.f;
  }
 }
 if(Hop<.55f&&Move->IsMovingOnGround())Driver->StopJumping();
}

bool AZeroRival::SolveAim(const FVector& From,int32 Kind,double Force,const FVector& Point,FVector& Out) const
{
 using namespace RivalMind8;
 const double V=Lower[Kind]+Span[Kind]*Force,G=Game->Gravity(Kind);
 const FVector To=Point-From;
 const double X=To.Size2D(),Z=To.Z;
 if(X<60.)return false;
 double Pitch,Yaw=FMath::Atan2(To.Y,To.X);
 if(G<=0.){
  // Boomerang: level flight that turns right at .31 rad/s until it returns.
  const double Time=To.Size()/V;
  if(Time>.98)return false;
  Pitch=FMath::Atan2(Z,X);
  Yaw-=.31*Time*.5;
 }else{
  const double V2=V*V,Root=V2*V2-G*(G*X*X+2.*Z*V2);
  if(Root<0.)return false;
  Pitch=FMath::Atan((V2-FMath::Sqrt(Root))/(G*X));
 }
 Out=FVector(FMath::Cos(Pitch)*FMath::Cos(Yaw),FMath::Cos(Pitch)*FMath::Sin(Yaw),FMath::Sin(Pitch));
 return !Out.ContainsNaN();
}

// Fly the shot in coarse steps with the same forces as the real one.
int32 AZeroRival::FirstHit(const FVector& From,const FVector& Velocity,int32 Kind,double* Miss) const
{
 FCollisionQueryParams Skip(NAME_None,false,Driver);
 Skip.AddIgnoredActor(this);
 Skip.AddIgnoredActor(Game);
 FVector P=From,V=Velocity;
 constexpr double D=.045;
 const FVector Player=Game->GetActorLocation();
 double Closest=1.e9;
 for(int32 I=0;I<64;++I){
  V.Z-=Game->Gravity(Kind)*D;
  if(Kind==3)V+=FVector::CrossProduct(FVector::UpVector,V)*(.31*D);
  const FVector Next=P+V*D;
  Closest=FMath::Min(Closest,FMath::PointDistToSegment(Player,P,Next));
  FHitResult Hit;
  if(GetWorld()->LineTraceSingleByChannel(Hit,P,Next,ECC_Visibility,Skip)){
   if(Miss)*Miss=Closest;
   const int32* Index=Game->Owners.Find(Hit.GetComponent());
   return Index?*Index:INDEX_NONE;
  }
  P=Next;
  if((Kind==3&&I*D>1.)||P.Z<-100.)break;
 }
 if(Miss)*Miss=Closest;
 return INDEX_NONE;
}

void AZeroRival::Select(int32 Kind)
{
 if(Kind==Tool)return;
 if(Swap<.58f)Stowed=Tool;
 Tool=Kind;
 Swap=1.f;
}

// Pick a front whose spill covers where the player is heading, without
// standing under it. Otherwise harass, or move to a better place.
bool AZeroRival::SelectTarget()
{
 using namespace RivalMind8;
 const FTemper8 T=FTemper8::Now(Level,Game->Duel8?Game->Duel8->Wins[1]-Game->Duel8->Wins[0]:0);
 const FVector Me=Centre(),Player=Game->GetActorLocation();
 const FVector From=Me+FVector(0.,0.,52.);
 const FVector Line=(Player-Me).GetSafeNormal2D();
 const FVector Right=FVector::CrossProduct(FVector::UpVector,-Line);
 // Where a runner will be after flight, crack and fall. Past dodges shift it.
 const FVector Expected=Player+PlayerSpeed*(.55+.35*Level)+Right*(LeanSide*LeanFar*(Lessons>1?230.:0.));
 struct FOption {int32 Index;double Score;};
 TArray<FOption,TInlineAllocator<48>> Options;
 for(int32 I=0;I<Game->City.Num();++I){
  const auto& B=Game->City[I];
  if(B.Down||B.Delay>=0.f)continue;
  const bool Front=B.Type==EBlockType::Tower;
  if(!Front&&B.Type!=EBlockType::Span)continue;
  if(FVector::DistSquared2D(B.P,Me)>FMath::Square(5200.))continue;
  const FVector L=B.R.UnrotateVector(Expected-B.P),Own=B.R.UnrotateVector(Me-B.P);
  FVector2D Low=Front?SpillLow:FVector2D(-330.,-1100.),High=Front?FVector2D(560.,250.):FVector2D(330.,1100.);
  const double Tip=B.R.UnrotateVector(Game->Lean8(I)).X;
  if(Tip>.5)High.X+=TipReach;else if(Tip<-.5)Low.X-=TipReach;
  const double Gap=FMath::Max(Outside(L.X,Low.X,High.X),Outside(L.Y,Low.Y,High.Y));
  const double Mine=FMath::Max(Outside(Own.X,Low.X,High.X),Outside(Own.Y,Low.Y,High.Y));
  if(Gap>260.||Mine<330.)continue;
  const double Centred=FMath::Abs(L.X-(FMath::Abs(Tip)>.5?Tip*260.:0.))/600.+(Front?FMath::Abs(L.Y+560.)/900.:0.);
  Options.Add({I,(Front?1.:.55)-Gap*.004-.32*Centred+Dice.FRandRange(0.f,.22f)});
 }
 // R12. A player who can be finished with one throw is worth more than any front.
 const double Away12=FVector::Dist(Me,Player);
 const int32 Kind12=Away12<1200.?0:Away12<2100.?2:1;
 const float Hurt12=Game->Duel8?1.f-Game->Duel8->Life[0]/FDuel8::Whole:0.f;
 if(Game->Duel8&&Away12<3000.&&Game->Duel8->Life[0]<=FDuel8::Bite(Kind12)&&Dice.FRand()<.22f+.18f*Level&&
    Body10(Kind12,Dice.FRandRange(.85f,1.f),T.Spread*1.2f))return true;
 // It opens with body shots. No front comes down before both have moved.
 static constexpr float Opening[]={9.f,5.5f,2.5f};
 if(Game->Duel8&&Game->Duel8->Clock<Opening[FMath::Clamp(Level,0,2)])Options.Reset();
 // R12. A weapon wears the other down as well, so not every throw goes to a wall.
 // In the bouts of H1214 no fighter died of a weapon: he hit the player once a minute.
 static constexpr float Share12[]={.16f,.30f,.38f};
 if(Options.Num()&&Away12<2700.&&Dice.FRand()<Tuned10(TEXT("ZeroShare12="),Share12[FMath::Clamp(Level,0,2)])+.18f*Hurt12&&
    Body10(Kind12,Dice.FRandRange(.85f,1.f),T.Spread*1.2f))return true;
 Options.Sort([](const FOption& A,const FOption& B){return A.Score>B.Score;});
 const double Lean=Dice.FRandRange(.78f,1.f);
 for(int32 N=0;N<FMath::Min(4,Options.Num());++N){
  const int32 I=Options[N].Index;
  const auto& B=Game->City[I];
  const bool Front=B.Type==EBlockType::Tower;
  for(int32 Try=0;Try<4;++Try){
   const FVector Point=Front?B.P+B.R.RotateVector({double(Dice.FRandRange(-330.f,330.f)),0.,double(Dice.FRandRange(620.f,FMath::Clamp(float(B.H*.52),900.f,1750.f)))}):
     B.P+B.R.RotateVector({0.,double(Dice.FRandRange(-620.f,620.f)),double(Dice.FRandRange(40.f,240.f))});
   const double Range=FVector::Dist(From,Point);
   int32 Kind=Range<1700.?(Dice.FRand()<.62f?0:3):Range<2700.?(Dice.FRand()<.55f?2:Dice.FRand()<.5f?1:3):Dice.FRand()<.62f?1:2;
   FVector Aim;
   if(!SolveAim(From,Kind,Lean,Point,Aim)){
    Kind=Range<2600.?2:1;
    if(!SolveAim(From,Kind,Lean,Point,Aim))continue;
   }
   const int32 Struck=FirstHit(From,Aim*(Lower[Kind]+Span[Kind]*Lean),Kind);
   if(Struck!=I)continue;
   Section=I;Direct=false;AimPoint=Point;WantedPower=float(Lean);
   Select(Kind);
   Error=FVector(Dice.FRandRange(-1.f,1.f)+Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f)+Dice.FRandRange(-1.f,1.f),0.)*T.Spread*.5;
   return true;
  }
 }
 // Nothing useful stands over the player. A body hit still costs time.
 const double Range=FVector::Dist(Me,Player);
 return Range<3000.&&Dice.FRand()<.42f+.38f*Hurt12&&Body10(Range<1200.?0:Range<2100.?2:1,Lean,T.Spread*1.35f);
}

// A throw at the player instead of a front.
bool AZeroRival::Body10(int32 Kind,double Lean,float Loose)
{
 using namespace RivalMind8;
 const FVector From=Centre()+FVector(0.,0.,52.),Player=Game->GetActorLocation();
 FVector Aim;
 double Pass=1.e9;
 const FVector Point=Player+PlayerSpeed*(FVector::Dist(Centre(),Player)/(Lower[Kind]+Span[Kind]*Lean))+FVector(0.,0.,18.);
 if(!SolveAim(From,Kind,Lean,Point,Aim))return false;
 FirstHit(From,Aim*(Lower[Kind]+Span[Kind]*Lean),Kind,&Pass);
 if(Pass>=150.)return false;
 Section=INDEX_NONE;Direct=true;AimPoint=Point;WantedPower=float(Lean);
 Select(Kind);
 Error=FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),0.)*Loose;
 return true;
}
// A front now leans for two seconds before it breaks, long enough to walk out from under it.
// So once it leans over the player he throws again at once, to break the stride.
// The player can do the same to him.
bool AZeroRival::Pin10()
{
 const FVector Player=Game->GetActorLocation();
 for(int32 I=0;I<Game->City.Num();++I){
  if(I==Pinned||Game->City[I].Cause8!=1||!Beneath10(I,Player))continue;
  Pinned=I;
  static constexpr float Odds[]={.15f,.75f,.95f};
  if(Dice.FRand()>=RivalMind8::Tuned10(TEXT("ZeroPin10="),Odds[FMath::Clamp(Level,0,2)]))return false;
  const double Range=FVector::Dist(Centre(),Player);
  if(Range>3600.)return false;
  const float Loose=FTemper8::Now(Level,0).Spread*.7f;
  return Body10(Range<2700.?2:1,.9,Loose)||Body10(1,.9,Loose);
 }
 return false;
}

void AZeroRival::Attack(float Dt)
{
 using namespace RivalMind8;
 const FTemper8 T=FTemper8::Now(Level,Game->Duel8?Game->Duel8->Wins[1]-Game->Duel8->Wins[0]:0);
 const bool Pending=Game->Shots.ContainsByPredicate([this](const FShot& S){return S.Side==1&&(S.Windup>0.f||(S.Tool==3&&Tool==3));});
 if(Mercy8||Fleeing){Charging=false;Power=0.f;return;}
 if(!Charging){
  if(!Pending&&Pin10()){Charging=true;Power=0.f;Sensed=false;return;}
  if(Rest>0.f||Pending||Swap>.2f)return;
  if(!SelectTarget()){
   Rest=.32f;
   if(GoalAge>.9f)GoalAge=.9f;
   return;
  }
  Charging=true;Power=0.f;Sensed=false;
  return;
 }
 // The front may already be gone, or the player may have left it.
 if(Section!=INDEX_NONE){
  const auto& B=Game->City[Section];
  if(B.Down||B.Delay>=0.f){Charging=false;Power=0.f;Rest=.4f;return;}
 }else if(Direct){
  const double Range=FVector::Dist(Centre(),Game->GetActorLocation());
  AimPoint=Game->GetActorLocation()+PlayerSpeed*(Range/(Lower[Tool]+Span[Tool]*WantedPower))+FVector(0.,0.,18.);
 }
 if(Swap>.2f)return;
 Power=FMath::Min(WantedPower,Power+Dt/Fill[Tool]);
 const FVector Hand=HandPoint(Tool);
 FVector Aim;
 if(!SolveAim(Hand,Tool,WantedPower,AimPoint,Aim)){Charging=false;Power=0.f;Rest=.5f;return;}
 FRotator Way=Aim.Rotation();
 Way.Yaw+=Error.X;Way.Pitch+=Error.Y*.7;
 Wanted=Way;
 Weave+=Dt;
 const double Off=FMath::Abs(FRotator::NormalizeAxis(Look.Yaw-Way.Yaw))+FMath::Abs(FRotator::NormalizeAxis(Look.Pitch-Way.Pitch));
 if(Power<WantedPower-.001f||Off>3.)return;
 // The final check keeps it from throwing into a wall beside its own face.
 const double V=Lower[Tool]+Span[Tool]*Power;
 double Pass=1.e9;
 const int32 Struck=FirstHit(Hand,Aim*V,Tool,&Pass);
 if(Section!=INDEX_NONE?Struck!=Section:Pass>240.){Charging=false;Power=0.f;Rest=.45f;GoalAge=0.f;return;}
 AimPoint=Hand+Way.Vector()*8000.;
 Launch();
 Rest=T.Cooldown*Dice.FRandRange(.78f,1.3f);
}
