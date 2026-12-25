// Last step of Plant, after both independent two-bone solves. Keep the
// ankle planted by swivelling about the hip-ankle line. During free swing
// there is also room to steer the whole leg about the vertical through
// its hip. Neither rotation alters flexion, limb lengths or pelvis pitch.
{
 const FVector Up6=FVector::UpVector;
 const FVector Forward6=Space.TransformVectorNoScale(FVector::YAxisVector).GetSafeNormal2D();
 const FVector Right6=FVector::CrossProduct(Up6,Forward6);
 const FCompactPoseBoneIndex H6[]={Index(TEXT("thigh_l")),Index(TEXT("thigh_r"))};
 const FCompactPoseBoneIndex K6[]={Index(TEXT("calf_l")),Index(TEXT("calf_r"))};
 const FCompactPoseBoneIndex F6[]={Index(TEXT("foot_l")),Index(TEXT("foot_r"))};
 const FCompactPoseBoneIndex T6[]={Index(TEXT("ball_l")),Index(TEXT("ball_r"))};
 for(int32 S6=0;S6<2;++S6)
  if(H6[S6].GetInt()<0||K6[S6].GetInt()<0||F6[S6].GetInt()<0||T6[S6].GetInt()<0)return;
 const FVector Knees6[]={World(K6[0]).GetLocation(),World(K6[1]).GetLocation()};
 const double Spread6=FVector::DotProduct(Knees6[1]-Knees6[0],Right6);
 if(OnFloor&&!Right6.IsNearlyZero()&&Spread6<6.){
  struct FArc6 {
   FVector Axis,Ray;
   FQuat Hip,Ankle;
   double Swivel=0.,Yaw=0.;
   FQuat Change(double Scale) const {
    return FQuat(FVector::UpVector,Yaw*Scale)*FQuat(Axis,Swivel*Scale);
   }
  } Arcs6[2];
  const auto Signed6=[](const FVector& A6,const FVector& B6,const FVector& N6){
   return FMath::Atan2(FVector::DotProduct(N6,FVector::CrossProduct(A6,B6)),FVector::DotProduct(A6,B6));
  };
  // Re-read the solved tread. The pre-IK gap does not indicate whether
  // an unlatched foot has already touched the surface.
  for(int32 J6=0;J6<int32(UE_ARRAY_COUNT(Joints));++J6){
   const auto Bind6=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Joints[J6]));
   Skin[J6]=Bind6.Inverse()*World(Index(Joints[J6]));
  }
  for(int32 S6=0;S6<2;++S6){
   FArc6& Arc6=Arcs6[S6];
   const FTransform Hip6=World(H6[S6]),Ankle6=World(F6[S6]);
   const FVector Origin6=Hip6.GetLocation(),Span6=Ankle6.GetLocation()-Origin6;
   const FVector Outside6=S6?Right6:-Right6;
   Arc6.Hip=Hip6.GetRotation();
   Arc6.Ankle=Ankle6.GetRotation();
   Arc6.Axis=Span6.GetSafeNormal();
   if(Arc6.Axis.IsNearlyZero())return;
   Arc6.Ray=Knees6[S6]-Origin6;
   const FVector Pole6=FVector::VectorPlaneProject(Arc6.Ray,Arc6.Axis);
   const FVector Aim6=FVector::VectorPlaneProject(World(T6[S6]).GetLocation()-Ankle6.GetLocation(),Arc6.Axis);
   const FVector Out6=FVector::VectorPlaneProject(Outside6,Arc6.Axis);
   if(Pole6.SizeSquared()>1.&&Aim6.SizeSquared()>.01&&Out6.SizeSquared()>.0001){
    const double Current6=Signed6(Aim6,Pole6,Arc6.Axis);
    const double Max6=FMath::DegreesToRadians(21.);
    Arc6.Swivel=FMath::Clamp(Signed6(Pole6,Out6,Arc6.Axis),-Max6,Max6);
    if(Arc6.Swivel*Current6>=0.){
     const double Budget6=FMath::Max(0.,FMath::DegreesToRadians(31.)-FMath::Abs(Current6));
     Arc6.Swivel=FMath::Clamp(Arc6.Swivel,-Budget6,Budget6);
    }
   }
   if(Feet[S6].Locked)continue;
   double Clearance6=DBL_MAX;
   for(int32 N6=S6?LeftCount:0;N6<(S6?Total:LeftCount);++N6){
    const auto& V6=Points[N6];
    FVector P6=FVector::ZeroVector;
    for(int32 J6=V6.First;J6<V6.First+V6.Count;++J6){
     const auto& W6=Weights[J6];
     P6+=Skin[W6.Joint].TransformPosition(FVector(V6.X,V6.Y,V6.Z))*W6.Weight;
    }
    // Guard nearby raised paving over the full potential horizontal sweep.
    double Floor6=0.;
    const double Radius6=FVector::Dist2D(P6,Origin6);
    for(const auto& Tile6:Ground)
     if(Tile6.Max.Z>Floor6&&Tile6.ExpandBy(Radius6).IsInsideOrOnXY(Origin6))Floor6=Tile6.Max.Z;
    Clearance6=FMath::Min(Clearance6,P6.Z-Floor6);
   }
   // Fade out over the last centimetres of descent. A short forward
   // lever with a far lateral ankle would whip the boot sideways.
   const double Leverage6=FMath::Abs(FVector::DotProduct(Arc6.Ray,Forward6))/FMath::Max(1.,Span6.Size2D());
   const double Free6=FMath::SmoothStep(.89,1.65,Clearance6)*FMath::SmoothStep(.18,.55,Leverage6);
   const double Limit6=FMath::DegreesToRadians(52.)*Free6;
   const FVector Steered6=Arc6.Change(1.).RotateVector(Arc6.Ray);
   Arc6.Yaw=FMath::Clamp(Signed6(Steered6,Outside6,Up6),-Limit6,Limit6);
  }
  // A quadratic onset avoids a step in the correction at six cm.
  const double Need6=Spread6 < -3.?1.5-Spread6:FMath::Square(6.-Spread6)/18.;
  double Lo6=0.,Hi6=1.;
  for(int32 Iter6=0;Iter6<9;++Iter6){
   const double T6a=.5*(Lo6+Hi6);
   const auto Delta6=[&](int32 S6){const auto& A6=Arcs6[S6];return A6.Change(T6a).RotateVector(A6.Ray)-A6.Ray;};
   if(FVector::DotProduct(Delta6(1)-Delta6(0),Right6)<Need6)Lo6=T6a;
   else Hi6=T6a;
  }
  for(int32 S6=0;S6<2;++S6){
   const auto& Arc6=Arcs6[S6];
   SetWorld(H6[S6],(Arc6.Change(Hi6)*Arc6.Hip).GetNormalized());
   // Undo swivel on the shoe. Only a free swing may turn its sole.
   SetWorld(F6[S6],(FQuat(Up6,Arc6.Yaw*Hi6)*Arc6.Ankle).GetNormalized());
  }
 }
}
