// Included by ImpactPose.cpp. Keep the component on the gameplay capsule.
// Chaos owns the bodies, including the pelvis, in world space.
namespace NovaImpact
{
#if !UE_BUILD_SHIPPING
// Signed clearance from a capsule to the moving slab's oriented box.
// Minimize squared distance along the capsule axis, as in FirstBoxContact.
static double Clearance(const FRunnerImpact& S,FVector Center,FVector Half,double Radius)
{
 Center=S.Last.InverseTransformPositionNoScale(Center);
 Half=S.Last.InverseTransformVectorNoScale(Half);
 double Lo=-1.,Hi=1.;
 for(int I=0;I<16;++I){
  const double Mid=.5*(Lo+Hi);
  const FVector P=Center+Half*Mid;
  if((P-P.ComponentMax(-S.Extent).ComponentMin(S.Extent)).Dot(Half)>0.)Hi=Mid;
  else Lo=Mid;
 }
 const FVector P=Center+Half*(.5*(Lo+Hi));
 return (P-P.ComponentMax(-S.Extent).ComponentMin(S.Extent)).Size()-Radius;
}

static void Measure(AZeroRunner& G,FRunnerImpact& S,const FVector& Hip)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 const auto& Body=*G.NativeBody;
 if(S.Body.IsValid()&&!S.AtRest)S.Last=S.Body->GetComponentTransform();
 G.ImpactDrop=S.Origin.Z-Hip.Z;
 if(G.Test&&(G.Phase==16||G.Phase==22||G.Phase==30))
  G.Report+=FString::Printf(TEXT("Fall5 engine %llu phase %d age %.5f start_z %.5f hip_z %.5f ground_z %.5f drop %.5f actual_sim %d\n"),
    (unsigned long long)GFrameCounter,int(G.Phase),double(G.ImpactAge),S.Origin.Z,Hip.Z,S.Ground,
    double(G.ImpactDrop),int(Body.IsSimulatingPhysics(Rig7.Pelvis)));
 G.ImpactContacts=0;
 G.ImpactFloorError=0.;
 G.ImpactGuard40=S.Extent.GetMin()>0.&&(S.Body.IsValid()||S.AtRest);
 G.ImpactFace40=1.e6;
 for(const auto& Setup:Body.GetPhysicsAsset()->SkeletalBodySetups){
  const FName Name=Setup->BoneName;
  const FTransform T=Body.GetBoneTransform(Name);
  NovaContact7::ForEach(*Setup,[&](const FKSphylElem& Shape){
   const FVector Center=T.TransformPosition(Shape.Center);
   const FVector Half=T.TransformVector(Shape.Rotation.Quaternion().GetAxisZ()*(.5*Shape.Length));
   const double Radius=Shape.Radius*T.GetScale3D().GetAbsMax();
   const FVector Low=Center+(Half.Z>0.?-Half:Half);
   // Sample support below this endpoint. A high ray can hit the side of
   // a tilted slab above an ankle. Use the same upward normal as Q.
   FHitResult Hit;
   const bool Floor=G.GetWorld()->LineTraceSingleByObjectType(Hit,Low,Low-FVector(0.,0.,240.),
     FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,&G));
   const double Ground=Floor&&!Hit.bStartPenetrating&&Hit.ImpactNormal.Z>.4?
     FMath::Max(0.,Hit.ImpactPoint.Z):S.Ground;
   const double Gap=Low.Z-Radius-Ground;
   if(FMath::Abs(Gap)<=1.65)++G.ImpactContacts;
   G.ImpactFloorError=FMath::Max(G.ImpactFloorError,-Gap);
   if(G.ImpactGuard40&&(Name==Rig7.Pelvis||Name==Rig7.ThighL||Name==Rig7.ThighR||Name==Rig7.CalfL||Name==Rig7.CalfR||
                        Name==Rig7.FootL||Name==Rig7.FootR))
    G.ImpactFace40=FMath::Min(G.ImpactFace40,Clearance(S,Center,Half,Radius));
  });
 }
 if(G.ImpactGuard40&&Hip.Z<S.Ground+35.){
  ++G.ImpactSamples40;
  G.ImpactMinimum40=FMath::Min(G.ImpactMinimum40,G.ImpactFace40);
 }
 const auto Thigh=[&](int I){if(G.NovaBody6)return (Body.GetBoneLocation(I==2?"calf_l":"calf_r")-Body.GetBoneLocation(I==2?"thigh_l":"thigh_r")).GetSafeNormal();const auto& C=BodyFall::Chains[I];return (Body.GetBoneLocation(C[1])-Body.GetBoneLocation(C[0])).GetSafeNormal();};
 G.ImpactSpread40=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Thigh(2).Dot(Thigh(3)),-1.,1.)));
 for(int I=0;I<2;++I)
  G.ImpactMotion=FMath::Max(G.ImpactMotion,FVector::Distance(Body.GetBoneLocation(G.NovaBody6?(I?FName("hand_r"):FName("hand_l")):FName(BodyFall::Chains[I][2])),S.Limbs[I].End.Initial));
 Contact41::Pose(G,S.Last,S.Extent,TEXT("native"),G.ImpactAge+S.Remainder41,-1.,Hip,Hip,0.);
}
#endif

