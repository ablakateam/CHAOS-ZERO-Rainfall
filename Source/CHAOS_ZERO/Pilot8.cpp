#include "Zero.h"
#include "Duel8.h"
#include "Echo11.h"
#include "Rival8.h"
#include "RunnerBridge5.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/CharacterMovementComponent.h"

// The scripted player of the duel: an average person, not a good one. Used by
// the Development reels and by the Shipping performance probe. No player input
// ever reaches this file.
void AZeroRunner::Pilot8(float Dt,int32 N)
{
 if(!Rival8||!Duel8)return;
 auto& R8=*Rival8;
 const float Now8=Duel8->Clock;
 if(Now8<Cast8)Cast8=-9.f; // A new round.
 const auto Sight8=[this](const FVector& Point){
  FMinimalViewInfo View;
  Look=(Point-GetActorLocation()).Rotation();
  for(int32 K=0;K<6;++K){
   CalcCamera(0.f,View);
   Look=(Point-Eye).Rotation();
  }
 };
 const FVector Me=GetActorLocation(),Him=R8.Centre(),Toward=(Him-Me).GetSafeNormal2D();
 const FVector Across=FVector::CrossProduct(FVector::UpVector,Toward);
 const double Range=FVector::Dist2D(Me,Him);
 // A person needs a third of a second to read the warning, then drops
 // the shot and sprints out of the footprint of the nearest front.
 static float Seen8=0.f;
 static double Exit8=-1.;
 const bool Knew8=Seen8>.34f;
 // In ECHO a person also stays away from the place where they saw themself die.
 const FEcho11::FFate* Omen=Echo11&&Echo11->On&&Echo11->Fate[0].Set&&!Echo11->Fate[0].Passed?&Echo11->Fate[0]:nullptr;
 if(Omen&&(Omen->At-Now8>3.2f||FVector::Dist2D(Me,Omen->P)>640.))Omen=nullptr;
 Seen8=InDanger()||Omen?FMath::Min(.9f,Seen8+Dt):FMath::Max(0.f,Seen8-Dt);
 static float Flee8=0.f,Stuck8=0.f;
 Flee8=Seen8>.34f?1.6f:Flee8-Dt;
 const bool Peril=Flee8>0.f;
 Stuck8=GetVelocity().Size2D()<45.?Stuck8+Dt:0.f;
 if(Stuck8>.5f){Exit8=-Exit8;Stuck8=-.6f;Jump();}
 if(Peril&&Charging){Charging=false;Power=0.f;Cast8=Now8-1.2f;}
 FVector Go=Across*FMath::Sin(N*.019)+Toward*FMath::Clamp((Range-1750.)/650.,-1.,1.);
 if(Peril){
  // Leave the nearest failing front by the shortest open side.
  double Near=1.e12;FVector From=Omen?Omen->P:Me;
  for(int32 I=0;I<City.Num();++I)if(const auto& B=City[I];Threat10(I)){const double L=FVector::DistSquared2D(B.P,Me);if(L<Near){Near=L;From=B.P;}}
  if(!Knew8){
   // Whichever end of the avenue is out of its reach sooner.
   const auto Way10=[&](double Side){
    double Run=0.;
    while(Run<2600.&&Spill10(FVector(Me.X+Side*Run,Me.Y,Me.Z)))Run+=120.;
    return Run;
   };
   const double Ahead=Way10(1.),Behind=Way10(-1.);
   Exit8=FMath::Abs(Ahead-Behind)<1.?(FMath::Abs(Me.X-From.X)<60.?-1.:FMath::Sign(Me.X-From.X)):Ahead<Behind?1.:-1.;
  }
  Go=FVector(Exit8,-.25*FMath::Sign(Me.Y),0.);
 }
 if(FMath::Abs(Me.Y)>520.)Go.Y=-FMath::Sign(Me.Y);
 URunnerBridge5::Input(*this,Go.GetSafeNormal2D(),Peril?2:1);
 if(!Charging&&!Peril&&Ammo>0&&Now8-Cast8>1.9f&&!Shots.ContainsByPredicate([](const FShot& Shot){return !Shot.Side;})){
  double Best=1200.;Mark8=Him+R8.Speed()*.45;
  for(int32 I=0;I<City.Num();++I)if(const auto& B=City[I];!B.Down&&B.Delay<0.f&&B.Type==EBlockType::Tower){
   // The front whose footprint covers him, struck above the awnings.
   FVector Local=B.R.UnrotateVector(Him+R8.Speed()*.9-B.P);
   Local.X-=B.R.UnrotateVector(Lean8(I)).X*330.;
   const double L=FMath::Abs(Local.X)*2.+FMath::Abs(Local.Y+450.);
   if(FMath::Abs(Local.X)<520.&&Local.Y>-1050.&&L<Best&&FVector::Dist2D(B.P,Me)>1250.){Best=L;Mark8=B.P+B.R.RotateVector({0.,0.,860.});}
  }
  Equip(Best<1200.?1:(TotalShots%3==0?0:2));
  Charging=true;Power=0.f;
 }
 if(Charging){
  Power=FMath::Min(1.f,Power+Dt/1.1f);Sight8(Mark8);
  if(Power>=.97f){Throw();Cast8=Now8;}
 }else Look=FMath::RInterpTo(Look,(Him-Me).Rotation(),Dt,5.f);
#if !UE_BUILD_SHIPPING
 // Once a second: who is in danger, who aims, who stands idle.
 static float Told8=-9.f;
 if(Now8<Told8)Told8=-9.f;
 if(Now8-Told8>=1.f){
  Told8=Now8;
  UE_LOG(LogTemp,Display,TEXT("Mind10 %.0f me %.0f %.0f z%.0f v%.0f danger %d peril %d aim %d ammo %d thrown %d | him %.0f %.0f z%.0f v%.0f flee %d here %.2f aim %d rest %.1f sec %d range %.0f"),
    Now8,Me.X,Me.Y,Me.Z,GetVelocity().Size2D(),int32(InDanger()),int32(Peril),int32(Charging),Ammo,TotalShots,
    Him.X,Him.Y,Him.Z,R8.Speed().Size2D(),int32(R8.Fleeing),R8.Here,int32(R8.Charging),R8.Rest,R8.Section,Range);
 }
#endif
}
