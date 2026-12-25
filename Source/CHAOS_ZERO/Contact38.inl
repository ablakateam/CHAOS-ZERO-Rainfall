 // Pose-space corrections. The shell below supplies a continuous starting
 // pose. The bake solves on weighted skin against the asset triangles.
 // Never select by frame number, game clock, camera or test sequence.
 FVector Grasp39(int Side,int Profile,const FQuat& FrameQ,const FVector& Centre,
                 double Strength,FVector Adjacent=FVector::ZeroVector) const
 {
  if(Strength<.001||Profile<0||Profile>5)return FVector::ZeroVector;
  struct FGraspAnchor39
  {
   int Kind;
   double Points[18]; // five landmarks plus a second surface reference
   double Delta[18];  // five MCP/PIP/splay triples and a wrist offset
  };
  static constexpr FGraspAnchor39 Anchors[]={
   #include "Grasp39.inl"
  };
  static const FName Joints[2][5][3]={
   {{"index_base_l","index_mid_l","index_pad_l"},{"middle_base_l","middle_mid_l","middle_pad_l"},
    {"ring_base_l","ring_mid_l","ring_pad_l"},{"little_base_l","little_mid_l","little_pad_l"},
    {"thumb_base_l","thumb_mid_l","thumb_pad_l"}},
   {{"index_base_r","index_mid_r","index_pad_r"},{"middle_base_r","middle_mid_r","middle_pad_r"},
    {"ring_base_r","ring_mid_r","ring_pad_r"},{"little_base_r","little_mid_r","little_pad_r"},
    {"thumb_base_r","thumb_mid_r","thumb_pad_r"}}};
  const auto& Bones=Joints[Side];
  FVector A[5],M[5],T[5];
  for(int D=0;D<5;++D){
   A[D]=Point(Bones[D][0]);M[D]=Point(Bones[D][1]);T[D]=Point(Bones[D][2]);
  }
  const FVector Palm=Point(Side?"palm_r":"palm_l");
  FVector Samples[]={Palm,T[0],T[1],T[2],T[4],Adjacent};
  for(int J=0;J<5;++J)Samples[J]=FrameQ.UnrotateVector(Samples[J]-Centre);
  double Correction[18]={},Total=0.;
  for(const FGraspAnchor39& Anchor:Anchors){
   if(Anchor.Kind!=Profile)continue;
   double Error=0.;
   for(int J=0;J<6;++J){
    const double* V=Anchor.Points+3*J;
    Error+=FVector::DistSquared(Samples[J],FVector(V[0],V[1],V[2]));
   }
   Error*=.2;
   if(Error>=1.44)continue;
   const double Weight=FMath::Square((1.-Error/1.44)/(Error+.016));
   Total+=Weight;
   for(int J=0;J<18;++J)Correction[J]+=Weight*Anchor.Delta[J];
  }
  if(Total<.00001)return FVector::ZeroVector;
  // Compact support fades out of the sampled pose neighbourhood. The
  // normalized sum cannot extrapolate beyond a baked joint limit.
  for(double& Value:Correction)Value*=Strength/FMath::Max(.85,Total);
  const FVector F=(A[1]-Palm).GetSafeNormal();
  const FVector N=(F^(A[0]-A[3])).GetSafeNormal()*(Side?1.:-1.);
  const FVector GripPoint=Point(Side?"grip_r":"grip_l");
  for(int D=0;D<5;++D){
   const FVector U=(M[D]-A[D]).GetSafeNormal(),V=(T[D]-M[D]).GetSafeNormal();
   const FVector Axis=D==4?((T[D]-A[D])^(GripPoint-A[D])).GetSafeNormal():
                           ((F*.72+U*.28)^N).GetSafeNormal();
   FVector Natural=U^V;
   if(Natural.Dot(Axis)<0.)Natural=-Natural;
   const FVector Hinge=(Axis+Natural*.42).GetSafeNormal();
   const FVector Lateral=(Axis^U).GetSafeNormal();
   if(Axis.IsNearlyZero()||Lateral.IsNearlyZero()||Hinge.IsNearlyZero())continue;
   const double* C=Correction+3*D;
   // Rotate distal first in the uncorrected world frame. The parent
   // then carries both the hinge and its terminal landmark as a unit.
   TurnBone(Bones[D][1],FQuat(Hinge,FMath::DegreesToRadians(C[1])));
   TurnBone(Bones[D][0],FQuat(Lateral,FMath::DegreesToRadians(C[2]))*
                         FQuat(Axis,FMath::DegreesToRadians(C[0])));
  }
  return FrameQ.RotateVector(FVector(Correction[15],Correction[16],Correction[17]));
 }

 // Small rest correction measured on the skinned stone poses. Apply after
 // fitting so the shell solver cannot undo the relaxation. Only the thumb
 // needs the first-person correction. Keep the other pads supporting it.
 void RelaxStone38(bool FirstPerson38,double Weight38) const
 {
  if(Weight38<.001)return;
  const auto Relax38=[&](FName Base38,FName Mid38,FVector Axis38,double Degrees38){
   if(Axis38.IsNearlyZero())return;
   const double Radians38=FMath::DegreesToRadians(Degrees38*Weight38);
   TurnBone(Base38,FQuat(Axis38,Radians38));
   TurnBone(Mid38,FQuat(Axis38,.34*Radians38));
  };
  if(FirstPerson38){
   const FVector A38=Point("thumb_base_r");
   const FVector Axis38=((Point("thumb_pad_r")-A38)^(Point("grip_r")-A38)).GetSafeNormal();
   Relax38("thumb_base_r","thumb_mid_r",Axis38,-8.);
  }else{
   const FVector Forward38=Point("middle_base_r")-Point("palm_r");
   const FVector Inside38=Forward38^(Point("index_base_r")-Point("little_base_r"));
   const FVector Axis38=(Forward38^Inside38).GetSafeNormal();
   Relax38("index_base_r","index_mid_r",Axis38,-3.);
   Relax38("middle_base_r","middle_mid_r",Axis38,-3.);
  }
 }

 // The exported finger pads are landmarks on rigid links. The two weighted
 // joints drive the mesh. Solve a coupled hinge against a local contact shell
 // in cm. Diagnostics independently skin the FBX and query its triangles.
 void FitPads38(int Side,int Profile,const FQuat& FrameQ,const FVector& Centre,double Strength) const
 {
  if(Strength<.001||Profile<0||Profile>5)return;
  static const FName Joints38[2][5][3]={
   {{"index_base_l","index_mid_l","index_pad_l"},{"middle_base_l","middle_mid_l","middle_pad_l"},
    {"ring_base_l","ring_mid_l","ring_pad_l"},{"little_base_l","little_mid_l","little_pad_l"},
    {"thumb_base_l","thumb_mid_l","thumb_pad_l"}},
   {{"index_base_r","index_mid_r","index_pad_r"},{"middle_base_r","middle_mid_r","middle_pad_r"},
    {"ring_base_r","ring_mid_r","ring_pad_r"},{"little_base_r","little_mid_r","little_pad_r"},
    {"thumb_base_r","thumb_mid_r","thumb_pad_r"}}};
  const auto& Bones=Joints38[Side];
  const FVector Forward=(Point(Bones[1][0])-Point(Side?"palm_r":"palm_l")).GetSafeNormal();
  const FVector Inside=(Forward^(Point(Bones[0][0])-Point(Bones[3][0]))).GetSafeNormal()*(Side?1.:-1.);
  const FVector Curl=(Forward^Inside).GetSafeNormal();
  if(Curl.IsNearlyZero())return;
  const auto Shell=[Profile](FVector P){
   const double X=P.X,Y=P.Y,Z=P.Z;
   const auto Round=[](double U,double V,double W=0.){return FMath::Sqrt(U*U+V*V+W*W)-1.;};
   switch(Profile){
    case 0:return 5.*Round(X/5.44,Y/4.85,Z/4.65);
    case 1:return 2.3*Round((X+8.12)/1.85,(Y-.23)/2.76);
    case 2:return 3.27*Round(X/3.4,Y/3.18);
    case 3:return 2.5*Round((X-.74*(Y+19.6))*.81/3.,Z/2.13);
    case 4:return Y-4.19;
    default:return 5.7*Round(X/5.83,Y/5.83,Z/5.6);
   }
  };
  // Keep each finger on its original side of the centreline. An unconstrained
  // nearest solution can snap between opposite sides of a curved handle.
  static constexpr double Lower[6][5]={
   {-13,-15,-17,-11,-17},{-12,-28,-35,-20,-12},{-9,-26,-35,-22,-12},
   {-7,-29,-28,-15,-13},{-13,-18,-12,-13,-12},{-12,-12,-12,-6,-17}};
  static constexpr double Upper[6][5]={
   {7,6,5,3,9},{15,-5,-10,6,17},{16,-4,-10,5,18},
   {11,-8,-5,3,14},{8,3,1,4,10},{7,6,5,5,9}};
  static constexpr double Soft[6][5]={
   {.73,.58,.75,.70,.91},{.72,.60,1.03,.59,.40},{.835,.66,1.30,.72,.44},
   {.93,.87,1.00,.77,.75},{.83,.87,.94,.70,.80},{.50,.29,.33,.41,.31}};
  for(int D=0;D<5;++D){
   const auto& Digit=Bones[D];
   const FVector Base=Point(Digit[0]),Mid=Point(Digit[1]),Tip=Point(Digit[2]);
   const FVector Axis=D==4?((Tip-Base)^(Point(Side?"grip_r":"grip_l")-Base)).GetSafeNormal():Curl;
   if(Axis.IsNearlyZero()||!Local.IsValidIndex(Ref.FindBoneIndex(Digit[2])))continue;
   const FVector A=FrameQ.UnrotateVector(Base-Centre);
   const FVector First=FrameQ.UnrotateVector(Mid-Base),Second=FrameQ.UnrotateVector(Tip-Mid);
   const FVector Hinge=FrameQ.UnrotateVector(Axis);
   const double Radius=Soft[Profile][D];
   const auto Distance=[&](double Rad){
    const FVector Joint=A+FQuat(Hinge,Rad).RotateVector(First);
    const FVector End=Joint+FQuat(Hinge,1.34*Rad).RotateVector(Second);
    return FMath::Min3(Shell(Joint)-Radius,Shell((Joint+End)*.5)-Radius,Shell(End)-.79*Radius);
   };
   const double Low=FMath::DegreesToRadians(Lower[Profile][D]);
   const double High=FMath::DegreesToRadians(Upper[Profile][D]);
   double Theta=.5*(Low+High);
   // Damped one-dimensional IK. Bound each step and the total flexion.
   // No stretch, bone translation, contact-driven camera or depth change.
   for(int Iteration=0;Iteration<5;++Iteration){
    const double Gap=Distance(Theta);
    if(FMath::Abs(Gap)<.006)break;
    const double Grad=(Distance(Theta+.012)-Distance(Theta-.012))/.024;
    const double Step=FMath::Clamp(-Gap*Grad/(Grad*Grad+1.),-.124,.124);
    const double Next=FMath::Clamp(Theta+Step,Low,High);
    if(FMath::Abs(Next-Theta)<.0004)break;
    Theta=Next;
   }
   TurnBone(Digit[0],FQuat(Axis,Theta*Strength));
   TurnBone(Digit[1],FQuat(Axis,.34*Theta*Strength));
  }
 }
