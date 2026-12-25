// ImpactPose.cpp only. All pivot and skin measurements use the visual mesh.
namespace Contact41
{
static void Pose(AZeroRunner& G,const FTransform& Fragment,const FVector& Extent,const TCHAR* Stage,
                 double Time,double Horizon,const FVector& Before,const FVector& After,double Shift)
{
 if(!Record(G)||!G.Capture||!FParse::Param(FCommandLine::Get(),TEXT("ZeroPersona40")))return;
 auto* Skin=G.PresentedBody();
 auto* Mesh=Cast<USkeletalMesh>(Skin->GetSkinnedAsset());
 if(!Mesh)return;
 const auto& Ref=Mesh->GetRefSkeleton();
 auto Local=Ref.GetRefBonePose();
 BodyFall::FSkeleton Bind{Ref,Local,FTransform::Identity};
 FString Rows=Stamp(G)+FString::Printf(TEXT(",%s,%.8f,%.8f,%.6f"),Stage,Time,Horizon,Shift)+XYZ(Before)+XYZ(After)+
  Transform(Fragment)+XYZ(Extent)+TEXT("\n");
 Append(G,TEXT("entry41.csv"),TEXT("frame,engine,clock_s,stage,elapsed_s,forecast_s,adjustment_cm,pre_x,pre_y,pre_z,post_x,post_y,post_z,slab_x,slab_y,slab_z,qx,qy,qz,qw,sx,sy,sz,half_x,half_y,half_z\n"),Rows);
 const FString Prefix=Stamp(G)+TEXT(",");
 Rows.Reserve(17500);
 for(int I=0;I<Local.Num();++I){
  const FTransform Rest=Bind.World(I);
  const FTransform Current=Skin->GetBoneTransform(I);
  Rows+=Prefix+Ref.GetBoneName(I).ToString()+XYZ(Current.GetLocation())+Transform(Rest.Inverse()*Current)+TEXT("\n");
 }
 Append(G,TEXT("impact_skin41.csv"),TEXT("frame,engine,clock_s,bone,x,y,z,tx,ty,tz,qx,qy,qz,qw,sx,sy,sz\n"),Rows);
}

// After shifting the torso, keep each ankle and wrist in its original
// orientation and reach, preserving both segment lengths and the bend plane.
static void Brace(BodyFall::FSkeleton& B,double Weight,const FVector& Forward)
{
 using namespace BodyFall;
 FVector Roots[4],Mids[4],Tips[4];
 FQuat EndQ[4];
 for(int J=0;J<4;++J){
  Roots[J]=B.Point(Chains[J][0]);
  Mids[J]=B.Point(Chains[J][1]);
  const auto T=B.World(B.Ref.FindBoneIndex(Chains[J][2]));
  EndQ[J]=T.GetRotation();Tips[J]=T.GetLocation();
 }
 const int Hip=B.Ref.FindBoneIndex("hips31");
 const auto Parent=B.World(B.Ref.GetParentIndex(Hip));
 const FVector Up=FVector::UpVector;
 B.Bones[Hip].AddToTranslation(Parent.InverseTransformVector((-Up*16.-Forward*3.)*Weight));
 B.Swing("back31",FQuat(Up^Forward,.28*Weight));
 B.Swing("hood31",FQuat(Up^Forward,.12*Weight));
 for(int J=0;J<4;++J){
  const auto& Chain=Chains[J];
  const FVector Root=B.Point(Chain[0]);
  const double A=(Mids[J]-Roots[J]).Size(),D=(Tips[J]-Mids[J]).Size();
  const double Reach=FMath::Clamp((Tips[J]-Root).Size(),FMath::Abs(A-D)+.001,A+D-.001);
  const double Along=(A*A-D*D+Reach*Reach)/(2.*Reach);
  const FVector Dir=(Tips[J]-Root).GetSafeNormal();
  const FVector Original=(Tips[J]-Roots[J]).GetSafeNormal();
  FVector Pole=FVector::VectorPlaneProject(Mids[J]-Roots[J],Original);
  if(Pole.SizeSquared()<.25)Pole=J<2?-Forward:Forward;
  Pole=FVector::VectorPlaneProject(Pole,Dir).GetSafeNormal();
  B.Aim(Chain[0],Chain[1],Root+Dir*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along)));
  B.Aim(Chain[1],Chain[2],Tips[J]);
  B.Swing(Chain[2],EndQ[J]*B.World(B.Ref.FindBoneIndex(Chain[2])).GetRotation().Inverse());
 }
}

