#include "Topple10.h"
#include "Body12.h"
#include "Replay10.h"
#include "Zero.h"
#include "City37.h"
#include "Pall11.h"
#include "Duel8.h"
#include "Rival8.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodyInstance.h"

namespace Topple10
{
constexpr double ShopTop=510.,StoreyHigh=370.,PlanDeep=1131.,PlanHalf=476.;
constexpr float Shock=.24f;     // The tower only shudders before it starts to go.
constexpr float Bend=2.7f;      // How late the lean gathers pace.
constexpr int32 AtOnce=4;
constexpr int32 MostLaid=3400,MostActive=460;
constexpr uint8 Spent=255;
const FTransform Away(FQuat::Identity,FVector(0,0,-300),FVector(.0001));
// The finishes that carry a joint pattern along the wall. A slice of one of them shifts it.
const TCHAR* const Sliced[]={TEXT("Cast32"),TEXT("Panel32"),TEXT("Frame32"),TEXT("Rust"),TEXT("Trim"),TEXT("Pier"),TEXT("Blue")};
const int32 Quota[]={7,14,24,32},Quota13[]={9,20,34,46};

UInstancedStaticMeshComponent* NewBatch(AActor* Owner,USceneComponent* Under)
{
 auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);
 C->SetupAttachment(Under);
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionProfileName("NoCollision");C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);C->SetCastShadow(false);
 return C;
}
FVector WorldSize(const UStaticMesh* Mesh,const FTransform& T)
{
 return Mesh->GetBounds().BoxExtent*2.*T.GetScale3D().GetAbs();
}
FVector Middle(const UStaticMesh* Mesh,const FTransform& T){return T.TransformPosition(Mesh->GetBounds().Origin);}
double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
}

// ---------------------------------------------------------------- what a falling piece takes along
void FToss10::Apply(FVector& P,FRotator& R,FVector& V) const
{
 if(Mirror){
  FVector L=Facing.UnrotateVector(P-Base),W=Facing.UnrotateVector(V);
  L.Y=Topple10::PlanDeep-3.-L.Y;W.Y=-W.Y;
  P=Base+Facing.RotateVector(L);V=Facing.RotateVector(W);
 }
 P=Move.TransformPosition(P);
 R=(Move.GetRotation()*R.Quaternion()).Rotator();
 V=Move.GetRotation().RotateVector(V);
 const FVector Swing=Spin^(P-Pivot);
 static constexpr double Share[]={.95,.12,.55,.30,.78,.02,.42};
 const FVector Lateral=(V+(Swing*.62+Drift)*Share[Turn++%UE_ARRAY_COUNT(Share)])*FVector(1.,1.,0.);
 V=Lateral.GetClampedToMaxSize(485.)+FVector(0.,0.,V.Z*.7-Sink*.82+FMath::Clamp(Swing.Z*.4,-160.,40.));
}

