#include "NovaPost7.h"
#include "Zero.h"
#include "Rival8.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

double UNovaPost7::Contact(const USkeletalMeshComponent& Body)
{
 const auto* Layer=Cast<UNovaPost7>(Body.GetPostProcessInstance());
 return Layer?double(Layer->Contact8):0.;
}

void UNovaPost7::NativeUpdateAnimation(float Dt)
{
 Super::NativeUpdateAnimation(Dt);
 AActor* Owner7=GetOwningActor();
 // Nova and the opponent fill the same record. See FDrive8::Read.
 const FDrive8 Drive8=FDrive8::Read(Owner7);
 const FDrive8* Game=Drive8.Valid?&Drive8:nullptr;
 if(const auto* Mesh8=GetSkelMeshComponent()){
  auto& Aim=GetProxyOnGameThread<FAimProxy8>().Aim;
  Aim8::Advance(Aim,Drive8,*Mesh8,BodyOrbit7,Dt);
  Contact8=Aim.Live?FMath::SmoothStep(.72f,1.f,Aim.Raise)*(1.f-Aim.Loose):0.f;
 }
 // Only character movement enters the gait blend. The standard controls
 // evaluate both legs within the AnimGraph before the full-body layers.
 const auto* Pawn7=Cast<ACharacter>(Owner7);
 const auto* Motion7=Pawn7?Pawn7->GetCharacterMovement():nullptr;
 Ground7=Game&&!Game->Fallen&&!Game->Showcase&&Motion7&&Motion7->IsMovingOnGround()?1.f:0.f;
 const float Speed7=Motion7?float(Motion7->Velocity.Size2D()):0.f;
 const bool Stopping7=Ground7>0.f&&Speed7<PreviousPace7-.5f&&
   Motion7->GetCurrentAcceleration().SizeSquared2D()<1.f;
 if(Ground7<=0.f||(!Stopping7&&Speed7<1.f))FastApproach7=false;
 if(Ground7>0.f&&Speed7>330.f)FastApproach7=true;
 if(Ground7<=0.f)Brake7=0.f;
 else if(Stopping7&&FastApproach7)Brake7=1.f-FMath::SmoothStep(0.f,130.f,Speed7);
 else Brake7=FMath::FInterpConstantTo(Brake7,0.f,Dt,4.5f);
 // Recover releases the trailing foot as soon as braking ends. Leave
 // the previous curve intact for the independent Stride A/B path.
 if(Ground7<=0.f)Brace7=0.f;
 else if(Stopping7&&FastApproach7)Brace7=Brake7;
 else Brace7=FMath::FInterpConstantTo(Brace7,0.f,Dt,24.f);
 // Open the arm swing only in forward third-person locomotion. Aiming,
 // handoff, two-handed tools, landing and the stationary step take priority.
 const float Forward7=Motion7?float(FVector::DotProduct(Pawn7->GetActorForwardVector(),Motion7->Velocity)):0.f;
 const bool Running7=Ground7>0.f&&!Game->First&&!Game->Charging&&!Game->HandOff&&
     Game->PoseTime<=.09f&&(Game->Item==0||Game->Item==3);
 const float Swing7=Running7?FMath::SmoothStep(250.f,425.f,Forward7):0.f;
 RunSwing7=Running7?FMath::FInterpConstantTo(RunSwing7,Swing7,Dt,8.f):0.f;
 // GAS has already evaluated play rate and consumed root motion. A small
 // residual stride correction applies only on steady longitudinal steps.
 const float LateralSpeed7=Motion7?float(FVector::DotProduct(Pawn7->GetActorRightVector(),Motion7->Velocity)):0.f;
 const float LateralInput7=Motion7?float(FVector::DotProduct(Pawn7->GetActorRightVector(),Motion7->GetCurrentAcceleration())):0.f;
 const bool Sideways7=Speed7>1.f&&FMath::Abs(LateralSpeed7)>.78f*Speed7;
 if(Motion7&&Motion7->IsFalling())LandingWindow7=.35f;
 else LandingWindow7=FMath::Max(0.f,LandingWindow7-Dt);
 const bool Level7=Ground7>0.f&&LandingWindow7<=0.f;
 const bool Straight7=Level7&&Speed7>120.f&&FMath::Abs(Forward7)>.94f*Speed7;
 const float PaceChange7=FMath::Abs(Speed7-PreviousPace7)/FMath::Max(Dt,.001f);
 const float ScaleIn7=FMath::SmoothStep(120.f,185.f,Speed7)*(1.f-FMath::SmoothStep(240.f,650.f,PaceChange7));
 StrideWeight7=Straight7?FMath::FInterpConstantTo(StrideWeight7,ScaleIn7,Dt,8.f):0.f;

 // Let the support persist across the reversal of a lateral run. Treat
 // normal stopping and the shorter first landing stride separately.
 const bool Reversing7=Sideways7&&LateralSpeed7*LateralInput7<0.f&&FMath::Abs(LateralInput7)>50.f;
 if(!Level7)PivotWindow7=LateralBrake7=0.f;
 else {
  if(Reversing7)PivotWindow7=.44f;
  else PivotWindow7=FMath::Max(0.f,PivotWindow7-Dt);
  LateralBrake7=Sideways7&&Stopping7?1.f:FMath::FInterpConstantTo(LateralBrake7,0.f,Dt,6.f);
 }
 // The forward stop clip carries the lead sole beyond the capsule even
 // after velocity reaches zero. Keep the plant until the toe rolls off.
 // New movement cancels that allowance before it can drag the next step.
 if(!Level7||Sideways7||Motion7->GetCurrentAcceleration().SizeSquared2D()>1.)StopHold7=0.f;
 else if(Stopping7&&FastApproach7&&Speed7<210.f&&Forward7>20.f)StopHold7=.65f;
 else StopHold7=FMath::Max(0.f,StopHold7-Dt);
 const float Pivot7=FMath::SmoothStep(0.f,.16f,PivotWindow7);
 const float Landing7=FMath::SmoothStep(0.f,.15f,LandingWindow7);
 const float Stop7=FMath::SmoothStep(0.f,.17f,StopHold7);
 const float Walk7=Level7&&!Sideways7&&LateralBrake7<=0.f&&Stop7<=0.f?
     1.f-FMath::SmoothStep(205.f,250.f,Speed7):0.f;
 // During a settled forward walk the incoming heel can skim the ground
 // even though its GAS contact curve still marks it as swinging. Fade
 // in the opposite-foot loading only after the forward pace stabilizes.
 const float WalkRoll7=Straight7&&!Stopping7&&Walk7>0.f&&Pivot7<=0.f&&PaceChange7<240.f?
     FMath::SmoothStep(.75f,1.f,StrideWeight7)*FMath::SmoothStep(160.f,185.f,Forward7)*
     (1.f-FMath::SmoothStep(205.f,225.f,Forward7)):0.f;
 auto& Plant7=BalancePlant7;
 Plant7.SpeedThreshold=40.f;
 Plant7.UnalignmentSpeedThreshold=95.f;
 Plant7.LockType=EFootPlacementLockType::LockRotation;
 Plant7.SeparatingDistance=6.f;
 Plant7.MaxExtensionRatio=.52f-.30f*Walk7;
 Plant7.bAdjustHeelBeforePlanting=false;
 // Clamp through the walk roll, pivots and compression. A running stride
 // keeps the stock release and replant hysteresis.
 const bool Hold7=WalkRoll7>0.f||Pivot7>0.f||Sideways7||LateralBrake7>0.f||Landing7>0.f||Stop7>0.f;
 Plant7.ReplantRadiusRatio=Hold7?1.f:.55f;
 Plant7.ReplantAngleRatio=Hold7?1.f:.45f;
 const float Radius7=Hold7?11.f+38.f*Pivot7+50.f*Stop7:23.f;
 Plant7.UnplantRadius=FMath::Lerp(Radius7,5.f,Landing7);
 Plant7.UnplantAngle=FMath::Lerp(Hold7?26.f+8.f*Pivot7:38.f,16.f,Landing7);
 // Unload the swing foot only when the other side carries weight. Equal
 // contact weights cancel the extra lift and preserve the two-foot stop.
 const float LiftScale7=Sideways7&&!Stopping7?4.7f:2.7f*FMath::Max(1.f-Walk7,WalkRoll7);
 const float LiftGain7=Level7?LiftScale7*FMath::SmoothStep(85.f,160.f,Speed7):0.f;
 const float Touch7=FMath::SmoothStep(.05f,.23f,LandingWindow7);
 SwingLift7=FVector(0.,0.,1.65f+LiftGain7+1.05f*Touch7);
 StanceRoll7=FVector(0.,0.,-LiftGain7);
 BalanceBrace7=FMath::Max(Brace7*(1.f-.50f*LateralBrake7),.072f*Walk7);
 // A hard strafe stop pulls the trailing knee across the supporting
 // thigh. Open its calf-local pole while braking, keeping both soles
 // at the original stock targets. Mirror for the opposite direction.
 const float Open7=LateralBrake7*FMath::SmoothStep(105.f,265.f,FMath::Abs(LateralSpeed7));
 const float Spread7=Reversing7?2.25f:Level7?1.25f*FMath::SmoothStep(310.f,430.f,Forward7):0.f;
 LeftPole7=FVector(0.,10.,-5.f-FMath::Max(Spread7,Open7*(LateralSpeed7>0.f?15.f:1.5f)));
 RightPole7=FVector(0.,-10.,6.f+FMath::Max(Spread7,Open7*(LateralSpeed7<0.f?15.f:1.5f)));
 PreviousPace7=Speed7;
 Palm7=RiseSole7=CarryGrip7=PushBlend7=RiseBrace7=RiseReach7=RiseFootArc7=0.f;
 RiseTime7=RiseB7=RiseF7=RiseL7=RiseR7=0.f;
 if(Game&&Game->Fallen&&Game->Stage&&Game->Stage->Recovering){
  const auto& Stage=*Game->Stage;
  RiseTime7=Stage.RiseTime7;
  // Both feet reuse one temporary handle. A partial copy would mix the
  // previous ankle orientation into the next one during the final step.
  if(Stage.RiseSlot7!=INDEX_NONE&&Stage.GetUp<.982f)RiseSole7=1.f;
  if(Stage.RiseSlot7!=INDEX_NONE&&Stage.GetUp<.78f){
   Palm7=1.f;
   // Chaos blends the simulated forearm *after* the pose graph. Give the
   // supporting arms room for this arc before placing the pads flat.
   PushBlend7=FMath::SmoothStep(.0f,.58f,Stage.Blend);
   RiseBrace7=FMath::SmoothStep(.18f,.52f,Stage.Blend)*(1.f-FMath::SmoothStep(.62f,.85f,Stage.Blend));
   RiseReach7=1.f-FMath::SmoothStep(.04f,.23f,Stage.Blend);
   // In a right-side roll, Chaos interpolates across the support ankle.
   // Its outgoing weight and the incoming clip weight form a lift arc.
   if(Stage.RiseSlot7==3)RiseFootArc7=FMath::Clamp(Stage.Blend,0.f,1.f);
  }
  // Bring the empty arm to its socket during the last held stance before
  // handing control back. The tool itself stays hidden until release.
  if(Stage.RestoreGrip7()>0.f){
   const int32 Tool7=FMath::Clamp(Game->Item,0,3);
   LiftItem7=Tool7;
   Lift7=0.f;
   Phase7=(Tool7+(Game->First?4:0))*61.f/30.f;
   Right7=Stage.RestoreGrip7();
   Left7=(Tool7==1||Tool7==2||Game->First)?Right7:0.f;
   return;
  }
  const float Weight=1.f-FMath::SmoothStep(.82f,1.f,Stage.GetUp);
  switch(Stage.RiseSlot7){
   case 0: RiseB7=Weight; break;
   case 1: RiseF7=Weight; break;
   case 2: RiseL7=Weight; break;
   case 3: RiseR7=Weight; break;
   default: break;
  }
 }
 if(!Game||Game->Fallen||Game->Showcase||!Game->Ready){
  Clear7=Left7=Right7=BodyStone7=BodyOrbit7=0.f;
  BodyClip7=LiftItem7=INDEX_NONE;
  Lift7=Grip8=0.f;
  return;
 }
 const bool Eyes=Game->First;
 const int Item=FMath::Clamp(Game->Item,0,3);
 const bool Pair=Item==1||Item==2;
 const float T=FMath::Clamp(Game->PoseTime,0.f,.5f);
 // Sixty intervals per action, plus one guard sample between clips.
 // Ready starts at 0.1 even when the arm has been at rest. Play the
 // in-between keys while bringing the tool up, without delaying handoff
 // or recovery on a quick tap. There is no aim or simulation time offset.
 const bool Changed8=LiftItem7!=Item;
 if(Changed8){Lift7=0.f;LiftItem7=Item;}
 if(Game->Charging&&!Game->HandOff&&T<=.20f){
  Lift7=FMath::Min(T,Lift7+.44f*Dt);
 }else Lift7=T;
 Phase7=((Item+(Eyes?4:0))*61.f+120.f*Lift7)/30.f;
 const bool Reaching=Game->HandOff||Game->Charging||T>.09f;
 // A relaxed free arm remains under CMC. Retain native arm travel in
 // locomotion, transitioning back to a full gesture before the action.
 const float Pace=FMath::SmoothStep(60.f,420.f,float(Game->Speed));
 // At rest the boomerang hangs from a relaxed arm. The authored carry held
 // it out in front like a sword.
 const float Carry8=Item==3?.30f:1.f;
 const float Travel=(Eyes||Reaching)?1.f:FMath::Min(Carry8,1.f-.78f*Pace);
 const float Reach=(Pair||Eyes)?Travel:0.f;
 Left7=FMath::FInterpConstantTo(Left7,Reach,Dt,11.f);
 Right7=FMath::FInterpConstantTo(Right7,Travel,Dt,11.f);
 // Aim8 carries the arms over a change of tool. Every other change of weight
 // takes its time, or the arm jumps when a shot starts on the run.
 if(Eyes||Changed8){
  Left7=Eyes?Travel:Reach;
  Right7=Travel;
 }
 const float Hold8=!Reaching&&Right7<.999f&&Right7>0.f?1.f:0.f;
 Grip8=Eyes||Changed8?Hold8:FMath::FInterpConstantTo(Grip8,Hold8,Dt,6.f);
 CarryGrip7=Grip8;

 // The full step belongs to the stationary third-person action only. The
 // character capsule and first-person view stay on the live locomotion graph.
 const float After=Game->GestureAge-Game->GestureLength;
 const bool Grounded=!Game->Falling;
 const bool CanStep=!Eyes&&Grounded&&Game->Speed<5.&&(Item==0||Item==3);
 if(CanStep&&Game->Charging&&Game->Power<=.18&&BodyClip7==INDEX_NONE)BodyClip7=Item;
 const bool Follow=Game->GestureTool==Item&&Game->TotalShots>0&&After>=0.f&&After<1.38f;
 const bool Held=Game->Charging||Game->HandOff;
 if(!CanStep||Item!=BodyClip7||(!Held&&!Follow)||(!Game->Charging&&Game->GestureStrength<.90f))BodyClip7=INDEX_NONE;
 if(BodyClip7!=INDEX_NONE){
  const float Key=Game->Charging?FMath::Lerp(9.f,44.f,FMath::Min(1.f,float(Game->Power)/.9f)):
    Game->HandOff?44.f+4.f*FMath::Clamp(10.f*(T-.2f),0.f,1.f):48.f+30.f*After;
  BodyTime7=Key/30.f;
 }
 const auto Approach=[&](float W,int Index){
  return FMath::FInterpConstantTo(W,BodyClip7==Index?1.f:0.f,Dt,BodyClip7==Index?5.56f:4.55f);
 };
 BodyStone7=Approach(BodyStone7,0);
 BodyOrbit7=Approach(BodyOrbit7,3);
 // Arc around the outer thigh as the lead-in blends from carry. At
 // full reach and on release the original retargeted step has sole control.
 Clear7=(Game->Charging&&BodyClip7==0)?4.f*BodyStone7*(1.f-BodyStone7):0.f;
}
