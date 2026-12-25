// Motion authored in the visible skeleton's own shoulder space (centimetres).
// The hidden locomotion animation supplies the walk and the resting arms only.
// Keep the two arms and chest on a single clock through the handoff.
struct FAction34
{
 int Prop;
 double Draw,Blend,Travel,After,Settle,Catch,Pull;
 FRotator Direction;
 FVector Pivot;
 void Arm(int Side, FVector& Goal,FVector& Pole) const
 {
  const bool Right=Side==1;
  const double D=Draw;
  FVector Wrist,Guide;
  if(Prop==1||Prop==2){
   const bool Arc=Prop==1;
   const double Extension=Ease(.0,.82,D);
   const double Open=Ease(.03,.96,D);
   const double Kick=Ease(.0,.088,After)*(1.-Ease(.088,.32,After));
   if(Right){
    // A bent wrist must clear the hood even at high camera pitch.
    const FVector Start(36.,16.5,2.);
    const FVector Close=Arc?FVector(5.,16.,13.3):FVector(10.,18.5,9.);
    Wrist=Bend(Start,{26.,19.,13.},Close,Open);
    Wrist+=FVector(-5.5,2.8,1.8)*Kick;
    Wrist=FMath::Lerp(Wrist,FVector(10.,32.,-18.),Ease(.10,.39,After));
    Guide=FMath::Lerp(FVector(-.65,.93,-.56),FVector(-.75,1.,.29),Open);
    Guide.Z-=.94*Settle;
   }else{
    Wrist=FMath::Lerp(FVector(41.,-10.,-3.),Arc?FVector(65.,.5,8.5):FVector(59.,-3.,2.),Extension);
    Wrist+=FVector(-1.4,-1.,2.1)*Kick;
    Wrist+=FVector(-8.,-6.,-17.)*Settle;
    Guide={-.1,-1.,-.67+.26*Extension};
   }
  }else if(Right){
   if(Prop==0){
    // Separate a gathered pose, high arc, release tangent and cross-body
    // follow-through. Recovery never rewinds the hand to its loaded pose.
    const FVector Ready=Bend({25.,31.,-5.},{14.,35.,17.},{-17.,35.,25.},Ease(.0,.98,D));
    const double F=Ease(.0,.162,After);
    Wrist=Bend(Ready,{13.,40.,55.},{55.,18.,19.},Travel);
    Wrist+=FVector(6.,-4.,-7.)*sin(Travel*UE_DOUBLE_PI)*Travel;
    Wrist=Bend(Wrist,{52.,-6.,4.},{28.,-15.,-21.},F);
    Wrist=FMath::Lerp(Wrist,FVector(15.,29.,-36.),Ease(.16,.44,After));
    Guide=FMath::Lerp(FVector(-.5,1.,-.94),FVector(-.92,1.,-.32),D);
    Guide=FMath::Lerp(Guide,FVector(.14,1.,-.43),Travel);
    Guide=FMath::Lerp(Guide,FVector(-.42,.94,-.91),F);
    const double Unwind=Ease(.05,.42,After);
    Wrist+=FVector(-2.5,2.,-2.)*D*(1.-Travel)+FVector(-3.,-4.,-4.)*F*(1.-Unwind);
    Guide+=FVector(-.15,-.12,.42)*D*(1.-F);
   }else{
    const FVector Ready=FMath::Lerp(FVector(23.,41.,-13.),FVector(-20.,57.,7.),D);
    Wrist=Bend(Ready,{19.,66.,14.},{53.,21.,7.},Travel);
    Wrist=Bend(Wrist,{51.,-4.,-1.},{25.,-14.,-10.},Ease(0.,.14,After));
    Wrist=FMath::Lerp(Wrist,FVector(17.,29.,-34.),Ease(.14,.4,After));
    Wrist=FMath::Lerp(Wrist,FVector(40.-17.*Pull,33.+6.*Pull,3.-16.*Pull),Catch);
    Guide={-.6+.6*Travel,1.,-.66};
   }
  }else{
   // Counterbalance with the free arm, then fold the elbow back in.
   Wrist=FMath::Lerp(FVector(19.,-35.,-29.),FVector(48.,-21.,-3.),D);
   Wrist=Bend(Wrist,{26.,-32.,-9.},{6.,-37.,-25.},Ease(0.,.84,Travel));
   Wrist+=FVector(-4.,4.,-9.)*Settle;
   Guide={-.73,-.88,-.7};
  }
  Goal=FMath::Lerp(Goal,Pivot+Direction.RotateVector(Wrist),Blend);
  Pole=FMath::Lerp(Pole.GetSafeNormal(),Direction.RotateVector(Guide.GetSafeNormal()),Blend);
 }
};