// Read the published blend, after the physics step and before the results camera.
static void Published(AZeroRunner& G)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 if(!G.Crushed||!G.ImpactState.IsValid())return;
 auto& S=*G.ImpactState;
 const auto& Body=*G.NativeBody;
#if UE_BUILD_DEVELOPMENT
 // Check final publication inside the tick, before any bone measurements.
 // An empty pose would turn the slab gap into a distance to world origin.
 // Leave the actual queries in place and fail the capture on any bad sample.
 if(G.Test||G.Capture||G.Demo){
  const auto* SourceMesh5=G.Source5?G.Source5->GetMesh():nullptr;
  const int32 DriverEnd5=SourceMesh5?int32(SourceMesh5->PrimaryComponentTick.GetActualEndTickGroup().GetValue()):-1;
  const int32 BodyEnd5=int32(Body.PrimaryComponentTick.GetActualEndTickGroup().GetValue());
  const int32 Required5=Body.GetSkeletalMeshAsset()->GetRefSkeleton().GetNum();
  const int32 Poses5=Body.GetNumComponentSpaceTransforms();
  if(DriverEnd5>int32(TG_PrePhysics)||BodyEnd5>int32(TG_PrePhysics)||Poses5<=0||
     Poses5!=Required5||Body.GetBoneVisibilityStates().Num()!=Required5){
   if(!G.Report.Contains(TEXT("FAIL Nova5 invalid published pose")))
    G.Report+=TEXT("FAIL Nova5 invalid published pose or tick ordering. Inspect session log.\n");
   ++G.Failures;
   UE_LOG(LogTemp,Error,TEXT("Nova5 invalid published pose engine %llu sourceEnd %d bodyEnd %d transforms %d visibility %d expected %d"),
      (unsigned long long)GFrameCounter,DriverEnd5,BodyEnd5,Poses5,Body.GetBoneVisibilityStates().Num(),Required5);
  }
 }
#endif
 const auto Hip=Body.GetBoneLocation(Rig7.Pelvis);
 const auto Up=FVector::UpVector;
 for(int I=0;I<2;++I)S.Targets[I]=Body.GetBoneLocation(G.NovaBody6?(I?FName("hand_r"):FName("hand_l")):FName(BodyFall::Chains[I][2]))+Up*5.;
 S.Targets[2]=Body.GetBoneLocation(Rig7.Head)+Up*9.;
 S.Targets[3]=Body.GetBoneLocation(Rig7.Chest)+Up*14.;
 S.Focus=FMath::Lerp(S.Focus,FMath::Lerp(Hip,S.Targets[2],.49),1.-FMath::Exp(-14.*G.GetWorld()->GetDeltaSeconds()));
 UpdateImpactLight(G,S);
 G.Finale5.Published(G);
 if(!G.NovaBody6)PonyFloor5::Publish(G);
#if !UE_BUILD_SHIPPING
 if(G.Test||G.Capture||G.Demo)Measure(G,S,Hip);
#endif
}

static void Blend(AZeroRunner& G,float Dt)
{
 // UWorld restores the project step at frame start. Resolve short stacks
 // of colliding slabs in smaller steps during the initial fall only.
 if(G.ImpactAge<1.5f){
  if(auto* Scene=G.GetWorld()->GetPhysicsScene())if(auto* Solver=Scene->GetSolver()){
   Solver->SetMaxDeltaTime_External(1.f/240.f);
   Solver->SetMaxSubSteps_External(22);
  }
 }
 if((!G.Finale5.Active||Dt==0.f)&&G.ImpactAge-Dt<.06f)
  G.NativeBody->SetAllBodiesPhysicsBlendWeight(FMath::Lerp(.94f,1.f,FMath::SmoothStep(0.f,.06f,G.ImpactAge)));
}

