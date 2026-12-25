// Included inside Physics38's private namespace. Only the explicit test flag
// adds these disposable actors. Gameplay and the collection test are separate.
struct FSweep40
{
 static constexpr int N=12;
 static constexpr double Z=FloorZ+1500.;
 bool Enabled=false,Valid=false;
 int Hz=0,Hits=0,RestSamples=0;
 double LastDispatch=0.,MinDeck=0.,MinPair=0.,RestGap=0.,RestV=0.,RestW=0.;
 TWeakObjectPtr<UStaticMeshComponent> Body[N],Deck[N];
 TMap<const IPhysicsProxyBase*,int> Ids;
 FString Setup=TEXT("hz,id,lane,mu,static_mu,e,mass,ix,iy,iz,sx,sy,sz,complexity,boxes,convex,min_offset,max_offset,offset_multiplier,bounce_threshold\n");
 FString Samples=TEXT("hz,step,id,x,y,z,vx,vy,vz,wx,wy,wz,qx,qy,qz,qw,gap\n");
 FString Events=TEXT("hz,dispatch_s,solver_s,a,b,shape_a,shape_b,x,y,z,nx,ny,nz,jx,jy,jz,phi\n");

 static bool Upper(int K){return K>=8 && K%2!=0;}
 static int Lane(int K){return Upper(K)?K-1:K;}
 static FVector Origin(int K)
 {
  const int L=Lane(K);
  return FVector((L%3-1)*1200.,(L/3-1.5)*560.,Z);
 }
 void Register(FPhysScene_Chaos* Scene,UStaticMeshComponent* C,int Id)
 {
  // Match by opaque identity only. Never dereference event proxies.
  const auto* Proxies=Scene->GetOwnedPhysicsProxies(C);
  if(!Proxies||Proxies->Num()!=1){Valid=false;return;}
  Ids.Add((*Proxies)[0],Id);
 }
 void Collisions(const Chaos::FCollisionEventData& Batch)
 {
  const auto& Data=Batch.CollisionData;
  if(Data.TimeCreated<=LastDispatch)return;
  LastDispatch=Data.TimeCreated;
  for(const auto& Hit:Data.AllCollisionsArray){
   const int *A=Ids.Find(Hit.Proxy1),*B=Ids.Find(Hit.Proxy2);
   if(!A&&!B)continue;
   if(!A||!B||Hit.bProbe){Valid=false;continue;}
   const auto& P=Hit.Location;
   const auto& U=Hit.Normal;
   const auto& J=Hit.AccumulatedImpulse;
   ++Hits;
   // Preserve even sub-micro impulses. Fixed decimals erased four non-probe
   // contacts in the first holdout and invalidated the event audit.
   Events+=FString::Printf(TEXT("%d,%.9f,%.9f,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.8f,%.8f,%.8f,%.17g,%.17g,%.17g,%.17g\n"),
    Hz,LastDispatch,double(Hit.SolverTime),*A,*B,Hit.ShapeIndex1,Hit.ShapeIndex2,
    P.X,P.Y,P.Z-Z,U.X,U.Y,U.Z,J.X,J.Y,J.Z,double(Hit.PenetrationDepth));
  }
 }
 void Spawn(AZeroRunner& G,int Rate)
 {
  Hz=Rate;
  Hits=RestSamples=0;
  LastDispatch=MinDeck=MinPair=RestGap=RestV=RestW=0.;
  Valid=true;
  auto* Scene=G.GetWorld()->GetPhysicsScene();
  const auto* Phys=UPhysicsSettings::Get();
  const float Yaw=FRandomStream(G.Seed).FRandRange(-25.f,25.f);
  for(int K=0;K<N;++K){
   // 0..3 slide, 4..7 drop, 8..11 two stacks with reversed mass ratios.
   const bool Slide=K<4;
   const float Mass=(K%2==0) != (K>=10)?20.f:80.f;
   const float Friction=Slide?(K<2?.15f:.80f):.55f;
   const float Bounce=(K==6||K==7)?.50f:0.f;
   const FVector O=Origin(K);
   const auto Make=[&](FVector P,FVector Size,float Angle){
    auto* A=G.Part(TEXT("Cube"),TEXT("Masonry"),P,Size,FRotator(0.,Angle,0.),true);
    A->SetActorHiddenInGame(true);
    return CastChecked<UStaticMeshComponent>(A->GetRootComponent());
   };
   const FVector Start=Slide?FVector(-200.,0.,37.):FVector(0.,0.,K<8?215.:Upper(K)?185.:35.);
   auto* C=Make(O+Start,FVector(2.*Half),Yaw);
   Body[K]=C;
   C->SetCollisionProfileName(TEXT("PhysicsActor"));
   UPhysicalMaterial* Mat=nullptr;
   if(!Upper(K)){
    auto* D=Make(O-FVector(0.,0.,6.),FVector(1000.,420.,12.),0.f);
    Deck[K]=D;
    Mat=NewObject<UPhysicalMaterial>(D);
    Mat->Friction=Mat->StaticFriction=Friction;
    Mat->Restitution=Bounce;
    // Both surfaces use the same instance, so default averaging is unambiguous.
    Mat->bOverrideFrictionCombineMode=Mat->bOverrideRestitutionCombineMode=true;
    Mat->FrictionCombineMode=Mat->RestitutionCombineMode=EFrictionCombineMode::Average;
    D->SetPhysMaterialOverride(Mat);
    Register(Scene,D,-K-1);
   }else Mat=Deck[K-1]->GetBodyInstance()->GetSimplePhysicalMaterial();
   C->SetPhysMaterialOverride(Mat);
   C->SetLinearDamping(0.f);
   C->SetAngularDamping(0.f);
   C->SetMassOverrideInKg(NAME_None,Mass,true);
   C->SetUseCCD(true);
   C->SetSimulatePhysics(true);
   C->SetNotifyRigidBodyCollision(true);
   C->SetPhysicsLinearVelocity(Slide?FVector(200.,0.,0.):FVector::ZeroVector);
   Register(Scene,C,K);
   const auto* Shape=C->GetBodySetup();
   const FVector Scale=C->GetComponentScale(),I=C->GetInertiaTensor();
   const double M=C->GetMass();
   Valid&=Mat&&Mat==C->GetBodyInstance()->GetSimplePhysicalMaterial()&&
    Mat==Deck[Lane(K)]->GetBodyInstance()->GetSimplePhysicalMaterial()&&FMath::Abs(M-Mass)<.01&&I.GetMin()>0.;
   if(!Mat||!Shape){Valid=false;continue;}
   Setup+=FString::Printf(TEXT("%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%d,%.6f,%.6f,%.6f,%.6f\n"),
    Hz,K,Lane(K),double(Mat->Friction),double(Mat->StaticFriction),double(Mat->Restitution),M,I.X,I.Y,I.Z,
    Scale.X,Scale.Y,Scale.Z,int(Shape->GetCollisionTraceFlag()),Shape->AggGeom.BoxElems.Num(),Shape->AggGeom.ConvexElems.Num(),
    double(Phys->MinContactOffset),double(Phys->MaxContactOffset),double(Phys->ContactOffsetMultiplier),double(Phys->BounceThresholdVelocity));
  }
  Scene->GetSolver()->GetEventManager()->RegisterHandler<Chaos::FCollisionEventData>(
   Chaos::EEventType::Collision,this,&FSweep40::Collisions);
 }
 void Sample(int Step,double Elapsed)
 {
  const bool Rest=Elapsed>=Duration39-.25;
  if(Rest)++RestSamples;
  FVector Lower=FVector::ZeroVector;
  FQuat LowerQ=FQuat::Identity;
  for(int K=0;K<N;++K){
   auto* C=Body[K].Get();
   if(!C){Valid=false;continue;}
   const FVector P=C->GetComponentLocation()-Origin(K);
   const FQuat Q=C->GetComponentQuat();
   const FVector V=C->GetPhysicsLinearVelocity(),W=C->GetPhysicsAngularVelocityInRadians();
   Valid&=C->IsSimulatingPhysics()&&Q.IsNormalized()&&!P.ContainsNaN()&&!V.ContainsNaN()&&!W.ContainsNaN()&&
    FMath::Abs(P.X)<=439.&&FMath::Abs(P.Y)<=149.;
   double Gap=P.Z-Half*Q.UnrotateVector(FVector::UpVector).GetAbs().Dot(FVector::OneVector);
   MinDeck=FMath::Min(MinDeck,Gap);
   if(Upper(K)){
    Gap=StackSeparation39(P-Lower,LowerQ,Q);
    MinPair=FMath::Min(MinPair,Gap);
    Valid&=P.Z>Lower.Z&&FVector::Dist2D(P,Lower)<2.*Half;
   }else{Lower=P;LowerQ=Q;}
   if(Rest){
    RestGap=FMath::Max(RestGap,FMath::Abs(Gap));
    RestV=FMath::Max(RestV,V.Size());
    RestW=FMath::Max(RestW,W.Size());
   }
   Samples+=FString::Printf(TEXT("%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.6f\n"),
    Hz,Step,K,P.X,P.Y,P.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z,Q.X,Q.Y,Q.Z,Q.W,Gap);
  }
 }
 void Clear(AZeroRunner& G)
 {
  G.GetWorld()->GetPhysicsScene()->GetSolver()->GetEventManager()->UnregisterHandler(Chaos::EEventType::Collision,this);
  Gate(G,Valid&&Ids.Num()==22&&Hits>0&&MinDeck>=-.70&&MinPair>=-1.40,
   FString::Printf(TEXT("40 sweep %d valid %d proxies %d events %d deck %.6f pair %.6f cm"),Hz,int(Valid),Ids.Num(),Hits,MinDeck,MinPair));
  Gate(G,RestSamples>=3&&RestGap<=.35&&RestV<=2.&&RestW<=.05,
   FString::Printf(TEXT("40 rest %d samples %d gap %.6f cm speed %.6f cm/s spin %.6f rad/s"),Hz,RestSamples,RestGap,RestV,RestW));
  Ids.Reset();
  for(auto& C:Body)if(C.IsValid())C->GetOwner()->Destroy();
  for(auto& D:Deck)if(D.IsValid())D->GetOwner()->Destroy();
 }
 void Save(AZeroRunner& G)
 {
  bool Saved=FFileHelper::SaveStringToFile(Setup,*(G.Folder/TEXT("sweep40setup.csv")));
  Saved&=FFileHelper::SaveStringToFile(Samples,*(G.Folder/TEXT("sweep40.csv")));
  Saved&=FFileHelper::SaveStringToFile(Events,*(G.Folder/TEXT("sweep40events.csv")));
  Gate(G,Saved,TEXT("40 sweep histories persisted"));
 }
};
