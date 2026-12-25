// Included by Janga5.cpp after the Niagara pool helpers. World units are cm.
// World-space advection has its own random stream. A gust, a collision or a
// dropped wisp must never change a later physical break or its audio cue.
namespace Janga5
{
enum class EAerosol6 : uint8 { Soot, Dust, Mist };

struct FParcel6
{
 TWeakObjectPtr<UNiagaraComponent> System;
 TStrongObjectPtr<UMaterialInstanceDynamic> Material;
 FVector Velocity=FVector::ZeroVector;
 FLinearColor Tint=FLinearColor::White;
 float Size=0.f,Life=0.f,Age=0.f;
 EAerosol6 Kind=EAerosol6::Soot;
};

struct FColumn6
{
 FVector Foot;
 float Diameter,Age,Next;
};

struct FLink6
{
 FVector Start,End;
 float Age,Width;
};

struct FHybrid6
{
 TArray<FParcel6> Parcels;
 TArray<FColumn6> Columns;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Ribbons;
 TStrongObjectPtr<UMaterialInterface> Wake;
 TArray<FLink6> Links;
 TArray<FTransform> Draw;
 TMap<TWeakObjectPtr<AActor>,FVector> Last;
 FRandomStream Rand;
 int32 Soot=0,Dust=0,Mist=0,Impacts=0,Segments=0,Peak=0;
 float Longest=0.f,NextJet=0.f,NextHit=0.f,NextSample=0.f;
 int32 Jet=0;

 void Init(int32 Seed)
 {
  Rand.Initialize(int32(uint32(Seed)^0xbeba5231u));
  Parcels.Reserve(10);Columns.Reserve(3);Links.Reserve(64);Draw.Reserve(64);
  if(FPackageName::DoesPackageExist(TEXT("/Game/Zero/Janga5/M_Wake7")))
   Wake.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Zero/Janga5/M_Wake7.M_Wake7")));
  else if(FPackageName::DoesPackageExist(TEXT("/Game/Zero/Janga5/M_Wake6")))
   Wake.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Zero/Janga5/M_Wake6.M_Wake6")));
 }

 void Remove(int32 I)
 {
  Release(Parcels[I].System.Get());
  Parcels.RemoveAtSwap(I,1,EAllowShrinking::No);
 }

 void Clear()
 {
  while(!Parcels.IsEmpty())Remove(Parcels.Num()-1);
  Columns.Reset();Last.Reset();Links.Reset();Draw.Reset();
  if(auto* C=Ribbons.Get())C->DestroyComponent();
  Ribbons.Reset();Jet=0;NextJet=NextHit=NextSample=0.f;
 }

 void Column(FVector Foot,float Diameter)
 {
  // The emitter stays over the break. Released smoke travels independently.
  for(auto& Src:Columns)if(FVector::DistSquared(Src.Foot,Foot)<FMath::Square(310.)){
   Src.Age=0.f;Src.Next=.22f;Src.Diameter=FMath::Max(Src.Diameter,Diameter);
   return;
  }
  if(Columns.Num()>=3)Columns.RemoveAt(0,1,EAllowShrinking::No);
  Columns.Add(FColumn6{Foot,FMath::Clamp(Diameter,180.f,640.f),0.f,.22f});
 }

 void Puff(AZeroRunner& G,const FAssets* Library,int32 Room,EAerosol6 Kind,FVector P,FVector Kick,float Size)
 {
  const bool Vapor=Kind==EAerosol6::Mist;
  const bool Powder=Kind==EAerosol6::Dust;
  if(!G.GetWorld()||G.Crushed||P.ContainsNaN()||Parcels.Num()>=Room||
     (Powder&&NextHit>0.f))return;
  const auto& Bank=Library[Rand.RandRange(0,1)?SkyA:SkyB];
  const auto& Set=Bank.Views[Rand.RandRange(0,Bank.Loaded-1)];
  auto* C=UNiagaraFunctionLibrary::SpawnSystemAtLocation(G.GetWorld(),Set.System.Get(),P,
    FRotator::ZeroRotator,FVector::OneVector,false,false,ENCPoolMethod::ManualRelease,false);
  if(!C)return;
  auto* M=UMaterialInstanceDynamic::Create(Set.Material.Get(),C);
  if(!M){Release(C);return;}
  M->SetScalarParameterValue(TEXT("Phase5"),Rand.FRand());
  M->SetScalarParameterValue(TEXT("Scale5"),.88f);
  M->SetScalarParameterValue(TEXT("Angle5"),Rand.FRandRange(-.48f,.48f));
  M->SetVectorParameterValue(TEXT("Tint5"),FLinearColor::Transparent);
  C->SetVariableMaterial(TEXT("User.Janga5"),M);
  C->SetVariableVec2(TEXT("User.Size5"),FVector2D(Size,Size));
  C->Activate(true);
  if(!C->IsActive()){Release(C);return;}
  auto& A=Parcels.AddDefaulted_GetRef();
  A.System=C;A.Material.Reset(M);A.Velocity=Kick;A.Size=Size;A.Kind=Kind;
  if(Vapor){
   A.Life=Rand.FRandRange(1.3f,2.2f);A.Tint=FLinearColor(.76f,.92f,1.f,.21f);++Mist;
  }else if(Powder){
   A.Life=Rand.FRandRange(.8f,1.6f);A.Tint=FLinearColor(.62f,.53f,.45f,.55f);
   NextHit=.09f;++Dust;
  }else{
   A.Life=Rand.FRandRange(8.5f,12.f);A.Tint=FLinearColor(.31f,.29f,.28f,.47f);++Soot;
  }
 }

