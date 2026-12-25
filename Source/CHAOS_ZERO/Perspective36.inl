// First-person wrist curves. Work in eye space, then solve the same
// two-link arms and individual glove joints used by the world animation.
// The handover clock comes from the active gesture, even during a swap.
if(Immersive){
 const bool Right=i!=0;
 const double Raise=FMath::Max(Act,double(Shoulder));
 const double Windup=Ease(.01,.97,HeldDraw);
 const double FollowThrough=Ease(.0,.16,After);
 const double SettleHand=Ease(.13,.41,After);
 const double Pulse=Act*Ease(0.,.07,After)*(1.-Ease(.07,.29,After));
 // Step samples the existing world-space prop transform at release. Blend
 // back into that exact keyframe, then unwind the correction after release.
 const double Handoff37=Act*Ease(.18,.97,U)*(1.-Ease(.0,.23,After));
 FVector LocalHand;
 if(Paired){
  if(!Right){
   const FVector Low=Presented==1?FVector(50.,-7.,-18.):FVector(52.,2.,-13.);
   const FVector High=Presented==1?FVector(51.,-6.,-8.):FVector(54.,-4.,1.);
   LocalHand=FMath::Lerp(Low,High,Raise);
   LocalHand+=FVector(-2.,-1.,3.)*Pulse;
   LocalHand+=FVector(-4.,-3.,-8.)*(Act*SettleHand);
  }else{
   const FVector Low=FMath::Lerp(FVector(33.,20.,-19.),FVector(29.,22.,-22.),Handoff37);
   // Keep the secondary prop in the lower right quadrant. Its visible
   // radius is much larger than the little contact on the second glove.
   const FVector High=Presented==1?
     Bend({34.,16.,-14.},{31.,17.,-12.},{27.,17.,-10.},Windup):
     Bend({36.,22.,-17.},{33.,22.,-15.},{31.,21.,-13.},Windup);
   const FVector Contact37=Presented==1?
     Bend({32.,15.,-14.},{27.,16.,-11.},{20.,14.,-10.},Windup):
     Bend({34.,24.,-19.},{29.,25.,-17.},{24.,24.,-14.},Windup);
   LocalHand=FMath::Lerp(Low,FMath::Lerp(High,Contact37,Handoff37),Raise);
   LocalHand+=FVector(-4.,6.,2.)*Pulse;
   LocalHand=FMath::Lerp(LocalHand,Low,Act*SettleHand);
  }
 }else if(!Right){
  // The balancing hand lifts into the bottom corner of the view.
  LocalHand=FMath::Lerp(FVector(33.,-23.,-20.),FVector(37.,-19.,-16.),Raise);
  LocalHand=FMath::Lerp(LocalHand,FVector(22.,-27.,-28.),Sweep);
 }else{
  const FVector Low=Orbit?FVector(46.,7.,-13.):FVector(43.,17.,-16.);
  const FVector Ready=Orbit?FVector(44.,9.,-16.):FVector(38.,16.,-13.);
  const FVector High=Orbit?FVector(32.,9.,-10.):FVector(32.,18.,-7.);
  const FVector Loaded=FMath::Lerp(Ready,High,Windup);
  const FVector Passage=Orbit?FVector(33.,28.,-7.):FVector(28.,25.,6.);
  const FVector Open=Orbit?FVector(42.,5.,-10.):FVector(43.,8.,-6.);
  FVector Swing36=Bend(Loaded,Passage,Open,Reach);
  Swing36=Bend(Swing36,{44.,1.,-11.},{32.,-5.,-21.},FollowThrough);
  Swing36=FMath::Lerp(Swing36,Low,SettleHand);
  LocalHand=FMath::Lerp(FMath::Lerp(Low,Loaded,Raise),Swing36,Act);
  if(Orbit)LocalHand=FMath::Lerp(LocalHand,FVector(36.-8.*CatchPull,14.,-11.-6.*CatchPull),Gather);
 }
 if(Right&&Presented==0)LocalHand.Z-=2.2*Raise;
 if(Right&&Presented==0&&GestureTool==0&&!Preparing&&!StillHeld){
  // The empty glove drops below the frame before returning with another prop.
  LocalHand.Z-=37.*Ease(.12,.41,After)*(1.-Ease(.565,.81,After));
 }
 if(Presented==1&&!Right){
  LocalHand.Y-=5.+18.*Exchange;
  LocalHand.X+=4.*Exchange;
  LocalHand.Z-=9.*Exchange;
 }
 const double Drift=(1.-.8*Raise)*(1.-Exchange);
 LocalHand.X+=Drift*(.85*Bob-.74*BodyInertia.X);
 LocalHand.Y+=Drift*(.52*sin(Stride*.5)*Pace-.6*BodyInertia.Y);
 LocalHand.Z+=Drift*(.44*Breath+.61*Bob-1.3*Pace)-3.8*Land-18.*Exchange;
 LocalHand+=FMath::Lerp(FVector(-1.5,Side*1.35,-3.25),FVector(-5.,Side*3.,-7.),Handoff37)*Obstruction36;
 HandGoal=CourierView::Lens(*this)+Look.RotateVector(LocalHand);
 // When the player looks at the boots, keep the forearms away from the
 // sternum rather than pulling both hands through the torso.
 const double Glance=Ease(29.,78.,-Look.Pitch)*(1.-.78*Raise);
 const FVector SidePose=GetActorLocation()+Y.RotateVector({39.,Side*29.,18.-17.*Exchange});
 HandGoal=FMath::Lerp(HandGoal,SidePose,Glance);
 ArmGuide=Y.RotateVector({-.49,Side*(.84+.12*Raise),-.93+.19*Windup});
}
