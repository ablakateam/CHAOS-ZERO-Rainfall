#include "Cycles41.inl"

// Preserve animation phase through speed changes. The provider cycles are in-place.
// Never advance simulation, move the capsule or change the input deadlines here.
struct FTravel41
{
 double BrakeDip=0.,SampleTime=0.,Lead=1.,Approach=0.,Launch=0.;
 double Mix=0.,Run=0.,Phase=0.,Travel=0.,Lift=0.,AirSeconds=0.;
 FVector Track[16];
 FVector Axis=FVector::ForwardVector;
 void Sample(AZeroRunner& G,const FRotator& Facing,FVector Velocity,bool Falling,double Dt)
 {
  SampleTime=Dt;
  const double Speed=Velocity.Size2D();
  FVector Direction=Facing.UnrotateVector(Velocity.GetSafeNormal2D());
  const double RunTarget=Ease(235.,530.,Speed);
  G.Run41=FMath::Lerp(G.Run41,RunTarget,1.-exp(-13.*Dt));
  G.Walk41=FMath::Lerp(G.Walk41,Ease(12.,125.,Speed),1.-exp(-(Speed>25.?13.:18.)*Dt));
  // A lateral reversal passes through the existing weight-bearing foot.
  // Never reflect both ankle targets across the capsule in one exposure.
  if(Speed>12.){
   const bool Brake=FMath::Abs(Direction.Y)>.8&&G.Axis41.Dot(Direction)<.95&&G.Walk41>.18;
   if(Brake){
    G.Axis41+=(Direction-G.Axis41).GetClampedToMaxSize(10.*Dt);
    if(G.Axis41.Dot(Direction)<.05)for(int j=0;j<2;j++){
     if(G.LastFoot41[j].Z<12.5&&!G.Planted41[j]){
      G.Plant41[j]=G.GetActorLocation()-Velocity*Dt+Facing.RotateVector(G.LastFoot41[j]);
      G.Planted41[j]=true;
     }
    }
   }else G.Axis41=Direction;
  }
  Axis=G.Axis41;
  Mix=G.Walk41;Run=G.Run41;
  // Each cycle covers two steps. Match the contact portion to actual travel.
  Travel=FMath::Lerp(FMath::Clamp(112.+Speed*.23,114.,174.),FMath::Clamp(189.+Speed*.245,222.,350.),RunTarget);
  G.Phase41=FMath::Fmod(G.Phase41+Dt*(Falling?.46:FMath::Min(2.06,Speed/Travel)),1.);
  if(Falling&&!G.Flight41){
   // Match the actual front foot when leaving a surface.
   G.Lead41=(G.LastFoot41[1]-G.LastFoot41[0]).Dot(Axis)>0.?1:0;
   G.AirTime41=0.;
  }
  Lead=G.Lead41?1.:-1.;
  Launch=Falling&&Velocity.Z>0.?1.-Ease(.0,.135,G.AirTime41):0.;
  if(Falling)G.AirTime41+=Dt;
  AirSeconds=Falling?G.AirTime41:0.;
  if(G.Flight41&&!Falling)G.Phase41=G.Lead41?.512:.012;
  G.Flight41=Falling;
  Approach=Ease(190.,490.,-Velocity.Z);
  if(Falling){
   const double Goal=G.Lead41?.485:.985;
   const double Diff=FMath::FindDeltaAngleDegrees(G.Phase41*360.,Goal*360.)/360.;
   G.Phase41=FMath::Fmod(1.+G.Phase41+Diff*Approach,1.);
  }
  if(Speed>8.){
   if(G.Standing41){
    G.StepEntry41=0.;
    // Restart from the actually leading boot after settling at rest.
    if(!Falling&&G.Stop41>.38)G.Phase41=FMath::Fmod(.27+Dt*FMath::Min(2.06,Speed/Travel),1.);
   }
   G.StepEntry41+=Dt;G.Standing41=false;
   G.Stop41=0.;
  }else if(!Falling){
   if(!G.Standing41){
    G.BrakeSide41=G.LastFoot41[1].Z>G.LastFoot41[0].Z?1:0;
    for(int i=0;i<2;i++)G.SoleStart41[i]=G.LastFoot41[i];
   }
   G.Standing41=true;G.Stop41+=Dt;
   if(G.Stop41<.39){
    const int Plant=1-G.BrakeSide41;
    const double Overstride=FMath::Max(0.,G.SoleStart41[Plant].Size2D()-21.);
    BrakeDip=FMath::Min(5.,.43*Overstride)*(1.-Ease(.13,.32,G.Stop41));
   }
  }
  Phase=G.Phase41;
  const int I=FMath::FloorToInt(Phase*48.);
  for(int j=0;j<16;j++){
   auto Read=[&](const FVector (*Keys)[16]){
    return FMath::Lerp(Keys[I][j],Keys[(I+1)%48][j],Phase*48.-I);
   };
   Track[j]=FMath::Lerp(Read(Walking41),Read(Running41),Run);
  }
  G.Float41=FMath::Lerp(G.Float41,Falling?1.:0.,1.-exp(-(Falling?15.:19.)*Dt));
  Lift=G.Float41*(1.-.85*Approach);
 }
 FVector Hip(double Compression)const
 {
  FVector A(Track[0].X,Track[0].Y+2.*(1.-Run),Track[0].Z-96.-4.5);
  A.Z-=Run*1.5+3.4;
  A.Y+=2.1*cos(Phase*2.*UE_DOUBLE_PI+.9);
  return FMath::Lerp(FVector(-2.,0.,-4.8),A,Mix)+FVector(0.,0.,-7.1*Compression-BrakeDip);
 }
 void Foot(AZeroRunner& G,int Leg,FVector& Offset,FRotator& Turn,double /*ground*/,FRotator Facing)const
 {
  const double Sign=Leg?1.:-1.;
  const FVector Ankle=Track[4+7*Leg];
  const double T=FMath::Fmod(Phase+.5*Leg,1.);
  const double Start=Ease(0.,.21,G.StepEntry41);
  const double Lateral=Ease(.52,.88,1.-FMath::Abs(Axis.X));
  const double Span=FMath::Lerp(53.,32.,Lateral);
  const double Stance=FMath::Clamp(Span/Travel,.15,.49);
  const double Swing=FMath::Clamp((T-Stance)/(1.-Stance),0.,1.);
  const double Drive=Ease(0.,.97,Swing);
  const double Roll=Ease(.64*Stance,Stance,T)*(1.-Ease(.13,.68,Swing));
  Turn.Yaw=Sign*(7.-5.*Mix);
  Turn.Pitch=(-26.*Roll+10.*sin(Swing*UE_DOUBLE_PI)*Drive)*Mix;
  const double Height=sin(Swing*UE_DOUBLE_PI);
  const FVector Rest(Leg?-9.:8.,Sign*13.2,10.65);
  double Length=27.-T*Travel;
  if(T>Stance){
   Length=FMath::Lerp(-26.,27.,Drive)-(8.+15.*Run)*sin(2.*UE_DOUBLE_PI*Swing)*Height;
   Length=FMath::Lerp(Length,Ankle.X,.54*Height);
   // Reach forward before contact and sweep back at ground speed. Without
   // this the last low frames hit the floor while still advancing.
   Length=FMath::Lerp(Length,27.+(1.-T)*Travel,Ease(.80,.98,Swing));
  }
  const FVector Planned=Axis*Length+FVector(0.,Sign*(12.-4.5*Run),10.6+Height*(8.+Run*4.)
                                         +FMath::Clamp(Ankle.Z-26.,0.,29.)*Height*.31
                                         +8.*Roll*Ease(0.,.07,Swing));
  // Shuffle in two lanes. Give up reach before crossing the midline.
  // In late swing the foot is already descending. Carry its landing
  // target backward at ground speed instead of dragging the low toes.
  const double SideLength=FMath::Clamp(Length*Span/53.,-17.,17.);
  const double Reach=FMath::Lerp(SideLength,Span*.5+FMath::Min(8.,(1.-T)*Travel),Ease(.78,.965,Swing));
  const FVector SideStep(Sign*4.,Sign*22.+Axis.Y*Reach,Planned.Z);
  Offset=FMath::Lerp(Rest,FMath::Lerp(Planned,SideStep,Lateral),Start);
  if(G.StepEntry41<.23&&!G.Standing41){
   Offset.Z+=sin(Start*UE_DOUBLE_PI)*(Leg?7.:2.);
   if(Leg)Offset.Z+=3.6*Ease(0.,.055,G.StepEntry41)*(1.-Ease(.065,.155,G.StepEntry41));
   if(!Leg&&G.StepEntry41<=.105){
    if(!G.Planted41[0])G.Plant41[0]=G.GetActorLocation()-G.GetVelocity()*SampleTime+Facing.RotateVector(Rest);
    const FVector Early41=Facing.UnrotateVector(G.Plant41[0]-G.GetActorLocation());
    Offset.X=Early41.X;Offset.Y=Early41.Y;
    // The first load transfer has the same forefoot pivot as steady stance.
    Offset.X+=15.6-Turn.RotateVector({15.6,0.,-10.2}).X;
    G.Planted41[0]=true;
   }
  }
  if(G.Flight41){
   const bool Front=G.Lead41==Leg;
   const FVector Air(Front?29.:-25.,Sign*11.,Front?34.:27.);
   if(G.Standing41)Offset=Rest;
   Offset=FMath::Lerp(Offset,Air,Lift);
   Turn.Pitch=FMath::Lerp(Turn.Pitch,Front?-5.:-32.,Lift);
   Turn.Pitch-=Launch*(Front?7.:19.);
   Offset.Z-=Launch*(Front?3.:8.);
  }
  const FVector At=G.GetActorLocation();
  if(G.Standing41&&!G.Flight41){
   const double Time=G.Stop41-(G.BrakeSide41==Leg?0.:.18);
   const double Settle=Ease(.0,.21,Time);
   Offset=FMath::Lerp(G.SoleStart41[Leg],Rest,Settle);
   if(Time<=0.)Offset.Z=Rest.Z;
   Offset.Z+=10.*sin(Settle*UE_DOUBLE_PI);
   Turn.Pitch=0.;
   G.Planted41[Leg]=false;
  }else if(!G.Flight41&&Start>.93&&(T<=Stance||(G.Planted41[Leg]&&Swing<.055)||(Lateral>.9&&T>.975))){
   // A change of speed can shorten the parametric stance one tick early.
   // Finish the toe roll against the previous anchor instead of replanting.

   if(!G.Planted41[Leg]){
    G.Plant41[Leg]=At+Facing.RotateVector(Offset);
    G.Planted41[Leg]=true;
   }
   const FVector Local=Facing.UnrotateVector(G.Plant41[Leg]-At);
   Offset.X=Local.X;Offset.Y=Local.Y;
   // Rotate onto the forefoot while keeping the toe over its support.
   Offset.X+=15.6-Turn.RotateVector({15.6,0.,-10.2}).X;
   if(T<.975||Lateral<=.9)Offset.Z=10.6+FMath::Max(0.,-Length-20.)*.46+7.*Ease(.0,.055,Swing);
  }else if(Leg||G.StepEntry41>.105||G.Flight41)G.Planted41[Leg]=false;
  // On a quick lateral reversal the previous plant can be across
  // the new swing path. Let the unloaded boot catch up over the swing.
  if(Lateral>.9&&!G.Flight41&&!G.Planted41[Leg]&&!G.Standing41&&Start>.93&&Swing>.01){
   const FVector Delta41=Offset-G.LastFoot41[Leg];
   const FVector Step41=Delta41.GetClampedToMaxSize2D(345.*SampleTime);
   Offset.X=G.LastFoot41[Leg].X+Step41.X;
   Offset.Y=G.LastFoot41[Leg].Y+Step41.Y;
  }
  G.LastFoot41[Leg]=Offset;
 }
 void Arm(int Hand,FVector& Offset,FVector& Guide)const
 {
  const double Sign=Hand?1.:-1.;
  const FVector Relative=Track[8+7*Hand]-Track[6+7*Hand];
  const FVector Upper=Track[7+7*Hand]-Track[6+7*Hand];
  const FVector Rest(12.,Sign*10.,-41.);
  const FVector Driven(Relative.X*.84,Sign*FMath::Clamp(8.+Sign*Relative.Y*.48,-2.,14.),FMath::Max(-44.,Relative.Z-3.));
  Offset=FMath::Lerp(Rest,Driven,Mix);
  Guide=FVector(-.95,Sign*.42,-.85)+Upper.GetSafeNormal()*.45;
  const bool Front=Lead*Sign<0.;
  const FVector FloatArm=Front?FVector(34.,Sign*13.,-1.):FVector(-6.,Sign*19.,-32.);
  Offset=FMath::Lerp(Offset,FloatArm,Lift);
  Offset.Z-=Launch*(Front?4.:8.);
  const double RestArm=Lift*Ease(.20,.68,AirSeconds);
  Offset.Z-=RestArm*(Front?17.:8.);
  Offset.Y+=Sign*6.*RestArm;
  Guide=FMath::Lerp(Guide,FVector(-.7,Sign*.66,-.84),Lift);
 }
};
