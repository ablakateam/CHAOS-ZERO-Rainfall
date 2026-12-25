// Inside Collapse.cpp's private namespace, after FindSupport.
// Use the production component sweep, with its current orientation and hulls.
// A support distance is censored when the high endpoint already overlaps.
struct FFragmentTrace41
{
 AZeroRunner& G;
 bool Enabled;
 FString Rows;
 explicit FFragmentTrace41(AZeroRunner& Owner):G(Owner),Enabled(Contact41::Record(Owner)){}
 ~FFragmentTrace41()
 {
  if(Enabled)Contact41::Append(G,TEXT("fragments41.csv"),
   TEXT("frame,engine,clock_s,id,actor,mesh,large,stage,room_proxy,surface,mass_kg,x,y,z,qx,qy,qz,qw,sx,sy,sz,vx,vy,vz,wx,wy,wz,probe,vertical_gap_cm,normal_gap_cm,nx,ny,nz,support_id,support_mesh,item\n"),Rows);
 }
 void Observe(UStaticMeshComponent* C,bool Large,const TCHAR* Stage,const FVector& V,const FVector& W,
              const FSurfaceHit* Surface=nullptr)
 {
  if(!Surface)Surface=G.AudioBodies.Find(C);
  const FTransform T=C->GetComponentTransform();
  const FVector P=T.GetLocation();
  constexpr double Lift=6.,Reach=10.;
  FHitResult Hit;
  const bool HitSupport=FindSupport(G,C,P+FVector::UpVector*Lift,P-FVector::UpVector*Reach,T.GetRotation(),Hit);
  const auto* Support=HitSupport?Hit.GetComponent():nullptr;
  const auto* Static=Cast<UStaticMeshComponent>(Support);
  const UStaticMesh* Shape=Static?Static->GetStaticMesh().Get():nullptr;
  const FVector Normal=HitSupport?FVector(Hit.ImpactNormal):FVector::ZeroVector;
  const double Gap=(Lift+Reach)*Hit.Time-Lift;
  const bool Resolved=HitSupport&&!Hit.bStartPenetrating&&Normal.Z>=.24;
  const FString Depth=Resolved?FString::Printf(TEXT("measured,%.7f,%.7f"),Gap,Gap*Normal.Z):
                      HitSupport?TEXT("censored,,"):TEXT("no_hit,,");
  Rows+=Contact41::Stamp(G)+FString::Printf(TEXT(",%u,%s,%s,%d,%s,%d,%d,%.5f"),C->GetUniqueID(),
   *GetNameSafe(C->GetOwner()),*GetNameSafe(C->GetStaticMesh()),int(Large),Stage,
   int(C->ComponentHasTag(TEXT("RoomProxy33"))),Surface?int(Surface->Surface):-1,
   Surface?double(Surface->Mass):-1.)+Contact41::Transform(T)+
   Contact41::XYZ(V)+Contact41::XYZ(W)+TEXT(",")+Depth+Contact41::XYZ(Normal)+
   FString::Printf(TEXT(",%u,%s,%d\n"),Support?Support->GetUniqueID():0u,*GetNameSafe(Shape),HitSupport?Hit.Item:-1);
 }
};

static void FragmentHit41(AZeroRunner& G,UPrimitiveComponent* C,UPrimitiveComponent* Other,
                          const FVector& Impulse,const FHitResult& Hit)
{
 if(!Contact41::Record(G)||!C)return;
 // Native notifications may precede the runner tick. The engine frame is
 // the exposure join key here. Do not silently offset these rows by one.
 FString Row=Contact41::Stamp(G)+FString::Printf(TEXT(",%u,%u,%d"),C->GetUniqueID(),
  Other?Other->GetUniqueID():0u,int(Other&&Other->IsSimulatingPhysics()))+
  Contact41::XYZ(Hit.ImpactPoint)+Contact41::XYZ(Hit.ImpactNormal)+Contact41::XYZ(Impulse)+TEXT("\n");
 Contact41::Append(G,TEXT("fragment_hits41.csv"),
  TEXT("prior_frame,engine,prior_clock_s,id,other_id,dynamic,x,y,z,nx,ny,nz,jx,jy,jz\n"),Row);
}