static void Begin(AZeroRunner& G,FRunnerImpact& S,const FVector& Velocity)
{
 const auto& Rig7=NovaContact7::Names(G.NovaBody6!=nullptr);
 auto& Body=*G.NativeBody;
 for(int I=0;I<2;++I)S.Targets[I]=S.Limbs[I].End.Initial=Body.GetBoneLocation(G.NovaBody6?(I?FName("hand_r"):FName("hand_l")):FName(BodyFall::Chains[I][2]));
 S.Targets[2]=Body.GetBoneLocation(Rig7.Head);
 S.Targets[3]=S.Focus;
 Body.PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::ComponentTransformIsKinematic;
 Body.SetCollisionProfileName(TEXT("Ragdoll"));
 Body.SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 Body.UpdateKinematicBonesToAnim(Body.GetComponentSpaceTransforms(),ETeleportType::TeleportPhysics,
                                 false,EAllowKinematicDeferral::DisallowDeferral);
 // Resolve the heavy slab against the lighter articulated limbs locally.
 Body.ForEachBodyBelow(NAME_None,true,false,[](FBodyInstance* B){
  B->SetPositionSolverIterationCount(96);
  B->SetVelocitySolverIterationCount(12);
  B->SetOverrideIterationCounts(true);
 });
 if(G.NovaBody6){
  // Collision channels and joint profiles are independent. Use the
  // authored ragdoll drives on every joint that has this profile.
  // The default elbow orientation motor would hold both hands in air.
  Body.SetConstraintProfileForAll(TEXT("Ragdoll"),false);
 }else{
 // PA_Nova40 built its joint Y from right to left. The authored signs
 // bend the knee toward the toes. Rebase from the template on every retry.
 const auto Rebase=[&](FName Bone,double Degrees){
  if(auto* Joint=Body.FindConstraintInstance(Bone)){
   const auto* Template=Body.GetPhysicsAsset()->ConstraintSetup[Body.FindConstraintIndex(Bone)].Get();
   auto Frame=Template->DefaultInstance.GetRefFrame(EConstraintFrame::Frame2);
   const FQuat Shift(FVector::RightVector,FMath::DegreesToRadians(Degrees));
   Frame.SetRotation((Frame.GetRotation()*Shift).GetNormalized());
   Joint->SetRefFrame(EConstraintFrame::Frame2,Frame);
  }
 };
 for(const FName Hip:{FName("leg_l"),FName("leg_r")}){
  Rebase(Hip,40.); // -20 to +20
  Body.SetAngularLimits(Hip,26.f,24.f,39.f);
 }
 for(const FName Knee:{FName("knee_l"),FName("knee_r")})Rebase(Knee,-114.); // +57 to -57
 // Give the forefoot room to roll under an oblique load when the heel
 // is trapped against the road. Preserve the authored twist and pitch.
 for(const FName Ankle:{FName("ankle_l"),FName("ankle_r")})Body.SetAngularLimits(Ankle,23.f,15.f,33.f);
 }
 Body.SetAllBodiesSimulatePhysics(true);
 if(G.NovaBody6&&G.Body12)G.Body12->Ease(Body,0);
 Blend(G,0.f);
 // The capsule sweep also fires for query-only debris in runout. Supply a
 // bounded lateral kick once, then let the live slab and street resolve contact.
 const double Speed=FMath::Min(1150.,Velocity.Size());
 const double Kick=S.Body.IsValid()&&S.Body->IsSimulatingPhysics()?.56*Speed:Speed;
 // A falling plate drives down. Horizontal runout follows the incoming
 // tangential speed, not the full vertical impact speed.
 const double Lateral5=G.Finale5.Nonlethal?.285*Kick:G.Finale5.Active?FMath::Min(Kick,.9*Velocity.Size2D()+.15*Kick):Kick;
 Body.SetAllPhysicsLinearVelocity(S.Axis*(.41*Lateral5)+Velocity.GetClampedToMaxSize(1150.)*.15);
 Body.AddImpulse(S.Axis*(.24*Lateral5),Rig7.Chest,true);
 Body.WakeAllRigidBodies();
 G.Finale5.DriveBody(G);
 S.NativePublished=Body.RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(&G,[&G](){Published(G);}));
}
}

void AZeroRunner::ResetNativeImpact()
{
 if(!NativeBody||!ImpactState.IsValid())return;
 if(!NovaBody6)PonyFloor5::Clear(*NativeBody);
 NativeBody->UnregisterOnBoneTransformsFinalizedDelegate(ImpactState->NativePublished);
 NativeBody->SetAllBodiesPhysicsBlendWeight(0.f);
 NativeBody->SetAllBodiesSimulatePhysics(false);
 if(NovaBody6)NativeBody->SetConstraintProfileForAll(NAME_None,true);
 NativeBody->SetCollisionProfileName(TEXT("NoCollision"));
 NativeBody->PhysicsTransformUpdateMode=EPhysicsTransformUpdateMode::SimulationUpatesComponentTransform;
}
