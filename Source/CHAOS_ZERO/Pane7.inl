// Tiny facets shed by a pane. Independent of gameplay debris and its RNG.
// One bounded instanced draw. A fragment rotates in world space so the
// material can reflect its surroundings as its normal changes.
namespace Janga5
{
struct FFacet7
{
 FVector Point,Velocity,Axis;
 FQuat Rotation;
 float Width,Length,Age,Life,Spin;
 bool Bounced=false;
};

struct FPane7
{
 static constexpr int32 Capacity=32;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Batch;
 TStrongObjectPtr<UMaterialInterface> Glass;
 TArray<FFacet7> Pieces;
 TArray<FTransform> Instances;
 FRandomStream RNG;
 int32 Spawned=0,Shown=0;

 void Init(int32 Seed)
 {
  RNG.Initialize(int32(uint32(Seed)^0x6df518dau));
  if(FPackageName::DoesPackageExist(TEXT("/Game/Zero/Janga5/M_Glint7")))
   Glass.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Zero/Janga5/M_Glint7.M_Glint7")));
  Pieces.Reserve(Capacity);
  Instances.Reserve(Capacity);
 }

 void Clear()
 {
  if(auto* C=Batch.Get())C->DestroyComponent();
  Batch.Reset();
  Pieces.Reset();
  Instances.Reset();
 }

 void Release(AZeroRunner& G,FVector P,FVector N,float Energy)
 {
  if(!Glass.IsValid()||!G.Block||G.Crushed||P.ContainsNaN()||N.ContainsNaN()||N.IsNearlyZero())return;
  const FVector Normal=N.GetSafeNormal();
  const FVector Tangent=FVector::CrossProduct(Normal,FMath::Abs(Normal.Z)<.96?FVector::UpVector:FVector::RightVector).GetSafeNormal();
  const FVector Vertical=FVector::CrossProduct(Tangent,Normal);
  const int32 Amount7=FMath::Min(Capacity-Pieces.Num(),G.Quality==0?9:G.Quality==1?14:20);
  for(int32 I=0;I<Amount7;++I){
   const float Width=float(RNG.FRandRange(5.5f,13.5f));
   const FVector Origin=P+Normal*RNG.FRandRange(4.f,8.f)+Tangent*RNG.FRandRange(-14.f,14.f)
        +Vertical*RNG.FRandRange(-9.f,9.f);
   const FVector Launch=Normal*RNG.FRandRange(68.f,247.f)+Tangent*RNG.FRandRange(-365.f,365.f)
        +Vertical*RNG.FRandRange(-95.f,291.f);
   const FQuat Face=FRotationMatrix::MakeFromZ(Normal).ToQuat();
   const FQuat Rotation=FQuat(Normal,RNG.FRandRange(-3.14f,3.14f))*Face;
   Pieces.Add(FFacet7{Origin,Launch*(.48+.52*Energy),RNG.VRand(),Rotation,
                      Width,float(Width*RNG.FRandRange(1.11f,2.22f)),0.f,
                      float(RNG.FRandRange(.52f,.91f)),float(RNG.FRandRange(7.f,23.f))});
   ++Spawned;
  }
 }

 void Tick(AZeroRunner& G,float Dt)
 {
  if(Pieces.IsEmpty()||!G.Block)return;
  if(!Batch.IsValid()){
   auto* C=G.MakeStreaks(G.Block.Get(),false);
   C->SetMaterial(0,Glass.Get());
   C->SetTranslucentSortPriority(2);
   Batch=C;
  }
  Instances.Reset();
  const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
  for(int32 I=Pieces.Num()-1;I>=0;--I){
   auto& F=Pieces[I];
   F.Age+=Dt;
   if(F.Age>=F.Life||G.Crushed){
    Pieces.RemoveAtSwap(I,1,EAllowShrinking::No);continue;
   }
   // Small facets lose speed to drag, then spend their remaining energy
   // on a single pavement bounce. No solver proxies or gameplay collision.
   const FVector Prev=F.Velocity;
   F.Velocity+=(G.Wind37*.19-F.Velocity)*(1.-FMath::Exp(-1.15*Dt));
   F.Velocity.Z-=980.*Dt;
   F.Point+=(Prev+F.Velocity)*(.5*Dt);
   const double Floor=G.PavingZ(F.Point)+1.3;
   if(F.Point.Z<Floor&&F.Velocity.Z<0.){
    if(F.Bounced){Pieces.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
    F.Point.Z=Floor;F.Velocity*=.55;F.Velocity.Z*=-.42;
    F.Spin*=-.55f;F.Bounced=true;
   }
   F.Rotation=(FQuat(F.Axis,double(F.Spin)*Dt)*F.Rotation).GetNormalized();
   // The narrow reflective edge falls below a pixel on distant panes.
   // Widen just the rendered glint footprint, tapering the extra coverage
   // with the same life curve. Centres, spin and bounce remain physical.
   const double Blur=FMath::SmoothStep(2000.,4650.,FVector::Dist(Lens,F.Point));
   const double L=.01*(1.-FMath::SmoothStep(.74,1.,double(F.Age)/F.Life));
   Instances.Emplace(F.Rotation,F.Point,FVector((F.Width+11.*Blur)*L,
                                               (F.Length+14.*Blur)*L,1.));
  }
  auto* C=Batch.Get();
  if(Instances.IsEmpty()){C->SetVisibility(false);return;}
  ++Shown;
  while(Instances.Num()<Capacity)Instances.Emplace(FQuat::Identity,FVector(0.,0.,-300.),FVector(.0001));
  if(!C->GetInstanceCount())C->AddInstances(Instances,false,true,false);
  else C->BatchUpdateInstancesTransforms(0,Instances,true,true,true);
  if(!C->IsVisible())C->SetVisibility(true);
 }
};
}