// ---------------------------------------------------------------- loose parts
int32 FScatter10::PoolFor(AZeroRunner& G,UStaticMeshComponent* Like)
{
 using namespace Topple10;
 UStaticMesh* Mesh=Like?Like->GetStaticMesh():nullptr;
 if(!Mesh)return INDEX_NONE;
 if(!Home.IsValid()){
  auto* A=G.GetWorld()->SpawnActor<AActor>();
  auto* Under=NewObject<USceneComponent>(A);A->SetRootComponent(Under);Under->RegisterComponent();
  Home=A;Pools.Reset();
 }
 int32 Found=Pools.IndexOfByPredicate([&](const FPool& Pool){
  if(Pool.Mesh.Get()!=Mesh||!Pool.Comp.IsValid()||Pool.Slots.Num()!=Like->GetNumMaterials())return false;
  for(int32 I=0;I<Pool.Slots.Num();++I)if(Pool.Slots[I].Get()!=Like->GetMaterial(I))return false;
  return true;
 });
 if(Found!=INDEX_NONE)return Found;
 Found=Pools.AddDefaulted();
 auto& Pool=Pools[Found];
 auto* C=NewBatch(Home.Get(),Home->GetRootComponent());
 C->SetStaticMesh(Mesh);Pool.Mesh=Mesh;
 for(int32 I=0;I<Like->GetNumMaterials();++I){C->SetMaterial(I,Like->GetMaterial(I));Pool.Slots.Add(Like->GetMaterial(I));}
 C->SetCastShadow(Like->CastShadow);
 C->SetCullDistances(6200,7800);
 C->RegisterComponent();Pool.Comp=C;
 return Found;
}
void FScatter10::Add(AZeroRunner& G,TConstArrayView<TPair<UStaticMeshComponent*,FTransform>> Parts,const FVector& Reach,const FQuat& Q,const FVector& P,const FVector& V,const FVector& Spin)
{
 using namespace Topple10;
 if(!Parts.Num()||Active.Num()>=MostActive||Laid+Parts.Num()>MostLaid||P.ContainsNaN())return;
 FBody Body;
 Body.P=P;Body.V=V;Body.Spin=Spin;Body.Q=Q;Body.Half=Reach.ComponentMax(FVector(.6));
 const FTransform Own(Q,P);
 for(const auto& Item:Parts){
  FPart Part;
  Part.Pool=PoolFor(G,Item.Key);
  if(Part.Pool==INDEX_NONE)continue;
  Part.Rel=Item.Value.GetRelativeTransform(Own);
  Part.Slot=Pools[Part.Pool].Comp->AddInstance(Item.Value,true);
  Body.Parts.Add(Part);++Laid;
 }
 Body.Id=++Serial;
 if(Body.Parts.Num())Active.Add(MoveTemp(Body));
 Peak=FMath::Max(Peak,Active.Num());
}
void FScatter10::Lump(AZeroRunner& G,const FString& Shape,const FString& Finish,const FVector& P,const FQuat& Q,const FVector& Size,const FVector& V,const FVector& Spin)
{
 if(!G.MeshFor(Shape))return;
 auto& Model=Models.FindOrAdd(Shape+TEXT("/")+Finish);
 if(!Model.IsValid()){
  auto* C=NewObject<UInstancedStaticMeshComponent>(&G);
  G.Paint(C,Shape,Finish);C->SetCastShadow(true);
  Model=C;
 }
 auto* C=Model.Get();
 UStaticMesh* Mesh=C->GetStaticMesh();
 if(!Mesh)return;
 const FBoxSphereBounds Own=Mesh->GetBounds();
 const FVector Scale=Size/(Own.BoxExtent*2.).ComponentMax(FVector(1.));
 const TPair<UStaticMeshComponent*,FTransform> Part(C,FTransform(Q,P-Q.RotateVector(Own.Origin*Scale),Scale));
 Add(G,MakeArrayView(&Part,1),Size*.5,Q,P,V,Spin);
}
bool FScatter10::Mast(AZeroRunner& G,int32 Section,const FVector& Toward)
{
 using namespace Topple10;
 const auto& B=G.City[Section];
 const FVector Foot(B.P.X,B.P.Y,G.PavingZ(B.P));
 TArray<TPair<UStaticMeshComponent*,FTransform>> Parts;
 FBox Reach(ForceInit);
 for(const auto& Ref:B.Sources){
  auto* From=Cast<UStaticMeshComponent>(Ref.Get());
  UStaticMesh* Mesh=From?From->GetStaticMesh():nullptr;
  if(!Mesh||From->ComponentHasTag("Furniture")||From->ComponentHasTag("RefuseBag")||From->Mobility==EComponentMobility::Movable)continue;
  auto* Many=Cast<UInstancedStaticMeshComponent>(From);
  UStaticMeshComponent* Use=nullptr;
  for(int32 I=0;I<(Many?Many->GetInstanceCount():1)&&Parts.Num()<90;++I){
   FTransform T=From->GetComponentTransform();
   if(Many)Many->GetInstanceTransform(I,T,true);
   const FBox Own=Mesh->GetBoundingBox().TransformBy(T);
   const FVector Off=Own.GetCenter()-Foot;
   if(Off.SizeSquared2D()>FMath::Square(235.)||Off.Z<25.||Own.GetSize().GetMax()>700.)continue;
   if(!Use){
    Use=From;
    // The lamp is dead the moment the pole goes.
    const FString Skin=GetNameSafe(From->GetMaterial(0));
    for(const TCHAR* Lit:{TEXT("M_Cyan"),TEXT("M_Window"),TEXT("M_Warm"),TEXT("M_Gold"),TEXT("M_Magenta"),TEXT("M_Lamp")})if(Skin.StartsWith(Lit)){
     auto& Dull=Models.FindOrAdd(Mesh->GetName()+TEXT("/Dead"));
     if(!Dull.IsValid()){
      auto* C=NewObject<UInstancedStaticMeshComponent>(&G);
      C->SetStaticMesh(Mesh);
      for(int32 K=0;K<From->GetNumMaterials();++K)C->SetMaterial(K,G.Mat("Ink"));
      Dull=C;
     }
     Use=Dull.Get();break;
    }
   }
   Parts.Emplace(Use,T);Reach+=Own;
  }
 }
 if(Parts.Num()<2||Reach.Max.Z-Foot.Z<260.)return false;
 const int32 Had=Active.Num();
 const FVector Mid=Reach.GetCenter();
 Add(G,Parts,Reach.GetExtent(),FQuat::Identity,Mid,FVector::ZeroVector,FVector::ZeroVector);
 if(Active.Num()==Had)return false;
 auto& Body=Active.Last();
 Body.Foot=Foot;Body.Arm=Mid-Foot;Body.Tall=Reach.Max.Z-Foot.Z;
 Body.Axis=(FVector::UpVector^Toward.GetSafeNormal2D(1.e-4,FVector::ForwardVector)).GetSafeNormal();
 Body.Tilt=.03;Body.Swing=.34;
 return true;
}
void FScatter10::Tick(AZeroRunner& G,float D)
{
 if(D<=0.f)return;
 // R12. These parts have no body of their own. A fighter has one, so they go round it: in the air
 // they bounce off, on the ground they are pushed aside, and nothing comes to rest inside a person.
 auto* Flesh=FBody12::Old()?nullptr:G.Body12.Get();
 constexpr double Sheet=2.6; // Thinner than this it may lie under a body.
 // In slow motion a part must not take half a second of the picture to get out of a person.
 const double Quick=FMath::Max(double(D),.5*FMath::Min(double(FApp::GetDeltaTime()),1./30.));
 // R13. A body lies asleep until something hits it or what it lay on goes. Then it is a moving piece again.
 for(int32 I=Rested.Num()-1;I>=0;--I){
  auto& B=Rested[I];
  if(!B.Rigid||B.Firm||B.Out||!B.Rigid->IsInstanceAwake())continue;
  const FVector V=B.Rigid->GetUnrealWorldVelocity(),W=B.Rigid->GetUnrealWorldAngularVelocityInRadians();
  if(V.SizeSquared()<144.&&W.SizeSquared()<.06){
   if((B.Quiet+=D)>.6f){Rigid13::Firm(*B.Rigid,true);B.Firm=true;}
   continue;
  }
  if(G.Versus8&&G.Tape10)G.Tape10->Rise(B);
  B.Quiet=0.f;B.Age=FMath::Min(B.Age,8.f);
  Active.Add(MoveTemp(B));
  Rested.RemoveAtSwap(I,1,EAllowShrinking::No);
 }
 const float Pull=G.Warden13?G.Warden13->Strain():0.f;
 int32 Room13=int32(Rigid13::Loose(G)*(1.f-.5f*Pull))-Solid13,Births=16+9*FMath::Clamp(int32(G.Quality),0,3); // Not all of a storey in one frame.
 // The oldest ones at rest give up their bodies first. They stay where they are.
 if(Room13<24)for(int32 I=0,Given=0;I<Rested.Num()&&Given<16;++I)if(Rested[I].Rigid){Rested[I].Rigid.Reset();--Solid13;++Room13;++Given;}
 PeakSolid13=FMath::Max(PeakSolid13,Solid13);
 if(Flesh&&Flesh->Fell())for(int32 I=Rested.Num()-1;I>=0;--I){
  auto& B=Rested[I];
  if(B.Rigid||B.Out||B.Half.GetMin()<Sheet||!Flesh->Near(FBox::BuildAABB(B.P,FVector(B.Half.Size())),0.))continue;
  B.Way=FVector::ZeroVector;
  if(Flesh->Slide(B.P,B.Q,B.Half,B.Way)<=1.2)continue;
  if(G.Versus8&&G.Tape10)G.Tape10->Rise(B);
  B.Moved=true;B.Idle=0.f;B.Flat=B.Q;++Flesh->Slid;
  Active.Add(MoveTemp(B));
  Rested.RemoveAtSwap(I,1,EAllowShrinking::No);
 }
 for(int32 I=Active.Num()-1;I>=0;--I){
  auto& B=Active[I];
  B.Age+=D;
  auto Reach=[&](const FQuat& Q){
   return FMath::Abs(Q.GetAxisX().Z)*B.Half.X+FMath::Abs(Q.GetAxisY().Z)*B.Half.Y+FMath::Abs(Q.GetAxisZ().Z)*B.Half.Z;
  };
  bool Rest=false;
  if(!B.Rigid&&Births>0&&Room13>0&&!B.Moved&&B.Tall<=0.&&B.Lie<0.f&&B.Age<.5f&&B.Half.GetMax()>=13.){
   // Thinner than three centimetres it would slip through the street between two steps.
   const FVector Hull=(B.Half*.93).ComponentMax(FVector(3.));
   B.Rigid=Rigid13::Make(G,B.P,B.Q,Hull,FMath::Clamp(.0092*Hull.X*Hull.Y*Hull.Z,3.,1500.),true);
   --Births;
   if(B.Rigid){Rigid13::Push(*B.Rigid,B.V.GetClampedToMaxSize(2600.),B.Spin.GetClampedToMaxSize(14.));--Room13;++Solid13;}
  }
  if(B.Rigid){
   const FTransform Now=Rigid13::Where(*B.Rigid);
   B.P=Now.GetLocation();B.Q=Now.GetRotation();
   B.V=B.Rigid->GetUnrealWorldVelocity();B.Spin=B.Rigid->GetUnrealWorldAngularVelocityInRadians();
   if(B.P.ContainsNaN()||B.P.Z<-120.){B.Rigid.Reset();--Solid13;Drop(B);Active.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
   // Somebody on their feet has no body for the solver. The piece bounces off them as before.
   if(Flesh&&!Flesh->Fell()&&Flesh->Near(FBox::BuildAABB(B.P,FVector(B.Half.Size())),0.,false)){
    const double In=Flesh->Shed(B.P,B.Q,B.Half,B.V,B.Way);
    if(In>.3){
     B.P+=B.Way*FMath::Min(In+.1,14.);
     if(const double Into=B.V.Dot(B.Way);Into<0.)B.V=(B.V-B.Way*(1.2*Into))*.9;
     Rigid13::Carry(*B.Rigid,FTransform(B.Q,B.P));
     Rigid13::Push(*B.Rigid,B.V,B.Spin*.7);
     ++Flesh->Bounced;
    }
   }
   const bool Slow=B.V.SizeSquared()<FMath::Square(17.+48.*Pull)&&B.Spin.SizeSquared()<.09+.8*Pull;
   B.Quiet=Slow?B.Quiet+D:0.f;
   Rest=B.Quiet>FMath::Lerp(.40f,.12f,Pull)||(B.Age>1.f&&!B.Rigid->IsInstanceAwake())||B.Age>FMath::Lerp(14.f,6.f,Pull);
   if(Rest){Rigid13::Firm(*B.Rigid,true);B.Firm=true;B.Quiet=0.f;}
  }else if(B.Moved)Rest=true;
  else if(B.Tall>0.){
   // A rod on its foot: slow at first, then all at once. It bounces a little and stays.
   const double Leant=B.Tilt;
   const FVector Stood=B.P;
   const FQuat Had=B.Q;
   B.Swing+=1.5*980./B.Tall*FMath::Sin(B.Tilt)*D;
   B.Tilt+=B.Swing*D;
   constexpr double Down=1.53;
   if(B.Tilt>=Down){
    B.Tilt=Down;
    const FVector Tip=B.Foot+FQuat(B.Axis,B.Tilt).RotateVector(FVector(0,0,B.Tall*.7));
    if(++B.Hits==1){
     G.BreakCue(EBreakCue::Girder,Tip,.5f,1500.f);G.FX(3,Tip,.9f);G.FX(0,Tip,1.1f);
     B.Swing*=-.17;
    }else Rest=true;
   }
   B.Q=FQuat(B.Axis,B.Tilt);
   B.P=B.Foot+B.Q.RotateVector(B.Arm)+FVector(0,0,9.*FMath::Min(1.,B.Tilt));
   // R12. A sign on its post comes down on a person and stays leaning on them.
   if(Flesh&&B.Half.GetMin()>=Sheet&&Flesh->Near(FBox::BuildAABB(B.P,FVector(B.Half.Size())),0.,false)){
    FVector Off;
    if(Flesh->Deep(B.P,B.Q,B.Half,Off)>FMath::Max(.6,Flesh->Deep(Stood,Had,B.Half,Off))){
     B.P=Stood;B.Q=Had;B.Tilt=Leant;B.Swing=0.;
     B.Propped+=D;
     Rest=B.Propped>1.8f;
    }
   }
  }else if(B.Lie>=0.f){
   // On the ground it tips over its edge until the thin side is up.
   constexpr float Tip=.26f;
   const float Left=FMath::Max(.02f,Tip-B.Lie),Began=B.Lie;
   const FVector Stood=B.P;
   const FQuat Had=B.Q;
   B.Lie+=D;
   const double Ground=G.PavingZ(B.P);
   Rest=B.Lie>=Tip;
   B.Q=Rest?B.Flat:FQuat::Slerp(B.Q,B.Flat,FMath::Min(1.f,D/Left)).GetNormalized();
   B.V*=FMath::Exp(-7.*D);
   B.P+=FVector(B.V.X,B.V.Y,0.)*D;
   // Thick pieces crumble into the pavement. Nobody trips over what has no body.
   B.P.Z=FMath::Lerp(B.P.Z,Ground+FMath::Min(Reach(B.Q)+.4,5.5),FMath::Min(1.,double(D/Left)));
   // R12. With a person in the way it leans on them. It used to turn flat right through their body.
   if(Flesh&&B.Half.GetMin()>=Sheet&&Flesh->Near(FBox::BuildAABB(B.P,FVector(B.Half.Size())),0.,false)){
    FVector Off;
    if(Flesh->Deep(B.P,B.Q,B.Half,Off)>FMath::Max(.6,Flesh->Deep(Stood,Had,B.Half,Off))){
     B.P=Stood;B.Q=Had;B.Lie=Began;
     B.Propped+=D;
     Rest=B.Propped>1.8f;
    }
   }
  }else{
   const double Thin=B.Half.GetMin()/FMath::Max(1.,B.Half.GetMax());
   const double Drag=FMath::Lerp(.55,.10,FMath::Clamp(Thin*5.,0.,1.));
   B.V.Z-=980.*D;
   B.V*=FMath::Exp(-Drag*D);
   const FVector Was=B.P,Step=B.V*D;
   const FQuat Had=B.Q;
   B.P+=Step;
   const double Speed=B.Spin.Size();
   if(Speed>1.e-3)B.Q=(FQuat(B.Spin/Speed,Speed*D)*B.Q).GetNormalized();
   if(Flesh&&Flesh->Near(FBox::BuildAABB((Was+B.P)*.5,FVector(B.Half.Size()+.5*Step.Size())),0.,false)){
    // In steps shorter than a sign is thick, or it would be past the middle of a person before it is noticed.
    const int32 Cuts=FMath::Clamp(FMath::CeilToInt32((Step.Size()+Speed*D*B.Half.GetMax())/6.),1,8);
    const FQuat Goal=B.Q;
    bool Met=false;
    B.P=Was;
    for(int32 K=1;K<=Cuts;++K){
     B.P+=B.V*(D/Cuts);
     B.Q=K==Cuts?Goal:FQuat::Slerp(Had,Goal,double(K)/Cuts).GetNormalized();
     const double In=Flesh->Shed(B.P,B.Q,B.Half,B.V,B.Way);
     if(In<=.3)continue;
     const FVector Off=B.Way;
     B.P+=Off*FMath::Min(In+.1,22.);
     if(const double Into=B.V.Dot(Off);Into<0.){B.V=(B.V-Off*(1.14*Into))*.9;B.Spin=B.Spin*.6+(Off^B.V).GetSafeNormal()*FMath::Min(1.6,-Into*.003);}
     if(!Met&&B.Held<=0.f)++Flesh->Bounced;
     Met=true;
    }
    if(Met){
     // Nothing this size balances on a person. It slips off to its own side.
     B.Held+=D;
     if(B.Held>.12f){
      FVector Side=(B.P-Flesh->Reach[Flesh->Down[1]&&(!Flesh->Down[0]||FVector::DistSquared(Flesh->Reach[1].GetCenter(),B.P)<FVector::DistSquared(Flesh->Reach[0].GetCenter(),B.P))?1:0].GetCenter())*FVector(1.,1.,0.);
      if(Side.Size()<6.)Side=(B.Half.X>B.Half.Y?B.Q.GetAxisY():B.Q.GetAxisX())*FVector(1.,1.,0.);
      B.V+=Side.GetSafeNormal(1.e-4,FVector::ForwardVector)*(520.*D);
     }
    }else if((B.Held=FMath::Max(0.f,B.Held-.5f*D))<=0.f)B.Way=FVector::ZeroVector;
   }
   const double Ground=G.PavingZ(B.P),Low=B.P.Z-Reach(B.Q)*.8;
   if(Low<=Ground&&B.V.Z<0.){
    B.P.Z+=Ground-Low;
    if(++B.Hits<2&&B.V.Z<-330.){
     B.V=FVector(B.V.X*.52,B.V.Y*.52,FMath::Min(210.,-B.V.Z*.17));
     B.Spin=B.Spin.RotateAngleAxis(70.,FVector::UpVector)*.6;
    }else{
     int32 Axis=0;
     for(int32 K=1;K<3;++K)if(B.Half[K]<B.Half[Axis])Axis=K;
     const FVector Now=Axis==0?B.Q.GetAxisX():Axis==1?B.Q.GetAxisY():B.Q.GetAxisZ();
     B.Flat=(FQuat::FindBetweenNormals(Now,FVector(0,0,Now.Z<0.?-1.:1.))*B.Q).GetNormalized();
     B.Lie=0.f;B.Way=FVector::ZeroVector;
    }
   }
   if(B.Age>9.f)Rest=true;
  }
  if(Flesh&&Flesh->Fell()&&(B.Moved||B.Lie>=0.f)&&B.Half.GetMin()>=Sheet&&Flesh->Near(FBox::BuildAABB(B.P,FVector(B.Half.Size())),0.)){
   const double Need=Flesh->Slide(B.P,B.Q,B.Half,B.Way);
   if(Need>.5){
    B.P+=B.Way*FMath::Min(Need,FMath::Clamp(Need*9.,70.,520.)*Quick);
    B.Idle=0.f;Rest=false;
   }
  }
  if(B.Moved){B.Idle+=D;Rest=Rest&&B.Idle>.35f;}
  const FTransform Own(B.Q,B.P);
  if(!B.Out)for(const auto& Part:B.Parts)if(Pools.IsValidIndex(Part.Pool))if(auto* C=Pools[Part.Pool].Comp.Get())
   C->UpdateInstanceTransform(Part.Slot,Part.Rel*Own,true,false,true);
  if(Rest){
   B.Moved=false;
   if(G.Versus8&&G.Tape10)G.Tape10->Lie(G,B);
   Rested.Add(MoveTemp(B));
   Active.RemoveAtSwap(I,1,EAllowShrinking::No);
  }
 }
}
void FScatter10::Wake(const FBox& Where)
{
 for(auto& B:Rested)if(B.Rigid&&Where.IsInsideOrOn(B.P)){Rigid13::Firm(*B.Rigid,false);B.Firm=false;B.Quiet=0.f;}
}
void FScatter10::Let()
{
 for(auto* List:{&Active,&Rested})for(auto& B:*List)B.Rigid.Reset();
 Solid13=0;
}
void FScatter10::Drop(FBody& B)
{
 if(B.Out)return;
 B.Out=true;
 if(B.Rigid){B.Rigid.Reset();--Solid13;}
 for(const auto& Part:B.Parts)if(Pools.IsValidIndex(Part.Pool))if(auto* C=Pools[Part.Pool].Comp.Get())
  C->UpdateInstanceTransform(Part.Slot,FTransform(FQuat::Identity,B.P-FVector(0,0,300),FVector(.0001)),true,false,true);
}
void FScatter10::Clear()
{
 if(auto* A=Home.Get())A->Destroy();
 Home.Reset();Pools.Reset();Models.Reset();Active.Reset();Rested.Reset();Laid=0;Solid13=0;
}

// ---------------------------------------------------------------- one building
void FTopple10::Extent(double& Stump,double& Base,double& Top) const
{
 using namespace Topple10;
 Stump=0.;Base=1.e9;Top=0.;
 for(int32 S=0;S<=Floors+1;++S)if(!(Gone&(1u<<S))){
  const double Low=S?ShopTop+StoreyHigh*(S-1):0.,High=S>Floors?Low+130.:ShopTop+StoreyHigh*S;
  if(S<Hinge)Stump=FMath::Max(Stump,High);
  else{Base=FMath::Min(Base,Low);Top=FMath::Max(Top,High);}
 }
}
bool FTopple10::Storey13(const AZeroRunner& G,int32 Storey,FVector& P,FQuat& Q,FVector& Half) const
{
 using namespace Topple10;
 if(Storey<0||Storey>Floors||(Gone&(1u<<Storey)))return false;
 const auto& B=G.City[Section];
 const double Low=Storey?ShopTop+StoreyHigh*(Storey-1):0.,High=ShopTop+StoreyHigh*Storey;
 const FTransform& Now=Move[PartOf(Storey)];
 P=Now.TransformPosition(B.P+B.R.RotateVector(FVector(0.,PlanDeep*.5,(Low+High)*.5)));
 Q=(Now.GetRotation()*B.R.Quaternion()).GetNormalized();
 Half=FVector(PlanHalf*.93,PlanDeep*.5*.93,(High-Low)*.5*.95);
 return true;
}
bool FTopple10::Over13(const AZeroRunner& G,const FVector& Head,FVector& Speed) const
{
 if(!Built||Fallen<.1f)return false;
 const FVector About=Pivot+Way*Slid-FVector(0.,0.,Sunk);
 for(int32 S=Hinge;S<=Floors;++S){
  FVector P,Half;FQuat Q;
  if(!Storey13(G,S,P,Q,Half))continue;
  const FVector L=Q.UnrotateVector(Head-P).GetAbs();
  if(L.X>Half.X-8.||L.Y>Half.Y-8.||L.Z>Half.Z)continue;
  Speed=Way*Slide-FVector(0.,0.,Sinking)+(((FVector::UpVector^Way)*Rate+FVector::UpVector*YawRate)^(Head-About));
  // The same limit as for a slab.
  if(Speed.Size()>540.||Speed.Z<-190.)return true;
 }
 return false;
}
int32 FTopple10::StoreyAt(double Z) const
{
 return Z<Topple10::ShopTop?0:FMath::Min(1+FMath::FloorToInt32((Z-Topple10::ShopTop)/Topple10::StoreyHigh),Floors+1);
}
void FTopple10::Plan(AZeroRunner& G)
{
 using namespace Topple10;
 const auto& B=G.City[Section];
 Floors=FMath::RoundToInt32((B.H-ShopTop)/StoreyHigh);
 const FVector L=B.R.UnrotateVector(Point-B.P),N=B.R.UnrotateVector(Normal);
 const int32 Line=FMath::Clamp(FMath::RoundToInt32((L.Z-ShopTop)/StoreyHigh),0,FMath::Max(1,Floors/2));
 Hinge=1+Line;
 // It goes over the side that was knocked out. A neighbour in the row holds it upright.
 bool Held[2]={false,false};
 for(const auto& O:G.City)if(O.Type==EBlockType::Tower&&!O.Down&&&O!=&B){
  const FVector Off=B.R.UnrotateVector(O.P-B.P);
  if(FMath::Abs(Off.Y)<400.&&FMath::Abs(Off.X)<1100.)Held[Off.X>0?1:0]=true;
 }
 FVector To(FMath::Clamp(L.X/PlanHalf*.3,-.3,.3),-1.,0.);
 // Only the flank itself opens the way sideways. The face of a blade sign looks along the street too.
 const bool Flank=FMath::Abs(L.X)>PlanHalf-70.&&L.Y>30.;
 if(Flank&&FMath::Abs(N.X)>FMath::Abs(N.Y)+.1)To=FVector(N.X>0?.72:-.72,-.70,0.);
 else if(N.Y>.1)To.Y=1.;
 const FVector Corner=B.R.UnrotateVector(G.Lean8(Section));
 To.X+=Corner.X*.35;
 if(Held[To.X>0?1:0])To.X=FMath::Clamp(To.X,-.07,.07);
 To=To.GetSafeNormal2D();
 Rear=To.Y>0.;
 if(!Rigid13::Old()){
  // The dice know the house, the street and the very spot, so the same house can go another way next time.
  FRandomStream Own(int32(HashCombineFast(HashCombineFast(GetTypeHash(G.Seed),GetTypeHash(Section*131+7)),GetTypeHash(FIntVector(Point/90.)))));
  const double High=FMath::Clamp((L.Z-ShopTop)/FMath::Max(1.,B.H-ShopTop),0.,1.);
  const bool Free=!Held[0]||!Held[1];
  float Odds[]={1.f,FMath::Abs(L.X)<210.?1.5f:.7f,High<.2?2.2f:.45f,Flank?2.2f:Free?1.f:.25f,High>.3&&Floors>=4?1.5f:.3f,.9f};
  auto& Topples=*G.Topples10;
  Odds[int32(Topples.Last13)]*=.12f;
  float Sum=0.f;
  for(float X:Odds)Sum+=X;
  float At=Own.FRand()*Sum;
  int32 Kind=0;
  while(Kind<5&&At>=Odds[Kind])At-=Odds[Kind++];
#if !UE_BUILD_SHIPPING
  FParse::Value(FCommandLine::Get(),TEXT("ZeroManner13="),Kind);
  Kind=FMath::Clamp(Kind,0,5);
#endif
  const auto Any=[&](double A,double Z){return double(Own.FRandRange(float(A),float(Z)));};
  const double Hand=Held[0]!=Held[1]?(Held[0]?1.:-1.):(Own.FRand()<.5f?-1.:1.);
  Manner=FManner13();
  Manner.Kind=EManner(Kind);
  Manner.Lean=Any(.75,1.15);Manner.Turn=Hand*Any(0.,.07);Manner.PaceUp=float(Any(.8,1.3));Manner.PaceDown=float(Any(.16,.27));Manner.HoldDown=float(Any(.1,.4));
  switch(Manner.Kind){
   case EManner::Pancake: // Straight down through itself, storey on storey.
    Manner.Lean=Any(.12,.30);Manner.Tip=.12;Manner.Sink=Any(760.,930.);Manner.SinkMost=1500.;Manner.Slide=Any(0.,50.);Manner.SlideMost=60.;
    Manner.HoldUp=float(Any(.16,.34));Manner.PaceUp=float(Any(.9,1.25));Manner.HoldDown=0.f;Manner.PaceDown=float(Any(.11,.16));Manner.Turn*=.6;
    break;
   case EManner::Tree: // The shop gives way and the whole house goes over in one piece, roof first to the ground.
    Hinge=1;Manner.TopFirst=true;
    Manner.Lean=Any(.9,1.2);Manner.Tip=Any(1.5,1.9);Manner.Reach=1500.;Manner.Sink=Any(170.,260.);Manner.SinkMost=420.;Manner.Slide=Any(60.,150.);
    Manner.HoldUp=float(Any(.75,1.1));Manner.PaceUp=float(Any(.6,.85));Manner.HoldDown=float(Any(.02,.12));
    break;
   case EManner::Twist: // It turns on its own axis as it goes.
    Manner.Turn=Hand*Any(.24,.46);Manner.Lean=Any(.8,1.1);To.X=FMath::Clamp(To.X+Hand*.34,-.72,.72);Manner.HoldUp=float(Any(.2,.45));Manner.PaceUp=float(Any(.9,1.2));
    break;
   case EManner::Slip: // The upper part slides off, the stump stands a moment longer.
    Hinge=1+FMath::Clamp(FMath::RoundToInt32(High*Floors),2,FMath::Max(2,Floors-1));
    Manner.Lean=Any(.45,.8);Manner.Tip=Any(.6,.9);Manner.Slide=Any(420.,560.);Manner.SlideMost=Any(360.,470.);Manner.Sink=Any(260.,380.);
    Manner.HoldUp=float(Any(.45,.75));Manner.HoldDown=float(Any(.95,1.5));Manner.PaceDown=float(Any(.13,.2));
    break;
   case EManner::Crown: // It crumbles from the roof down.
    Manner.TopFirst=true;Manner.Lean=Any(.35,.65);Manner.Tip=Any(.3,.6);Manner.Sink=Any(150.,280.);Manner.SinkMost=520.;
    Manner.HoldUp=.03f;Manner.PaceUp=float(Any(.8,1.1));Manner.HoldDown=float(Any(.7,1.1));
    break;
   default:break;
  }
  if(Held[To.X>0?1:0])To.X=FMath::Clamp(To.X,-.07,.07);
  To=To.GetSafeNormal2D();
 }
 Over10=To.X;
 Way=B.R.RotateVector(To);
 const double HingeZ=ShopTop+StoreyHigh*(Hinge-1);
 Pivot=B.P+B.R.RotateVector(FVector(To.X*PlanHalf*.62,PlanDeep*.5-3.+To.Y*PlanDeep*.5*.62,HingeZ));
 const double Tall=FMath::Max(300.,B.H-HingeZ);
 Most=FMath::Clamp(560./Tall,FMath::DegreesToRadians(7.),FMath::DegreesToRadians(12.))*Manner.Lean;
 if(!Frame.IsValid()){
  auto* A=G.GetWorld()->SpawnActor<AActor>();
  auto Mount=[&](USceneComponent* Under){
   auto* C=NewObject<USceneComponent>(A);C->SetMobility(EComponentMobility::Movable);
   if(Under)C->SetupAttachment(Under);else A->SetRootComponent(C);
   C->RegisterComponent();return C;
  };
  auto* Foot=Mount(nullptr);
  Root[0]=Mount(Foot);Root[1]=Mount(Foot);Crush=Mount(Foot);
  Frame=A;
 }
 NextUp=Hinge;NextDown=Hinge-1;
}
// The hole itself. Fire where the hit was hot, smoke from a stone or a blade.
void FTopple10::Breach(AZeroRunner& G)
{
 using namespace Topple10;
 HoleStorey=StoreyAt(Point.Z-G.City[Section].P.Z);
 auto* A=Frame.Get();
 auto* Under=Root[PartOf(HoleStorey)].Get();
 if(!A||!Under)return;
 const bool Hot=Tool==1||Tool==2;
 const FVector N=Normal;
 const FVector Up=FMath::Abs(N.Z)>.8?FVector::ForwardVector:FVector::UpVector;
 const FVector Along=(Up^N).GetSafeNormal();
 const double Wide=(Hot?700.:600.)*Dice.FRandRange(.92f,1.1f);
 if(auto* Source=G.Mat("Breach10")){
  auto* D=NewObject<UDecalComponent>(A);
  D->SetupAttachment(Under);
  // Local Z is right on the picture, local Y is down.
  D->SetRelativeLocationAndRotation(Point,FRotationMatrix::MakeFromXY(-N,-Up).ToQuat()*FQuat(FVector::ForwardVector,Dice.FRandRange(-.5f,.5f)));
  D->DecalSize=FVector(95.,Wide*.5,Wide*.5);
  D->SortOrder=6;D->SetFadeScreenSize(.001f);
  auto* Skin=UMaterialInstanceDynamic::Create(Source,D);
  Skin->SetScalarParameterValue("Hole",1.f);
  Skin->SetScalarParameterValue("Glow",Hot?26.f:7.f);
  D->SetDecalMaterial(Skin);D->RegisterComponent();
  Mark=Skin;Cracks.Add(Skin);
 }
 // Broken lumps still sit in the rim.
 for(int32 K=0;K<2;++K){
  auto* C=NewBatch(A,Under);
  G.Paint(C,K?TEXT("Cell384"):TEXT("Cell382"),TEXT("Kit"));
  C->SetCastShadow(true);
  const FVector Size=C->GetStaticMesh()->GetBounds().BoxExtent*2.;
  for(int32 J=0;J<5;++J){
   const double Az=(J*2+K+Dice.FRand()*.6)*PI/5.,R=Wide*.092*Dice.FRandRange(.92f,1.22f);
   const FVector Q=Point+(Along*FMath::Cos(Az)+Up*FMath::Sin(Az))*R-N*Dice.FRandRange(-2.f,7.f);
   const FVector S(Dice.FRandRange(17.f,38.f),Dice.FRandRange(12.f,25.f),Dice.FRandRange(10.f,21.f));
   C->AddInstance(FTransform(Dice.VRand().Rotation(),Q,S/Size.ComponentMax(FVector(1))));
  }
  C->RegisterComponent();
 }
 FlameRest=Point+N*30.;
 auto* Site=G.GetWorld()->SpawnActor<AActor>(FlameRest,FRotator::ZeroRotator);
 auto* L=NewObject<UPointLightComponent>(Site);Site->SetRootComponent(L);
 L->SetMobility(EComponentMobility::Movable);L->SetWorldLocation(FlameRest+N*85.+Up*30.);
 L->SetSpecularScale(.25f);
 L->SetIntensityUnits(ELightUnits::Candelas);
 L->SetLightColor({1.f,.27f,.055f});L->SetIntensity(0.f);L->SetAttenuationRadius(Hot?760.f:480.f);
 L->SetSourceRadius(24.f);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(G.Quality<2?0.f:.5f);
 L->RegisterComponent();
 Flame=Site;
 G.Layers5.Breach10(G,Site,FlameRest,Hot?1.1f:.8f,Hot);
 G.FX(0,Point+N*12.,.9f);
}
void FTopple10::Copy(AZeroRunner& G,UStaticMeshComponent* Source)
{
 using namespace Topple10;
 UStaticMesh* Shape=Source->GetStaticMesh();
 if(!Shape||!Source->IsVisible()||Source->ComponentHasTag("StreetProp")||Source->ComponentHasTag("PoleDressing35"))return;
 const auto& B=G.City[Section];
 const double HingeZ=B.P.Z+ShopTop+StoreyHigh*(Hinge-1);
 auto* Many=Cast<UInstancedStaticMeshComponent>(Source);
 struct FPiece {FTransform T;int32 Storey=0;float Shift=0.f;};
 TArray<FPiece> Pieces;
 if(Many){
  Pieces.SetNum(Many->GetInstanceCount());
  for(int32 I=0;I<Pieces.Num();++I)Many->GetInstanceTransform(I,Pieces[I].T,true);
 }else Pieces.AddDefaulted_GetRef().T=Source->GetComponentTransform();
 if(!Pieces.Num())return;
 for(auto& P:Pieces)P.Storey=StoreyAt(Middle(Shape,P.T).Z-B.P.Z);
 // Hanging loads and shop furniture at street level keep their own motion until the shop goes.
 const bool Furniture=Source->ComponentHasTag("Furniture");
 if((Furniture||Source->Mobility==EComponentMobility::Movable)&&!Pieces.ContainsByPredicate([](const FPiece& P){return P.Storey>0;})){
  if(!Furniture)Riders.Add({Source,Source->GetComponentTransform(),0});
  return;
 }
 const bool Pane=Source->GetMaterial(0)==G.Mat("Lite32");
 const FString Name=Shape->GetName();
 const bool Box=Name==TEXT("Cube"),Tube=Name==TEXT("Cylinder");
 if(!Pane&&(Box||Tube)){
  const int32 Whole=Pieces.Num();
  for(int32 I=0;I<Whole;++I){
   const FTransform T=Pieces[I].T;
   const FQuat Q=T.GetRotation();
   const FVector Axes[]={Q.GetAxisX(),Q.GetAxisY(),Q.GetAxisZ()};
   int32 Up=INDEX_NONE;
   for(int32 K=Tube?2:0;K<3;++K)if(FMath::Abs(Axes[K].Z)>.985)Up=K;
   if(Up==INDEX_NONE)continue;
   const double Long=T.GetScale3D()[Up]*100.,Low=T.GetLocation().Z-Long*.5,High=Low+Long;
   const bool Cross=Low<HingeZ-30.&&High>HingeZ+30.;
   if(Long<=420.&&!Cross)continue;
   TArray<double,TInlineAllocator<18>> Cuts;
   Cuts.Add(Low);
   for(int32 K=0;K<=Floors;++K){
    const double Z=B.P.Z+ShopTop+StoreyHigh*K;
    if(Z>Low+16.&&Z<High-16.&&(Long>420.||K==Hinge-1))Cuts.Add(Z);
   }
   Cuts.Add(High);
   for(int32 K=0;K+1<Cuts.Num();++K){
    FPiece Part;
    const double Mid=(Cuts[K]+Cuts[K+1])*.5,Off=(Mid-T.GetLocation().Z)/Axes[Up].Z;
    FVector Scale=T.GetScale3D();
    Scale[Up]=(Cuts[K+1]-Cuts[K])*.01;
    Part.T=FTransform(Q,T.GetLocation()+Axes[Up]*Off,Scale);
    Part.Storey=StoreyAt(Mid-B.P.Z);
    Part.Shift=Up==2?float(Off):0.f;
    if(K==0)Pieces[I]=Part;else Pieces.Add(Part);
   }
  }
 }
 for(int32 Side=0;Side<2;++Side){
  FClone Twin;
  Twin.Source=Source;Twin.Part=Side;Twin.Pane=Pane;
  TArray<FTransform> Draw;
  TArray<float> Shift;
  for(const auto& P:Pieces){
   const bool Mine=PartOf(P.Storey)==Side;
   // A lit window is chosen by its place in the batch. Keep the order of the panes.
   if(!Mine&&!Pane)continue;
   Draw.Add(Mine?P.T:Away);Twin.Storey.Add(Mine?uint8(P.Storey):Spent);Shift.Add(P.Shift);
   Twin.Left+=Mine;
  }
  if(!Twin.Left)continue;
  auto* C=NewBatch(Frame.Get(),Root[Side].Get());
  C->SetStaticMesh(Shape);
  for(int32 K=0;K<Source->GetNumMaterials();++K){
   auto* Skin=Source->GetMaterial(K);
   if(Box||Tube)for(const TCHAR* Finish:Sliced)if(Skin==G.Mat(Finish)){
    if(auto* Cut=G.Mat(FString(Finish)+TEXT("S10")))Skin=Cut;
    break;
   }
   C->SetMaterial(K,Skin);
  }
  C->SetCastShadow(Source->CastShadow);
  C->SetReceivesDecals(Source->bReceivesDecals);
  C->SetTranslucentSortPriority(Source->TranslucencySortPriority);
  if(Many){C->InstancingRandomSeed=Many->InstancingRandomSeed;C->SetCullDistances(Many->InstanceStartCullDistance,Many->InstanceEndCullDistance);}
  const bool Slides=Shift.ContainsByPredicate([](float S){return S!=0.f;});
  if(Slides)C->SetNumCustomDataFloats(1);
  C->AddInstances(Draw,false,false,false);
  if(Slides)for(int32 K=0;K<Shift.Num();++K)if(Shift[K]!=0.f)C->SetCustomDataValue(K,0,Shift[K],false);
  C->RegisterComponent();
  Twin.Copy=C;
  Clones.Add(MoveTemp(Twin));
 }
 G.Topples10->Scatter.PoolFor(G,Source); // Its loose parts are drawn from here later. Not all in one frame.
 Source->SetVisibility(false);Hidden.Add(Source);
}
void FTopple10::Build(AZeroRunner& G,int32 Budget)
{
 using namespace Topple10;
 const auto& B=G.City[Section];
 while(Cursor<B.Sources.Num()&&Budget>0){
  auto* C=B.Sources[Cursor++].Get();
  if(!C)continue;
  if(auto* Mesh=Cast<UStaticMeshComponent>(C)){
   const int32 Had=Clones.Num();
   Copy(G,Mesh);
   Budget-=Clones.Num()-Had;
  }else if(C->IsVisible())Riders.Add({C,C->GetComponentTransform(),StoreyAt(C->GetComponentLocation().Z-B.P.Z)});
 }
 if(Cursor<B.Sources.Num())return;
 Built=true;++G.Topples10->Leaned;
 auto* A=Frame.Get();
 if(!A)return;
 const double HingeZ=ShopTop+StoreyHigh*(Hinge-1);
 auto At=[&](double X,double Y,double Z){return B.P+B.R.RotateVector(FVector(X,Y,Z));};
 auto Roll=[&](double Low,double High){return double(Dice.FRandRange(float(Low),float(High)));};
 const double Face=Rear?PlanDeep-3.:-3.,Out=Rear?1.:-1.;
 // The crushed storey line: torn lumps of the slab edge that are pushed out as it gives way.
 for(int32 K=0;K<3;++K){
  auto* C=NewBatch(A,Crush.Get());
  G.Paint(C,"Cell38"+FString::FromInt(1+K*2),"Kit");
  C->SetCastShadow(true);
  const FVector Size=C->GetStaticMesh()->GetBounds().BoxExtent*2.;
  for(int32 J=0;J<6;++J){
   const FVector S(Roll(84,142),Roll(46,74),Roll(38,82));
   const FQuat Q=FQuat(B.R)*FRotator(Roll(-24,24),Roll(-21,21)+(J%2)*180.,Roll(-28,28)).Quaternion();
   C->AddInstance(FTransform(Q,At(-440.+(J*3+K)*52.+Roll(-14,14),Face-Out*S.Y*.5,HingeZ+Roll(-52,46)),S/Size.ComponentMax(FVector(1))));
  }
  C->RegisterComponent();
 }
 // Bars that still hold the two halves together on the side that opens.
 {
  auto* C=NewBatch(A,Root[0].Get());
  G.Paint(C,"Cylinder","Rust");Ties=C;
  for(int32 J=0;J<15;++J){
   const FVector P=At(-450.+J*64.+Roll(-12,12),(Rear?-3.:PlanDeep-3.)+Out*Roll(9,70),HingeZ+8.);
   const FQuat Q=FQuat(B.R)*FRotator(Roll(-13,13),0,Roll(-13,13)).Quaternion();
   C->AddInstance(FTransform(Q,P,FVector(.032,.032,Roll(.7,1.5))));
  }
  C->RegisterComponent();
 }
 // Cracks run along the storey line.
 if(auto* Source=G.Mat("Breach10"))for(int32 K=-1;K<=1;++K){
  auto* D=NewObject<UDecalComponent>(A);
  D->SetupAttachment(Root[(K+1)%2].Get());
  const FVector N=B.R.RotateVector(FVector(0,Out,0));
  D->SetRelativeLocationAndRotation(At(K*318.+Roll(-40,40),Face,HingeZ+Roll(-46,60)),
    FRotationMatrix::MakeFromXY(-N,FVector(0,0,-1)).ToQuat()*FQuat(FVector::ForwardVector,Roll(-PI,PI)));
  D->DecalSize=FVector(110.,Roll(340,450),Roll(400,520));
  D->SortOrder=5;D->SetFadeScreenSize(.001f);
  auto* Skin=UMaterialInstanceDynamic::Create(Source,D);
  Skin->SetScalarParameterValue("Hole",0.f);
  D->SetDecalMaterial(Skin);D->RegisterComponent();Cracks.Add(Skin);
 }
 // Panes give way in a wave that starts at the hole.
 TArray<TPair<double,FBurst>> Order;
 for(int32 C=0;C<Clones.Num();++C)if(Clones[C].Pane){
  auto* Ism=Cast<UInstancedStaticMeshComponent>(Clones[C].Copy.Get());
  if(!Ism)continue;
  for(int32 J=0;J<Clones[C].Storey.Num();++J)if(Clones[C].Storey[J]!=Spent){
   FTransform T;Ism->GetInstanceTransform(J,T,false);
   const FVector L=B.R.UnrotateVector(T.GetLocation()-B.P);
   if(FMath::Abs(L.Y-Face)>60.||L.Z>HingeZ+StoreyHigh*4.)continue;
   FBurst Burst;Burst.Clone=C;Burst.Item=J;
   Order.Emplace(FVector::Dist(T.GetLocation(),Point)*Roll(.72,1.35),Burst);
  }
 }
 Order.Sort([](const auto& X,const auto& Y){return X.Key<Y.Key;});
 for(int32 J=0;J<FMath::Min(Order.Num(),G.Quality<2?8:14);++J){
  auto Burst=Order[J].Value;Burst.At=.05f+.92f*FMath::Pow((J+Dice.FRand())/14.f,.8f);Panes.Add(Burst);
 }
 for(int32 Side=0;Side<2;++Side){
  auto* C=NewBatch(A,Root[Side].Get());G.Paint(C,"Plane","Ink");C->RegisterComponent();Dark[Side]=C;
 }
 for(int32 J=0;J<G.Circuits.Num();++J)if(G.Circuits[J].Section==Section)Signs.Add(J);
 KnockOut(G);
}
// The hit takes out what was fixed around the hole: louvres, rails, units, panes.
void FTopple10::KnockOut(AZeroRunner& G)
{
 using namespace Topple10;
 if(!Hit)return;
 const int32 Side=PartOf(HoleStorey);
 const FBox Core=FBox::BuildAABB(Point,FVector(72.));
 int32 Thrown=0;
 for(auto& C:Clones)if(C.Part==Side&&C.Left>0){
  auto* Ism=Cast<UInstancedStaticMeshComponent>(C.Copy.Get());
  auto* From=C.Source.Get();
  if(!Ism||!From)continue;
  UStaticMesh* Shape=Ism->GetStaticMesh();
  for(int32 J=0;J<C.Storey.Num();++J)if(C.Storey[J]!=Spent){
   FTransform T;Ism->GetInstanceTransform(J,T,false);
   if(FVector::DistSquared(T.GetLocation(),Point)>FMath::Square(420.)||!Shape->GetBoundingBox().TransformBy(T).Intersect(Core))continue;
   if(C.Pane){
    if(auto* Black=Dark[Side].Get())Black->AddInstance(T,false);
    HideItem(G,C,J);
    G.Layers5.Glass(G,Move[Side].TransformPosition(T.GetLocation())+Normal*12.,Normal,.9f);
    continue;
   }
   const FVector Size=WorldSize(Shape,T);
   const double Long=Size.GetMax(),Short=Size.GetMin();
   if(Long>360.||Short>46.||(Long>150.&&Size.X+Size.Y+Size.Z-Long-Short>150.))continue; // The wall itself stays.
   if(++Thrown>14)continue;
   const FVector P=Move[Side].TransformPosition(Middle(Shape,T));
   const TPair<UStaticMeshComponent*,FTransform> Part(From,T*Move[Side]);
   G.Topples10->Scatter.Add(G,MakeArrayView(&Part,1),Size*.5,(Move[Side].GetRotation()*T.GetRotation()).GetNormalized(),P,
     Normal*Dice.FRandRange(190.f,430.f)+(P-Point).GetSafeNormal()*Dice.FRandRange(40.f,190.f)+FVector(0,0,Dice.FRandRange(20.f,210.f)),Dice.VRand()*Dice.FRandRange(2.f,7.f));
   HideItem(G,C,J);
  }
 }
}
void FTopple10::HideItem(AZeroRunner& G,FClone& C,int32 Item)
{
 if(!C.Storey.IsValidIndex(Item)||C.Storey[Item]==Topple10::Spent)return;
 C.Storey[Item]=Topple10::Spent;--C.Left;
 auto* Ism=Cast<UInstancedStaticMeshComponent>(C.Copy.Get());
 if(!Ism)return;
 // The kill cam puts it back.
 if(FTransform Rest;G.Versus8&&G.Tape10&&Ism->GetInstanceTransform(Item,Rest,false))G.Tape10->Hide(Ism,Item,Rest);
 Ism->UpdateInstanceTransform(Item,Topple10::Away,false,false,true);
}
FToss10 FTopple10::Toss() const
{
 FToss10 T;
 T.Move=Move[1];T.Pivot=Pivot+Way*Slid-FVector(0,0,Sunk);
 T.Spin=(FVector::UpVector^Way)*Rate+FVector::UpVector*YawRate;T.Drift=Way*Slide;T.Sink=Sinking;
 return T;
}
// What belongs to a sign: board, frame, letters and tubes. Found while the tower still leans, one sign a frame.
void FTopple10::Gather(AZeroRunner& G,int32 Circuit)
{
 using namespace Topple10;
 if(Kits.Contains(Circuit))return;
 auto& Kit=Kits.Add(Circuit);
 const auto& Sign=G.Circuits[Circuit];
 auto* Face=Sign.Face.Get();
 auto* Panel=Face?Cast<UStaticMeshComponent>(Face->GetOuter()):nullptr;
 if(!Panel)return;
 Kit.Storey=StoreyAt(Sign.Centre.Z-G.City[Section].P.Z);
 for(const auto& C:Clones)if(C.Source.Get()==Panel){
  auto* Ism=Cast<UInstancedStaticMeshComponent>(C.Copy.Get());
  if(!Ism)continue;
  for(int32 J=0;J<C.Storey.Num();++J)if(C.Storey[J]!=Spent){
   FTransform T;Ism->GetInstanceTransform(J,T,false);
   const FBox Own=Ism->GetStaticMesh()->GetBoundingBox().TransformBy(T);
   if(FVector::Dist(Own.GetCenter(),Sign.Centre)<70.)Kit.Reach+=Own;
  }
 }
 if(!Kit.Reach.IsValid)return;
 const FBox Wide=Kit.Reach.ExpandBy(15.);
 const FVector Room=Wide.GetSize()*1.18;
 const int32 Side=PartOf(Kit.Storey);
 for(int32 K=0;K<Clones.Num();++K){
  const auto& C=Clones[K];
  auto* Ism=C.Part==Side&&C.Left>0&&!C.Pane?Cast<UInstancedStaticMeshComponent>(C.Copy.Get()):nullptr;
  if(!Ism)continue;
  const FBox Mesh=Ism->GetStaticMesh()->GetBoundingBox();
  for(int32 J=0;J<C.Storey.Num()&&Kit.Items.Num()<44;++J)if(C.Storey[J]!=Spent){
   FTransform T;Ism->GetInstanceTransform(J,T,false);
   if(!Wide.ExpandBy(200.).IsInside(T.GetLocation()))continue;
   const FBox Own=Mesh.TransformBy(T);
   const FVector Size=Own.GetSize();
   if(Wide.IsInside(Own.GetCenter())&&Size.X<=Room.X&&Size.Y<=Room.Y&&Size.Z<=Room.Z)Kit.Items.Emplace(K,J);
  }
 }
}
// A sign comes off as what it is, in one piece.
bool FTopple10::ThrowSign(AZeroRunner& G,int32 Circuit,const FVector& Extra)
{
 Gather(G,Circuit);
 const auto& Kit=Kits[Circuit];
 if(Kit.Storey<0||Kit.Storey>31||(Gone&(1u<<Kit.Storey))||!Kit.Items.Num())return false;
 const int32 Side=PartOf(Kit.Storey);
 TArray<TPair<UStaticMeshComponent*,FTransform>> Parts;
 for(const auto& Item:Kit.Items){
  auto& C=Clones[Item.Key];
  auto* Ism=Cast<UInstancedStaticMeshComponent>(C.Copy.Get());
  FTransform T;
  if(!Ism||C.Storey[Item.Value]==Topple10::Spent||!Ism->GetInstanceTransform(Item.Value,T,false))continue;
  Parts.Emplace(C.Source.Get(),T*Move[Side]);
  HideItem(G,C,Item.Value);
 }
 if(!Parts.Num())return false;
 FVector P=Kit.Reach.GetCenter(),V=Extra;
 FRotator R=FRotator::ZeroRotator;
 if(Side)Toss().Apply(P,R,V);
 G.Topples10->Scatter.Add(G,Parts,Kit.Reach.GetExtent(),Move[Side].GetRotation(),P,V,Dice.VRand()*Dice.FRandRange(.5f,1.9f));
 G.FX(3,P,.9f);
 return true;
}
void FTopple10::Pose(AZeroRunner& G)
{
 const FVector Axis=FVector::UpVector^Way;
 // Two uneven shivers that never line up. They die down once the tower is on its way.
 const double T=Age,Now=Fallen>=0.f?0.:FMath::Max(0.,1.-FMath::Abs(T-.11)/.34)+.16;
 const FQuat Quake=FQuat(Axis,.0019*Now*FMath::Sin(T*61.)+.0008*Now*FMath::Sin(T*97.))*FQuat(Way,.0013*Now*FMath::Sin(T*47.+1.));
 const FQuat Turn=Quake*FQuat(Axis,Angle);
 const FVector Shift=Way*Slid-FVector(0,0,Sunk);
 Move[1]=FTransform(Turn,Pivot+Shift-Turn.RotateVector(Pivot));
 if(Yaw!=0.){
  // About its own middle, before it leans.
  const auto& Own=G.City[Section];
  const FVector Mid=Own.P+Own.R.RotateVector(FVector(0.,Topple10::PlanDeep*.5,0.));
  const FQuat Spin(FVector::UpVector,Yaw);
  Move[1]=FTransform(Spin,Mid-Spin.RotateVector(Mid))*Move[1];
 }
 Move[0]=FTransform(FQuat::Identity,Way*(.75*Now*FMath::Sin(T*53.))+Axis*(.5*Now*FMath::Sin(T*71.)));
 for(int32 I=0;I<2;++I)if(auto* C=Root[I].Get())C->SetWorldTransform(Move[I]);
 for(auto& Core:Cores)if(Core.Value&&PartOf(Core.Key)==1){
  FVector P,Half;FQuat Q;
  if(Storey13(G,Core.Key,P,Q,Half))Rigid13::Carry(*Core.Value,FTransform(Q,P));
 }
 for(auto& R:Riders)if(PartOf(R.Storey)==1&&!(Gone&(1u<<R.Storey)))if(auto* C=R.Comp.Get())C->SetWorldTransform(R.Rest*Move[1]);
 // The wires over the avenue hang on its cornice. Too far, and they part.
 if(G.Life37)for(auto& Line:G.Life37->Lines)for(int32 S=0;S<2;++S)if(Line.Anchor[S]==Section&&Line.Age<0.f){
  const FVector Eyelet(Line.Along(Line.Row),(S?1.:-1.)*1020.,1290.+85.*Line.Row);
  if(StoreyAt(Eyelet.Z)<Hinge)continue;
  Line.Pull[S]=Move[1].TransformPosition(Eyelet)-Eyelet;
  if(Line.Pull[0].Y-Line.Pull[1].Y<-70.&&Fallen<0.f)G.QueueSection(Line.Section,0.f);
 }
 if(auto* Site=Flame.Get()){
  const FVector P=Move[PartOf(HoleStorey)].TransformPosition(FlameRest),Step=P-Site->GetActorLocation();
  if(!Step.IsNearlyZero(.05)){Site->SetActorLocation(P);G.Layers5.Shift10(Site,Step);}
  if(auto* L=Cast<UPointLightComponent>(Site->GetRootComponent())){
   const bool Hot=Tool==1||Tool==2;
   // As the storeys go, torn mains flare up inside and light the dust.
   const float Flare=Fallen<0.f?0.f:FMath::Min(1.f,Fallen*3.5f)*FMath::Clamp(2.6f-Fallen,0.f,1.f);
   L->SetAttenuationRadius(FMath::Lerp(Hot?760.f:480.f,1900.f,Flare));
   L->SetIntensity(FMath::Lerp(Hot?46.f:11.f,Hot?330.f:190.f,Flare)*FMath::Min(1.f,Age*6.f)*float(.78+.14*FMath::Sin(T*13.)+.08*FMath::Sin(T*31.)));
  }
 }
}
void FTopple10::Creak(AZeroRunner& G,float D,float S)
{
 using namespace Topple10;
 const auto& B=G.City[Section];
 const double HingeZ=ShopTop+StoreyHigh*(Hinge-1);
 auto Roll=[&](double Low,double High){return double(Dice.FRandRange(float(Low),float(High)));};
 auto At=[&](double X,double Z){return B.P+B.R.RotateVector(FVector(X,Rear?PlanDeep+12.:-22.,Z));};
 const FVector N=B.R.RotateVector(FVector(0,Rear?1.:-1.,0));
 const bool Hot=Tool==1||Tool==2;
 const double Near=FMath::Clamp(1.-FVector::Dist(B.P+FVector(0,0,HingeZ),G.Eye)/5200.,0.,1.);
 for(int32 I=0;I<Cracks.Num();++I)if(auto* Skin=Cracks[I].Get())
  Skin->SetScalarParameterValue("Grow",I==0&&Hit?float(FMath::Min(1.05,.30*Ease(0.,.16,Age)+.8*Ease(.1,.9,S))):float(1.05*Ease(.12+.13*I,.70+.1*I,S)));
 if(auto* Skin=Mark.Get())Skin->SetScalarParameterValue("Glow",(Hot?26.f:7.f)*FMath::Exp(-.55f*Age));
 if(auto* C=Crush.Get())C->SetWorldLocation(N*(-34.+58.*Ease(.10,1.,S)));
 // Metal gives way in steps, lower each time.
 static constexpr float When[]={.24f,.48f,.74f};
 if(Creaks<3&&S>=When[Creaks]){
  FAcoustic42 R;
  R.Name="Frame_Warning";R.Sync="lean10";R.P=At(0,HingeZ+StoreyHigh);R.Gain=.62f+.15f*Creaks;R.Pitch=Creaks==0?1.05f:Creaks==1?.88f:.76f;
  G.Audio42(R);++Creaks;
 }
 G.Shake=FMath::Max(G.Shake,float(Near*(.05+.24*S*S)));
 if(Near<=.02)return;
 if(Age>=NextPuff){
  NextPuff=Age+Dice.FRandRange(.09f,.2f)*(G.Quality<2?1.8f:1.f);
  G.Layers5.Crack(G,At(Roll(-455,455),HingeZ+Roll(-60,90)),N,float(.18+.75*S*Roll(.6,1.)));
 }
 if(S>.08f&&Age>=NextChip){
  NextChip=Age+Dice.FRandRange(.24f,.42f);
  G.FX(B.ElevationStyle%2&&Dice.FRand()<.6f?3:0,At(Roll(-440,440),HingeZ+Roll(-40,60)),.45f+.45f*S);
 }
 while(Bursts<Panes.Num()&&S>=Panes[Bursts].At){
  const auto Burst=Panes[Bursts++];
  auto& C=Clones[Burst.Clone];
  auto* Ism=Cast<UInstancedStaticMeshComponent>(C.Copy.Get());
  FTransform T;
  if(!Ism||C.Storey[Burst.Item]==Spent||!Ism->GetInstanceTransform(Burst.Item,T,false))continue;
  if(auto* Black=Dark[C.Part].Get())Black->AddInstance(T,false);
  HideItem(G,C,Burst.Item);
  const FVector P=Move[C.Part].TransformPosition(T.GetLocation())+N*9.;
  G.Layers5.Glass(G,P,N,.55f+.4f*S);
  if(Bursts%2)G.FX(2,P,.62f);
  if(Bursts%3==1)G.BreakCue(EBreakCue::Pane,P,.16f,1.6f);
 }
 // Lamps stutter, and one sign lets go before the wall does.
 for(int32 J:Signs)if(G.Circuits[J].ReadyAfter<1.e8f){
  const float Beat=FMath::Sin(Age*(21.f+J%7)+J);
  G.SetSignLevel(G.Circuits[J],S<.12f?1.f:Beat>.55f-.9f*S?.16f+.2f*FMath::Max(0.f,Beat):1.f);
 }
 if(!Torn&&S>.74f){
  Torn=true;
  int32 Best=INDEX_NONE;
  double Far=30.;
  for(int32 J:Signs){
   const FVector L=B.R.UnrotateVector(G.Circuits[J].Centre-B.P);
   const double Proud=Rear?L.Y-PlanDeep:-L.Y;
   if(StoreyAt(L.Z)>=Hinge&&Proud>Far){Far=Proud;Best=J;}
  }
  if(Best!=INDEX_NONE&&ThrowSign(G,Best,N*70.+FVector(0,0,-20))){
   G.SetSignLevel(G.Circuits[Best],.05f);
   G.Cue42("Sign","sign_break",G.Circuits[Best].Centre,.62f);
  }
 }
}
void FTopple10::Release(AZeroRunner& G,int32 Storey)
{
 using namespace Topple10;
 if(Storey<0||Storey>30||(Gone&(1u<<Storey)))return;
 Cores.Remove(Storey);
 const auto& B=G.City[Section];
 const int32 Side=PartOf(Storey);
 const double Z=Storey==0?ShopTop*.5:ShopTop+StoreyHigh*(Storey-.5);
 auto Roll=[&](double Low,double High){return double(Dice.FRandRange(float(Low),float(High)));};
 auto At=[&](double X,double Y,double Q){return B.P+B.R.RotateVector(FVector(X,Y,Q));};
 FToss10 Loose=Side?Toss():FToss10();
 Loose.Base=B.P;Loose.Facing=B.R;
 const FVector N=B.R.RotateVector(FVector(0,Rear?1.:-1.,0));
 double Mark10=FPlatformTime::Seconds();
 auto Lap=[&](int32 K){
  const double Now=FPlatformTime::Seconds();
  double& Worst=G.Topples10->PartMs[K];
  Worst=FMath::Max(Worst,(Now-Mark10)*1000.);Mark10=Now;
 };
 // 1. The signs of this storey, each in one piece.
 for(int32 J:Signs)if(StoreyAt(G.Circuits[J].Centre.Z-B.P.Z)==Storey)
  ThrowSign(G,J,N*Roll(40,190)+B.R.RotateVector(FVector(Roll(-60,60),0,Roll(-40,60))));
 Lap(5);
 Gone|=1u<<Storey;++G.Topples10->Storeys;
 // 2. Loose fittings fly, the panes burst, the rest of the wall is replaced by the slabs below.
 struct FPick {int32 Clone=0,Item=0;float Rank=0.f;FTransform T;FVector Size;};
 TArray<FPick> Picks;
 int32 Glass=0;
 for(int32 C=0;C<Clones.Num();++C){
  auto& Twin=Clones[C];
  if(Twin.Part!=Side||Twin.Left<=0)continue;
  auto* Ism=Cast<UInstancedStaticMeshComponent>(Twin.Copy.Get());
  if(!Ism)continue;
  UStaticMesh* Shape=Ism->GetStaticMesh();
  const bool Flat=Shape->GetName()==TEXT("Plane");
  for(int32 J=0;J<Twin.Storey.Num();++J)if(Twin.Storey[J]==Storey){
   FPick Pick;
   Pick.Clone=C;Pick.Item=J;
   Ism->GetInstanceTransform(J,Pick.T,false);
   Pick.Size=WorldSize(Shape,Pick.T);
   const FVector Mid=Middle(Shape,Pick.T),L=B.R.UnrotateVector(Mid-B.P);
   const bool Front=Rear?L.Y>PlanDeep-40.:L.Y<40.;
   if(Twin.Pane){
    if(Front&&++Glass%3==1)G.Layers5.Glass(G,Loose.Move.TransformPosition(Mid)+N*10.,N,.8f);
   }else{
    const double Long=Pick.Size.GetMax(),Short=Pick.Size.GetMin(),Wide=Pick.Size.X+Pick.Size.Y+Pick.Size.Z-Long-Short;
    Pick.Rank=Dice.FRand()+(Front?.75f:0.f)+float(FMath::Min(Long,260.)*.0018);
    if(Long>=22.&&Long<480.&&Wide>=3.5&&!(Short>70.&&Long>240.)&&!(Flat&&Long>160.))Picks.Add(Pick);
   }
   HideItem(G,Twin,J);
  }
  if(Twin.Left<=0)Ism->SetVisibility(false);
 }
 Lap(8);
 Picks.Sort([](const FPick& X,const FPick& Y){return X.Rank>Y.Rank;});
 auto& All=*G.Topples10;
 if(FVector::DistSquared(At(0,0,Z),G.Eye)<FMath::Square(6000.))for(int32 J=0;J<FMath::Min(Picks.Num(),(Rigid13::Old()?Quota:Quota13)[FMath::Clamp(G.Quality,0,3)]);++J){
  const auto& Pick=Picks[J];
  auto* From=Clones[Pick.Clone].Source.Get();
  if(!From||!From->GetStaticMesh())continue;
  FVector P=Middle(From->GetStaticMesh(),Pick.T);
  const double Edge=B.R.UnrotateVector(P-B.P).X;
  FVector V=N*Roll(50,300)+B.R.RotateVector(FVector(Roll(-110,110)+Edge*.16,0,Roll(-90,150)));
  FRotator R=Pick.T.Rotator();
  if(Side)Loose.Apply(P,R,V);
  const TPair<UStaticMeshComponent*,FTransform> Part(From,Pick.T*Loose.Move);
  All.Scatter.Add(G,MakeArrayView(&Part,1),Pick.Size*.5,(Loose.Move.GetRotation()*Pick.T.GetRotation()).GetNormalized(),P,V,Dice.VRand()*Dice.FRandRange(.8f,5.2f));
 }
 // The wall itself cracks into plates that still carry its finish, with bent steel between them.
 if(Storey>0&&FVector::DistSquared(At(0,0,Z),G.Eye)<FMath::Square(5200.)){
  static constexpr int32 Plates10[]={2,4,6,8},Plates13[]={3,6,10,14};
  const int32 Many=(Rigid13::Old()?Plates10:Plates13)[FMath::Clamp(G.Quality,0,3)];
  const FString Wall=B.ElevationStyle%2?TEXT("Panel32"):TEXT("Cast32");
  for(int32 J=0;J<Many+2;++J){
   const bool Bar=J>=Many,Flank=!Bar&&J%4==3;
   const double X=Flank?(J%8==3?-482.:482.):-430.+860.*(J+Roll(.2,.8))/(Many+2),Y=Flank?Roll(120,900):(Rear?PlanDeep-3.:-3.)+(Rear?1.:-1.)*8.;
   FVector P=At(X,Y,Z+Roll(-150,150));
   FVector V=(Flank?B.R.RotateVector(FVector(X>0?1.:-1.,0,0)):N)*Roll(35,230)+B.R.RotateVector(FVector(Roll(-60,60),0,Roll(-60,70)));
   FRotator R=B.R+(Flank?FRotator(0,90,0):FRotator::ZeroRotator);
   if(Bar)R=(FQuat(B.R)*FRotator(Roll(-50,50),Roll(-40,40),Roll(-30,30)).Quaternion()).Rotator();
   if(Side)Loose.Apply(P,R,V);
   const FVector Size=Bar?(J%2?FVector(Roll(170,320),Roll(12,20),Roll(12,20)):FVector(Roll(90,170),Roll(60,110),Roll(10,26))):FVector(Roll(95,215),Roll(15,30),Roll(80,175));
   if(!Bar&&!Rigid13::Old()){
    // R13. Many small ones, a few big ones, none like the other.
    const double Small=FMath::Pow(double(Dice.FRand()),1.7);
    const FVector Own(FMath::Lerp(38.,235.,Small),Roll(9.,34.),FMath::Lerp(30.,190.,FMath::Clamp(Small+Roll(-.25,.25),0.,1.)));
    static const TCHAR* const Kin[]={TEXT("Cell37"),TEXT("Cell38"),TEXT("Rift")};
    static constexpr int32 Most13[]={8,5,2};
    const int32 Which=Dice.FRand()<.45f?0:Dice.FRand()<.8f?1:2;
    All.Scatter.Lump(G,Kin[Which]+FString::FromInt(Dice.RandRange(0,Most13[Which])),Wall,P,(R+FRotator(Roll(-12,12),Roll(-9,9),Roll(-180,180))).Quaternion(),Own,V,Dice.VRand()*Roll(.4,4.2));
    continue;
   }
   if(Bar&&J%2==0){
    // R12. A sheet of the cladding, in its own proportions.
    All.Scatter.Lump(G,TEXT("Torn12_")+FString::FromInt((Storey+Section)%3),Storey%2?TEXT("Rust"):TEXT("GC5_Metal_Surface"),P,R.Quaternion(),
     FVector(159.,105.,40.)*Roll(.62,1.05),V,Dice.VRand()*Roll(.4,2.4));
    continue;
   }
   All.Scatter.Lump(G,Bar?FString(TEXT("Cube")):TEXT("Cell37")+FString::FromInt(Dice.RandRange(0,8)),Bar?FString(TEXT("Rust")):Wall,P,R.Quaternion(),Size,V,Dice.VRand()*Roll(.4,2.4));
  }
 }
 Lap(9);
 for(auto& R:Riders)if(R.Storey==Storey)if(auto* C=R.Comp.Get()){C->SetVisibility(false);if(Side)C->SetWorldTransform(R.Rest);}
 if(Side==0||Storey==Hinge)if(auto* Black=Dark[Side].Get()){
  if(G.Versus8&&G.Tape10)G.Tape10->Hide(Black,INDEX_NONE,FTransform::Identity);
  Black->SetVisibility(false);
 }
}
// One step later, so that a storey never costs a single frame everything at once.
void FTopple10::Crumble(AZeroRunner& G,int32 Storey)
{
 using namespace Topple10;
 const auto& B=G.City[Section];
 const int32 Side=PartOf(Storey);
 const double Z=Storey==0?ShopTop*.5:ShopTop+StoreyHigh*(Storey-.5);
 auto Roll=[&](double Low,double High){return double(Dice.FRandRange(float(Low),float(High)));};
 auto At=[&](double X,double Y,double Q){return B.P+B.R.RotateVector(FVector(X,Y,Q));};
 FToss10 Loose=Side?Toss():FToss10();
 Loose.Base=B.P;Loose.Facing=B.R;
 const FVector N=B.R.RotateVector(FVector(0,Rear?1.:-1.,0));
 auto& All=*G.Topples10;
 double Mark10=FPlatformTime::Seconds();
 auto Lap=[&](int32 K){
  const double Now=FPlatformTime::Seconds();
  double& Worst=G.Topples10->PartMs[K];
  Worst=FMath::Max(Worst,(Now-Mark10)*1000.);Mark10=Now;
 };
 // 3. The heavy part. The same slabs, piers and lintels as before, from where this storey is now.
 const int32 First=G.Masonry.Num();
 FToss10 Plates=Loose;
 Plates.Mirror=Rear;
 const bool Last=Gone==(1u<<(Floors+2))-1u;
 {
  TGuardValue<const FToss10*> Carried(All.Tossing,&Plates);
  TGuardValue<bool> Collecting(G.Collect42,true);
  TGuardValue<int32> Grouped(G.Collect10,Group);
  TGuardValue<int32> Author(G.Acting8,B.Cause8);
  const int32 Courses=G.Courses10(Section);
  for(int32 J=0;J<Courses;++J)if(StoreyAt((J+.5)*B.H/Courses)==Storey)G.Course10(Section,J,Courses,Fracture,Topology);
  for(int32 Bay=-1;Bay<=1;++Bay)if(StoreyAt(G.Spandrel10(Section,Bay,false))==Storey)G.Spandrel10(Section,Bay,true);
  if(!Roomy&&((Gone&28u)==28u||Last)){
   Roomy=true;
   All.Tossing=&Loose;
   G.SpillRoom(Section);
  }
  if(Storey==0){
   All.Tossing=nullptr;
   G.Footing10(Section);
   G.Layers5.Rise10(G,At(0,Rear?PlanDeep+190.:-190.,0),560.f);
   if(G.Pall11)G.Pall11->Emit(G,At(0,PlanDeep*.5,360.),N,980.f,3);
   G.Burn(At(Roll(-298,298),Rear?PlanDeep+176.:-176.,0));
  }
 }
 if(G.Versus8)G.Topple8(Section,First,Side?.3f:.55f);
#if UE_BUILD_DEVELOPMENT
 // Where each slab will come down, in the plan of the front. X along the street, negative Y is the street.
 if(G.Capture)for(int32 I=First;I<G.Masonry.Num();++I)if(auto* Piece=G.Masonry[I].Model.Get())if(auto* C=Cast<UPrimitiveComponent>(Piece->GetRootComponent())){
  const FVector Size=C->Bounds.BoxExtent*2.,P=Piece->GetActorLocation(),V=C->GetPhysicsLinearVelocity();
  if(Size.GetMax()<240.)continue;
  const double T=(V.Z+FMath::Sqrt(FMath::Max(0.,V.Z*V.Z+1960.*P.Z)))/980.;
  const FVector L=B.R.UnrotateVector(P+FVector(V.X,V.Y,0.)*T-B.P);
  UE_LOG(LogTemp,Display,TEXT("Land10 section %d storey %d of %d x %.0f y %.0f size %.0f"),Section,Storey,Floors+1,L.X,L.Y,Size.GetMax());
 }
#endif
 Lap(6);
 // 4. Dust out of the seam, the sound of a floor that lands on the next one, a jolt.
 const FVector Seam=Loose.Move.TransformPosition(At(Roll(-260,260),Rear?PlanDeep+30.:-40.,Z));
 const double Near=FMath::Clamp(1.-FVector::Dist(Seam,G.Eye)/5400.,0.,1.);
 G.Shake=FMath::Max(G.Shake,float(Near*(Storey<=Hinge?.8:.5)));
 const bool Even=Storey%2==Hinge%2;
 if(!G.Layers5.Ready()){if(Even)G.FX(9,Seam,1.3f);}
 else G.Layers5.Storey10(G,Seam,N,Storey==Hinge?1.25f:.95f,Storey);
 if(G.Pall11)G.Pall11->Emit(G,Seam+FVector(0.,0.,120.),N,Storey>Hinge?820.f:640.f,Storey==Hinge||Last?3:2);
 if(Storey%3==Hinge%3)G.FX(0,Seam,1.1f);
 if(Even)G.Cue42("Rocks","storey10",Seam,.34f);
 Lap(7);
 if(Last)if(auto* Heap=G.Settling42.FindByPredicate([&](const FSettling42& S){return S.Id10==Group;}))Heap->Hold10=false;
}
void FTopple10::Snap11(AZeroRunner& G)
{
 auto* C=Ties.Get();
 if(!C||!C->IsVisible())return;
 const FVector Out=G.City[Section].R.RotateVector(FVector(0.,Rear?1.:-1.,0.));
 const FVector Own=C->GetStaticMesh()->GetBounds().BoxExtent*2.;
 for(int32 J=0;J<C->GetInstanceCount();++J){
  FTransform Tx;
  if(!C->GetInstanceTransform(J,Tx,true))continue;
  G.Topples10->Scatter.Lump(G,TEXT("Cylinder"),TEXT("Rust"),Tx.GetLocation(),Tx.GetRotation(),Own*Tx.GetScale3D(),
   Out*Dice.FRandRange(60.f,260.f)+FVector(Dice.FRandRange(-70.f,70.f),Dice.FRandRange(-70.f,70.f),Dice.FRandRange(-60.f,90.f)),
   FVector(Dice.FRandRange(-3.f,3.f),Dice.FRandRange(-3.f,3.f),Dice.FRandRange(-2.f,2.f)));
 }
 if(G.Versus8&&G.Tape10)G.Tape10->Hide(C,INDEX_NONE,FTransform::Identity);
 C->SetVisibility(false);
}
void FTopple10::Finish(AZeroRunner& G)
{
 Snap11(G);
 for(auto& R:Riders)if(auto* C=R.Comp.Get())if(PartOf(R.Storey)==1)C->SetWorldTransform(R.Rest);
 if(auto* Site=Flame.Get())Site->Destroy();
 Cores.Reset();
 if(auto* A=Frame.Get())if(Fallen<0.f||!G.Versus8||!G.Tape10||!G.Tape10->Keep(Section,A,Root[0].Get(),Root[1].Get()))A->Destroy();
 Riders.Reset();Clones.Reset();Panes.Reset();Cracks.Reset();
}

// ---------------------------------------------------------------- all of them
FTopple10* FTopples10::Find(int32 Section) const
{
 for(const auto& T:Live)if(T->Section==Section)return T.Get();
 return nullptr;
}
void FTopples10::Warm(AZeroRunner& G)
{
 for(const TCHAR* Finish:Topple10::Sliced)G.Mat(FString(Finish)+TEXT("S10"));
 for(const TCHAR* Finish:{TEXT("Breach10"),TEXT("Kit"),TEXT("Ink"),TEXT("Glass"),TEXT("Rust"),TEXT("Cast32"),TEXT("Panel32")})G.Mat(Finish);
 for(int32 I=0;I<9;++I)G.MeshFor(TEXT("Cell37")+FString::FromInt(I));
 for(int32 I=0;I<6;++I)G.MeshFor(TEXT("Cell38")+FString::FromInt(I));
 for(int32 I=0;I<3;++I)G.MeshFor(TEXT("Rift")+FString::FromInt(I));
 for(const TCHAR* Shape:{TEXT("Flake33"),TEXT("Torn12_0"),TEXT("Torn12_1"),TEXT("Torn12_2"),TEXT("Cube"),TEXT("Cylinder"),TEXT("Plane")})G.MeshFor(Shape);
}
void FTopples10::Queue(AZeroRunner& G,int32 Section,float Delay)
{
 if(Delay<Least||!G.City.IsValidIndex(Section)||G.City[Section].Type!=EBlockType::Tower||Find(Section))return;
 int32 Busy=0;
 for(const auto& T:Live)Busy+=T->Fallen<0.f;
 if(Busy>=Topple10::AtOnce)return;
 const auto& B=G.City[Section];
 auto T=MakeShared<FTopple10>();
 T->Section=Section;T->Lead=Delay;
 T->Dice.Initialize(int32(HashCombineFast(GetTypeHash(G.Seed),GetTypeHash(Section*977+13))));
 T->Fracture.Initialize(84777+Section*199);
 T->Topology.Initialize(int32(HashCombineFast(GetTypeHash(G.Seed),GetTypeHash(Section))));
 // Until a weapon says otherwise it fails somewhere above the shop.
 T->Point=B.P+B.R.RotateVector(FVector(T->Dice.FRandRange(-260.f,260.f),-6.,T->Dice.FRandRange(560.f,960.f)));
 T->Normal=B.R.RotateVector(FVector(0,-1,0));
 T->Plan(G);
 Live.Add(T);
}
void FTopples10::Strike(AZeroRunner& G,int32 Section,const FVector& Point,const FVector& Normal,int32 Tool)
{
 auto* T=Find(Section);
 if(!T||T->Hit||T->Cursor)return;
 T->Hit=true;T->Point=Point;T->Normal=Normal.GetSafeNormal(1.e-4,FVector::UpVector);T->Tool=Tool;
 const double Begin=FPlatformTime::Seconds();
 T->Plan(G);T->Breach(G);
 PartMs[0]=FMath::Max(PartMs[0],(FPlatformTime::Seconds()-Begin)*1000.);
}
bool FTopples10::Falling(int32 Section) const
{
 const auto* T=Find(Section);
 return T&&T->Fallen>=0.f;
}
double FTopples10::Sideways(int32 Section) const
{
 const auto* T=Find(Section);
 return T?T->Over10:0.;
}
bool FTopples10::Backward(int32 Section) const
{
 const auto* T=Find(Section);
 return T&&T->Rear;
}
FTransform FTopples10::Carry(int32 Section,double Z) const
{
 const auto* T=Find(Section);
 return T&&T->Built&&T->StoreyAt(Z)>=T->Hinge?T->Move[1]:FTransform::Identity;
}
bool FTopples10::Break(AZeroRunner& G,int32 Section,int32 Group)
{
 auto* T=Find(Section);
 if(!T||T->Fallen>=0.f)return false;
 if(!T->Built)T->Build(G,MAX_int32);
 T->Fallen=0.f;T->Group=Group;
 T->WaitUp=T->Manner.HoldUp;T->WaitDown=T->Manner.HoldDown;
 Last13=T->Manner.Kind;++Manners13[int32(T->Manner.Kind)];
 if(!Rigid13::Old())for(int32 S=0;S<=T->Floors;++S){
  FVector P,Half;FQuat Q;
  if(T->Storey13(G,S,P,Q,Half))T->Cores.Add(S,Rigid13::Make(G,P,Q,Half,0.,false));
 }
 UE_LOG(LogTemp,Display,TEXT("Manner13 section %d kind %d hinge %d of %d lean %.2f turn %.2f hold %.2f %.2f"),Section,int32(T->Manner.Kind),T->Hinge,T->Floors,T->Manner.Lean,T->Manner.Turn,T->Manner.HoldUp,T->Manner.HoldDown);
 // Everything that has not let go yet stays in sight. Shop furniture has just been thrown out.
 for(auto& R:T->Riders)if(auto* C=R.Comp.Get())C->SetVisibility(true);
 for(auto& C:T->Clones)if(C.Source.IsValid()&&C.Source->ComponentHasTag("Furniture"))
  for(int32 J=0;J<C.Storey.Num();++J)T->HideItem(G,C,J);
 return true;
}
bool FTopples10::Tick(AZeroRunner& G,float D)
{
 using namespace Topple10;
 Scatter.Tick(G,D);
 if(D<=0.f)return Live.Num()>0;
 const double Begin=FPlatformTime::Seconds();
 for(int32 I=Live.Num()-1;I>=0;--I){
  const auto Hold=Live[I]; // Release may reach the city again.
  auto& T=*Hold;
  const auto& B=G.City[T.Section];
  if(T.Fallen<0.f&&!B.Down&&B.Delay<0.f){ // The queue was cancelled.
   for(auto& C:T.Hidden)if(C.IsValid())C->SetVisibility(true);
   T.Finish(G);Live.RemoveAt(I);continue;
  }
  const bool Froze=G.Crushed&&T.Fallen<0.f;
  if(!Froze)T.Age+=D;
  auto Timed=[this](int32 K,auto&& Work){
   const double From=FPlatformTime::Seconds();Work();
   PartMs[K]=FMath::Max(PartMs[K],(FPlatformTime::Seconds()-From)*1000.);
  };
  if(!T.Built)Timed(1,[&]{T.Build(G,T.Age>Shock?MAX_int32:7);});
  if(T.Fallen<0.f){
   const float S=FMath::Clamp((T.Age-Shock)/FMath::Max(.2f,T.Lead-Shock),0.f,1.f);
   // Slip and hold: each creak lets it drop a little further.
   const double Curve=(FMath::Exp(Bend*S)-1.)/(FMath::Exp(Bend)-1.);
   const double Steps=(Ease(.06,.13,S)+Ease(.40,.48,S)+Ease(.72,.80,S))/3.;
   const double Was=T.Angle;
   T.Angle=T.Most*(.80*Curve+.20*Steps*S);
   if(!Froze)T.Rate=FMath::Max(0.,(T.Angle-Was)/D);
   T.Sunk=9.*Curve;
   T.Yaw=T.Manner.Turn*.10*Curve;
   // The recorded collapse begins with a groan. Its crash meets the break.
   static constexpr float Early[]={0.f,1.f,.5f,.5f};
   const bool Far=FVector::DistSquared(B.P,G.Eye)>FMath::Square(4000.);
   const int32 Style=FMath::Clamp(B.ElevationStyle,0,3);
   if(!T.Rung&&!Froze&&T.Lead-T.Age<=(Far?.3f:Early[Style])+D){
    static const TCHAR* const Names[]={TEXT("Fall_Concrete"),TEXT("Fall_Steel"),TEXT("Fall_Brick"),TEXT("Fall_Glass")};
    T.Rung=true;
    G.Cue42(Far?TEXT("Fall_Far"):Names[Style],"collapse10",B.P+B.R.RotateVector(FVector(0,-60,FMath::Min(B.H*.4,1300.))),1.f);
   }
   if(T.Built)for(int32 J:T.Signs)if(!T.Kits.Contains(J)){Timed(5,[&]{T.Gather(G,J);});break;}
   if(!Froze)T.Creak(G,D,S);
  }else{
   T.Fallen+=D;
   const double Tall=FMath::Max(300.,B.H-ShopTop-StoreyHigh*(T.Hinge-1));
   const auto& How=T.Manner;
   T.Rate=FMath::Min(T.Rate+(.30+1.05*T.Fallen)*How.Tip*D,FMath::Clamp(900./Tall,.30,.62)*FMath::Min(1.35,How.Tip+.12));
   // The top lands in its own street, not in the house across it.
   const double Limit=FMath::Asin(FMath::Clamp(How.Reach/Tall,.2,.72));
   T.Rate*=FMath::Clamp((Limit-T.Angle)/(.35*Limit),0.,1.);
   T.Angle+=T.Rate*D;
   T.Sinking=FMath::Min(T.Sinking+How.Sink*D,How.SinkMost);T.Sunk+=T.Sinking*D;
   T.Slide=FMath::Min(T.Slide+How.Slide*D,How.SlideMost);T.Slid+=T.Slide*D;
   const double Was=T.Yaw;
   T.Yaw=How.Turn*(.10+.90*Ease(0.,1.9,T.Fallen));T.YawRate=(T.Yaw-Was)/D;
  }
  Timed(4,[&]{T.Pose(G);});
  if(T.Fallen>=0.f){
   const int32 Upper=T.Floors+2-T.Hinge;
   const float Pace=FMath::Clamp(2.1f/Upper,.14f,.26f)*T.Manner.PaceUp;
   T.WaitUp-=D;T.WaitDown-=D;
   // Its signs let go just before a storey does, one a frame.
   if(T.Due<0&&T.WaitUp>D&&T.WaitDown>D)for(int32 K=0;K<T.Signs.Num();++K){
    const auto* Kit=T.Kits.Find(T.Signs[K]);
    if(!Kit||(Kit->Storey!=T.Above13()&&Kit->Storey!=T.NextDown))continue;
    const FVector Out=B.R.RotateVector(FVector(T.Dice.FRandRange(-60.f,60.f),(T.Rear?1.:-1.)*T.Dice.FRandRange(40.f,190.f),T.Dice.FRandRange(-40.f,60.f)));
    Timed(5,[&]{T.ThrowSign(G,T.Signs[K],Out);});
    T.Signs.RemoveAtSwap(K);break;
   }
   // The solver and its tail have a fixed size. A crowded street waits a moment.
   const bool Space=G.Runout.Num()<200||T.Fallen>3.f;
   if(T.Due>=0){const int32 Storey=T.Due;T.Due=-1;Timed(3,[&]{T.Crumble(G,Storey);});}
   else if(Space&&T.WaitUp<=0.f&&T.NextUp<=T.Floors+1){T.Due=T.Above13();++T.NextUp;Timed(2,[&]{T.Release(G,T.Due);});T.WaitUp+=Pace;}
   else if(Space&&T.WaitDown<=0.f&&T.NextDown>=0){T.Due=T.NextDown--;Timed(2,[&]{T.Release(G,T.Due);});T.WaitDown+=T.Manner.PaceDown;}
   if(auto* C=T.Crush.Get();C&&T.Fallen>.05f&&C->IsVisible()){
    C->SetVisibility(false,true);T.Snap11(G);
   }
   if(T.NextUp>T.Floors+1&&T.NextDown<0&&T.Due<0){T.Finish(G);Live.RemoveAt(I);}
  }
 }
#if !UE_BUILD_SHIPPING
 static const bool Probe13=FParse::Param(FCommandLine::Get(),TEXT("ZeroOverlap13"));
 if(Probe13&&GFrameCounter%6==0&&(Live.Num()||Scatter.Active.Num()||G.Masonry.Num()))Rigid13::Measure(G,Overlap13);
#endif
 Meet13(G);
 WorstMs=FMath::Max(WorstMs,(FPlatformTime::Seconds()-Begin)*1000.);
 return Live.Num()>0;
}
// R13. A house that goes over in one piece used to close over people like a box without a bottom, and they lived.
void FTopples10::Meet13(AZeroRunner& G)
{
 if(Rigid13::Old()||G.Screen!=EScreen::Run)return;
 for(const auto& One:Live)for(int32 Who=0;Who<2;++Who){
  if(Who?!G.Versus8||!G.Rival8||!G.Rival8->Alive()||!G.Duel8||G.Duel8->Stage!=EStage8::Fight:bool(G.Crushed))continue;
  const FVector Head=(Who?G.Rival8->Centre():G.GetActorLocation())+FVector(0.,0.,55.);
  FVector Speed;
  if(!One->Over13(G,Head,Speed))continue;
  if(Who){G.Rival8->Bury(nullptr,Head,Speed);G.RivalBuried8();}
  else G.Crush(Head,Speed,Speed.GetSafeNormal(),nullptr);
  if(Who?G.Rival8->Alive():!G.Crushed)continue; // A test that spares them.
  // What has not let go yet must not push the body about from the inside.
  for(int32 S=One->Hinge;S<=One->Floors;++S)One->Cores.Remove(S);
  UE_LOG(LogTemp,Display,TEXT("Meet13 the house of section %d came down on side %d at %.0f cm/s"),One->Section,Who,Speed.Size());
  return; // The round is decided, and the list may be gone.
 }
}
void FTopples10::Clear(AZeroRunner& G)
{
 for(auto& T:Live){
  for(auto& C:T->Hidden)if(C.IsValid())C->SetVisibility(true);
  for(auto& R:T->Riders)if(auto* C=R.Comp.Get())C->SetVisibility(true);
  for(int32 J:T->Signs)if(G.Circuits.IsValidIndex(J)&&G.Circuits[J].ReadyAfter<1.e8f)G.SetSignLevel(G.Circuits[J],1.f);
  T->Finish(G);
 }
 Live.Reset();Scatter.Clear();Tossing=nullptr;
}