 void Advect(AZeroRunner& G,const FAssets* Library,int32 Room,float Dt)
 {
  Room=FMath::Clamp(Room,0,G.Quality==0?4:G.Quality==1?7:10);
  while(Parcels.Num()>Room)Remove(Parcels.Num()-1);
  NextJet-=Dt;NextHit-=Dt;
  for(int32 I=Parcels.Num()-1;I>=0;--I){
   auto& A=Parcels[I];
   auto* C=A.System.Get();
   A.Age+=Dt;
   if(!C||C->IsComplete()||A.Age>=A.Life||
     (G.Crushed&&FVector::DistSquared(C->GetComponentLocation(),G.CrushPoint)<FMath::Square(600.))){
    Remove(I);continue;
   }
   const double U=A.Age/A.Life;
   const bool Smoke=A.Kind==EAerosol6::Soot;
   if(Smoke)Longest=FMath::Max(Longest,A.Age);
   // Buoyancy decays as the column cools. Mist and dust settle instead.
   const double Lift=Smoke?116.-77.*U:A.Kind==EAerosol6::Mist?-33.:-15.;
   const FVector Target=G.Wind37*(Smoke?.81:.54)+FVector(0.,0.,Lift);
   A.Velocity+=(Target-A.Velocity)*(1.-FMath::Exp(-(Smoke?1.2:2.6)*Dt));
   const FVector P=C->GetComponentLocation();
   FVector Q=P+A.Velocity*Dt;
   FHitResult Hit;
   // Sweep the Niagara emitter itself. This is CPU-side wall response on
   // D3D11, not a screen-space depth collision or a GPU fluid simulation.
   FCollisionQueryParams Query(SCENE_QUERY_STAT(Aerosol6),false,&G);
   if(G.GetWorld()->LineTraceSingleByChannel(Hit,P,Q,ECC_Visibility,Query)){
    ++Impacts;
    if(Hit.bStartPenetrating){Remove(I);continue;}
    Q=Hit.ImpactPoint+Hit.ImpactNormal*1.5;
    A.Velocity=FVector::VectorPlaneProject(A.Velocity,Hit.ImpactNormal);
   }
   const double Floor=G.PavingZ(Q)+2.;
   if(Q.Z<Floor){++Impacts;Q.Z=Floor;A.Velocity.Z=FMath::Max(0.,A.Velocity.Z);}
   C->SetWorldLocation(Q);
   const double Width=A.Size*(1.+(Smoke?1.53:1.18)*FMath::Sqrt(U));
   C->SetVariableVec2(TEXT("User.Size5"),FVector2D(Width,Width*(Smoke?.97:.71)));
   FLinearColor Colour=A.Tint;
   Colour.A*=float(FMath::SmoothStep(0.,Smoke?.10:.07,U)*(1.-FMath::SmoothStep(.41,1.,U)));
   A.Material->SetVectorParameterValue(TEXT("Tint5"),Colour);
  }
  for(int32 I=Columns.Num()-1;I>=0;--I){
   auto& Src=Columns[I];
   Src.Age+=Dt;
   if(Src.Age>7.5f){Columns.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
   if(Src.Age<Src.Next)continue;
   Src.Next=Src.Age+Rand.FRandRange(1.05f,1.48f);
   const FVector V(Rand.FRandRange(-44.f,44.f),Rand.FRandRange(-44.f,44.f),155.);
   Puff(G,Library,Room,EAerosol6::Soot,Src.Foot+V*.62,V,Src.Diameter*Rand.FRandRange(.82f,1.13f));
  }
  if(NextJet<=0.f&&!G.Jets.IsEmpty()){
   NextJet=.48f;Jet=(Jet+1)%G.Jets.Num();
   const auto& J=G.Jets[Jet];
   if(J.Root.IsValid()&&J.Age>.25f&&J.Age<12.f){
    const float Power=1.f-FMath::SmoothStep(9.9f,12.f,J.Age);
    const FVector P=J.Foot+G.Wind37*.19+FVector(0.,0.,198.*Power+13.);
    Puff(G,Library,Room,EAerosol6::Mist,P,G.Wind37*.35+FVector(0,0,92),212.f*Power+74.f);
   }
  }
  Peak=FMath::Max(Peak,Parcels.Num());
 }

 // Join successive samples of the same falling concrete body. Matching by
 // actor preserves continuity when the solver hands a slab to runout.
 void Sample(AZeroRunner& G,FVector Eye)
 {
  TMap<TWeakObjectPtr<AActor>,FVector> Now;
  const int32 Cap=G.Quality==0?2:G.Quality==1?4:6;
  auto Record=[&](TWeakObjectPtr<AActor> Actor,EBreakCue Surface){
   if(Surface!=EBreakCue::Slab)return;
   const FVector P=Actor->GetActorLocation();
   if(P.Z<65.||FVector::DistSquared(Eye,P)>FMath::Square(5700.))return;
   if(const FVector* Before=Last.Find(Actor)){
    if(P.Z>=Before->Z-9.||FVector::DistSquared(P,*Before)>FMath::Square(570.))return;
    if(Links.Num()<64){
     Links.Add(FLink6{*Before,P,0.f,float(Rand.FRandRange(62.f,121.f))});
     ++Segments;
    }
   }
   Now.Add(Actor,P);
  };
  if(!G.Crushed){
   for(const auto& Tail:G.Runout){
    if(Now.Num()>=Cap)break;
    if(Tail.Large&&Tail.Model.IsValid()&&Tail.Velocity.Z< -100.)Record(Tail.Model,Tail.Acoustics.Surface);
   }
   for(const auto& F:G.Masonry){
    if(Now.Num()>=Cap)break;
    if(!F.Large||F.Hit||!F.Model.IsValid()||F.Model->GetActorLocation().Z>=F.Start.Z-18.)continue;
    if(auto* C=Cast<UPrimitiveComponent>(F.Model->GetRootComponent()))
     if(const auto* Audio=G.AudioBodies.Find(C))Record(F.Model,Audio->Surface);
   }
  }
  Last=MoveTemp(Now);
 }

 void Trail(AZeroRunner& G,float Dt)
 {
  if(!Wake.IsValid()||!G.Block)return;
  const FVector Lens=G.ReviewImpact&&(G.Demo||G.Capture)?G.ReviewEye:G.Eye;
  if((NextSample-=Dt)<=0.f){
   NextSample=.075f;
   if(!G.Masonry.IsEmpty()||!G.Runout.IsEmpty())Sample(G,Lens);else Last.Reset();
  }
  if(Links.IsEmpty())return;
  if(!Ribbons.IsValid()){
   auto* New=G.MakeStreaks(G.Block.Get(),false);
   New->SetMaterial(0,Wake.Get());Ribbons=New;
  }
  auto* C=Ribbons.Get();
  Draw.Reset();
  for(int32 I=Links.Num()-1;I>=0;--I){
   auto& L=Links[I];L.Age+=Dt;
   const double U=L.Age/.94;
   if(U>=1.||G.Crushed){Links.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
   const FVector Drift=(G.Wind37*.52+FVector(0.,0.,17.))*Dt;
   L.Start+=Drift;L.End+=Drift;
   const FVector Mid=(L.Start+L.End)*.5;
   const FVector Axis=L.End-L.Start;
   // Preserve the actual sampled path. At distance a little more overlap
   // between the feathered ends keeps the plume continuous through haze.
   const double Range=FVector::Dist(Lens,Mid);
   const double Distant=FMath::SmoothStep(2000.,4600.,Range);
   const double Spread=1.+.45*FMath::SmoothStep(1800.,4600.,Range)+.26*Distant;
   const double Width=L.Width*Spread*(.84+.65*U)*(1.-FMath::SmoothStep(.47,1.,U));
   Draw.Emplace(FRotationMatrix::MakeFromYZ(Axis,(Lens-Mid).GetSafeNormal()).ToQuat(),Mid,
                FVector(Width,Axis.Size()+(.57+.31*Distant)*Width,1.)*.01);
  }
  if(Draw.IsEmpty()){C->SetVisibility(false);return;}
  // One fixed allocation, one update for the whole ribbon batch.
  while(Draw.Num()<64)Draw.Emplace(FQuat::Identity,FVector(0,0,-300.),FVector(.0001));
  if(!C->GetInstanceCount())C->AddInstances(Draw,false,true,false);
  else C->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
  if(!C->IsVisible())C->SetVisibility(true);
 }
};
}