void Before(AZeroRunner& G,double Dt)
{
 if(G.NativeBody||G.Screen!=EScreen::Run||G.Crushed||G.InFirst()||G.Charging||G.Inspect||
    G.Release>0.f||G.Masonry.IsEmpty()||Dt<=0.||G.GetVelocity().Size()>115.||
    !G.GetCharacterMovement()->IsMovingOnGround())return;
 const auto* Mesh=Cast<USkeletalMesh>(G.BodyPose->GetSkinnedAsset());
 if(!Mesh||G.BodyPose->BoneSpaceTransforms.Num()!=Mesh->GetRefSkeleton().GetNum())return;
 const auto* Capsule=G.GetCapsuleComponent();
 const FVector P=G.GetActorLocation();
 constexpr double Lead=.165;
 double Earliest=1.e6;
 UStaticMeshComponent* Candidate=nullptr;
 FVector Half=FVector::ZeroVector;
 for(const auto& F:G.Masonry){
  if(!F.Large||F.Struck||!F.Model.IsValid())continue;
  auto* C=Cast<UStaticMeshComponent>(F.Model->GetRootComponent());
  if(!C||C->Bounds.Origin.Z<P.Z+40.||C->Bounds.Origin.Z>P.Z+700.||
     FVector::Dist2D(C->Bounds.Origin,P)>C->Bounds.SphereRadius+80.||
     C->GetStaticMesh()!=G.MeshFor(TEXT("Cube")))continue;
  const FVector V=C->GetPhysicsLinearVelocity(),W=C->GetPhysicsAngularVelocityInRadians();
  if(V.Z>=-250.||W.Size()>3.)continue;
  const auto Now=C->GetComponentTransform();
  const FVector Extent=C->GetStaticMesh()->GetBounds().BoxExtent*Now.GetScale3D().GetAbs();
  if(Extent.GetMax()<35.)continue;
  FTransform Future=Now;
  Future.AddToTranslation(V*Lead+FVector(0.,0.,.5*G.GetWorld()->GetGravityZ()*Lead*Lead));
  Future.SetRotation(Dynamics37::Rotate(Now.GetRotation(),W,Lead));
  double Fraction=0.;
  FVector Hit,Normal;
  const bool Imminent=Dynamics37::FirstBoxContact(P,P+G.GetVelocity()*Lead,Now,Future,Extent,
    Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight(),Fraction,Hit,Normal);
  const double When=Imminent?Lead*Fraction:1.;
  if(When<Earliest){Earliest=When;Candidate=C;Half=Extent;}
 }
 if(!Candidate)return;
 BodyFall::FSkeleton B{Mesh->GetRefSkeleton(),G.BodyPose->BoneSpaceTransforms,G.BodyPose->GetComponentTransform()};
 const FVector Start=B.Point("hips31");
 const double Weight=Respond(G)?1.-FMath::SmoothStep(0.,Lead,Earliest):0.;
 if(Weight>0.){
  Brace(B,Weight,G.GetActorForwardVector().GetSafeNormal2D());
  G.BodyPose->RefreshBoneTransforms();
 }
 Pose(G,Candidate->GetComponentTransform(),Half,Weight>0.?TEXT("anticipate"):TEXT("approach"),
  0.,Earliest<=Lead?Earliest:-1.,Start,B.Point("hips31"),0.);
}

void Touch(AZeroRunner& G,UStaticMeshComponent* Body,const FTransform& Prev,const FTransform& End,
           double Alpha,double Dt,const FVector& Point,const FVector& Velocity,bool Tail)
{
 if(!G.Crushed||!G.ImpactState.IsValid()||G.ImpactState->Body.Get()!=Body)return;
 auto& S=*G.ImpactState;
 const double Fraction=FMath::Clamp(Alpha,0.,1.);
 const FTransform At(FQuat::Slerp(Prev.GetRotation(),End.GetRotation(),Fraction),
  FMath::Lerp(Prev.GetLocation(),End.GetLocation(),Fraction),End.GetScale3D());
 if(Respond(G)){
  // Point is already at the sweep's time of impact. Inverting End here
  // used to lose all the fragment travel after contact in this interval.
  S.ContactLocal=At.InverseTransformPosition(Point);
  S.Remainder41=Dt*(1.-Fraction);
 }
 if(!Record(G))return;
 FString Row=Stamp(G)+FString::Printf(TEXT(",%u,%d,%.8f,%.9f,%.8f"),Body->GetUniqueID(),int(Tail),Dt,Fraction,
  double(G.Clock)-Dt*(1.-Fraction))+XYZ(Point)+XYZ(Velocity)+XYZ(End.TransformPosition(S.ContactLocal)-Point)+TEXT("\n");
 Append(G,TEXT("touch41.csv"),TEXT("frame,engine,clock_s,component,runout,dt_s,toi_fraction,toi_clock_s,x,y,z,vx,vy,vz,remaining_x,remaining_y,remaining_z\n"),Row);
}
}
