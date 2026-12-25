#include "Paint11.h"
#include "Zero.h"
#include "Rival8.h"
#include "Replay10.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/DrawElements.h"

namespace
{
// The parts of a body that can carry a wound, and how thick they are there.
struct FFlesh11{const TCHAR* Bone;double Radius;};
constexpr FFlesh11 Flesh11[]={{TEXT("head"),10.},{TEXT("neck_01"),7.},{TEXT("spine_05"),15.},{TEXT("spine_03"),14.},{TEXT("pelvis"),15.},
 {TEXT("upperarm_l"),7.},{TEXT("upperarm_r"),7.},{TEXT("lowerarm_l"),5.},{TEXT("lowerarm_r"),5.},{TEXT("thigh_l"),10.},{TEXT("thigh_r"),10.},
 {TEXT("calf_l"),7.},{TEXT("calf_r"),7.}};
float Real11(const AZeroRunner& G,float D)
{
 const auto* World=G.GetWorld();
 const float Scale=World&&World->GetWorldSettings()?World->GetWorldSettings()->GetEffectiveTimeDilation():1.f;
 return FMath::Clamp(D/FMath::Max(.02f,Scale),0.f,.12f);
}
}

USkeletalMeshComponent* FPaint11::Body(const AZeroRunner& G) const
{
 return Who==1?(G.Rival8?G.Rival8->Body.Get():nullptr):G.NovaBody6?G.NovaBody6.Get():G.GetMesh();
}

void FPaint11::Fatal11(AZeroRunner& G,int32 Side,const FVector& Point,const FVector& Velocity)
{
 Who=Side;
 auto* Skin=Body(G);
 if(!Skin||!Skin->GetSkeletalMeshAsset()||Point.ContainsNaN())return;
 // The nearest part of the body is the one that opens.
 double Near=1.e12;
 FVector Spot=Point;
 for(const auto& Part:Flesh11){
  const FVector P=Skin->GetBoneLocation(Part.Bone);
  const double L=FVector::Dist(P,Point)-Part.Radius;
  if(L<Near){
   Near=L;Bone=Part.Bone;
   Spot=P+(Point-P).GetSafeNormal(1.e-4,FVector::UpVector)*FMath::Min(Part.Radius,FVector::Dist(P,Point));
  }
 }
 const FTransform At=Skin->GetSocketTransform(Bone);
 Local=At.InverseTransformPosition(Spot);
 Away=(Spot-At.GetLocation()).GetSafeNormal(1.e-4,FVector::UpVector);
 // Paint leaves to the sides of the blow and a little up, never straight back into the slab.
 const FVector Blow=Velocity.GetSafeNormal(1.e-4,-FVector::UpVector);
 Away=(Away-Blow*Away.Dot(Blow)*.7+Blow*.22+FVector(0.,0.,.34)).GetSafeNormal(1.e-4,FVector::UpVector);
 Age=0.f;Spurts=0;Pooled=Again=false;Fatal=true;
 // Where it opened and where it runs down: the wound, and the chest under it.
 const FVector Into=(At.GetLocation()-Spot).GetSafeNormal(1.e-4,-FVector::UpVector);
 Splat(G,Spot,Into,FVector::ZeroVector,Bone==TEXT("head")?13.f:19.f,12.f,1,.35f,Skin,Bone);
 const FVector Chest=Skin->GetBoneLocation(TEXT("spine_05"));
 if(Bone!=TEXT("spine_05"))Splat(G,Chest+(Spot-Chest).GetSafeNormal()*14.,(Chest-Spot).GetSafeNormal(1.e-4,-FVector::UpVector),FVector::ZeroVector,15.f,12.f,3,.8f,Skin,TEXT("spine_05"));
 if(Bone!=TEXT("head")){
  const FVector Head=Skin->GetBoneLocation(TEXT("head"));
  Splat(G,Head+Away*9.+FVector(0.,0.,3.),-Away,FVector::ZeroVector,8.5f,10.f,6,.3f,Skin,TEXT("head"));
 }
 if(!Side)Screen(G,0,FMath::Max(3.f,FOrbit10::Length-.5f),1.7f);
 UE_LOG(LogTemp,Display,TEXT("Paint11 side %d wound %s at %s away %s"),Side,*Bone.ToString(),*Spot.ToCompactString(),*Away.ToCompactString());
}

void FPaint11::Graze(AZeroRunner& G,int32 Side,const FVector& Point,const FVector& Velocity)
{
 const FVector Blow=Velocity.GetSafeNormal(1.e-4,FVector::ForwardVector);
 Throw(G,Point,(Blow*-.35+FVector(0.,0.,.55)).GetSafeNormal(),14,190.f,.75f,.8f);
 if(!Side)Screen(G,1,.55f,.7f);
}

void FPaint11::Throw(AZeroRunner& G,const FVector& P,const FVector& Way,int32 Count,float Speed,float Spread,float Size)
{
 if(G.Quality==0)Count/=2;
 for(int32 I=0;I<Count&&Drops.Num()<MostDrops;++I){
  auto& D=Drops.AddDefaulted_GetRef();
  // A few heavy ones and many fine ones.
  const float Fine=Dice.FRand();
  D.Radius=Size*FMath::Lerp(.17f,1.15f,Fine*Fine*Fine);
  D.P=P+Dice.VRand()*2.5;
  D.V=(Way+Dice.VRand()*Spread*Dice.FRand()).GetSafeNormal()*Speed*Dice.FRandRange(.35f,1.25f)*(1.25f-.35f*Fine);
  ++Flown;
 }
}

void FPaint11::Spurt(AZeroRunner& G,float Power)
{
 auto* Skin=Body(G);
 if(!Skin)return;
 const FVector P=Skin->GetSocketTransform(Bone).TransformPosition(Local);
 Throw(G,P+Away*3.,Away,int32(64*Power),float(430*FMath::Sqrt(Power)),.85f,FMath::Lerp(.8f,1.15f,Power));
}

void FPaint11::Splat(AZeroRunner& G,const FVector& P,const FVector& Into,const FVector& Along,float Size,float Deep,int32 Cell,float Time,USceneComponent* On,FName Socket)
{
 auto* Source=G.Mat("Paint11");
 if(!Source||Into.IsNearlyZero())return;
 if(Splats.Num()>=MostSplats){
  // The finest and oldest mark on the street makes room. Marks on the body stay.
  const int32 Loose=Splats.IndexOfByPredicate([](const FSplat& S){return !S.Decal.IsValid()||S.Decal->GetAttachSocketName().IsNone();});
  const int32 Pick=FMath::Max(0,Loose);
  if(auto* C=Splats[Pick].Decal.Get())C->DestroyComponent();
  Splats.RemoveAt(Pick);
 }
 auto* C=NewObject<UDecalComponent>(&G);
 FVector Side=FVector::VectorPlaneProject(Along,Into);
 const double Pull=FMath::Clamp(Side.Size()/420.,0.,1.);
 if(Side.IsNearlyZero(1.)){FVector Other;Into.FindBestAxisVectors(Side,Other);Side=Side.RotateAngleAxis(Dice.FRandRange(0.f,360.f),Into);}
 // A drop that comes in flat leaves a long mark.
 C->DecalSize=FVector(Deep,Size*(1.+.75*Pull),Size*(1.-.22*Pull));
 C->SetAbsolute(!On,!On,true);
 C->SetupAttachment(On?On:G.GetRootComponent(),On?Socket:NAME_None);
 C->SetSortOrder(12+Splats.Num()%8);
 C->SetFadeScreenSize(.0015f);
 auto* Skin=UMaterialInstanceDynamic::Create(Source,C);
 Skin->SetScalarParameterValue("Cell",float(Cell));
 Skin->SetScalarParameterValue("Grow",0.f);
 C->SetDecalMaterial(Skin);
 C->RegisterComponent();
 C->SetWorldLocationAndRotation(P,FRotationMatrix::MakeFromXY(Into,Side).ToQuat());
 auto& S=Splats.AddDefaulted_GetRef();
 S.Decal=C;S.Skin=Skin;S.Time=Time;
 ++(On?Stains:Landed);
}

void FPaint11::Pool(AZeroRunner& G)
{
 auto* Skin=Body(G);
 if(!Skin)return;
 // Under the middle of the body, on whatever carries it. The volume starts below the hip.
 const FVector Hip=(Skin->GetBoneLocation(TEXT("pelvis"))+Skin->GetBoneLocation(TEXT("spine_03")))*.5;
 const FVector Wound=Skin->GetSocketTransform(Bone).TransformPosition(Local);
 FVector P=FMath::Lerp(Hip,Wound,.45);
 P.Z=Hip.Z-16.-46.;
 Splat(G,P,-FVector::UpVector,FVector::ZeroVector,96.f,46.f,7,4.2f);
 Splat(G,FVector(Wound.X,Wound.Y,P.Z)+FVector(Dice.FRandRange(-24.f,24.f),Dice.FRandRange(-24.f,24.f),0.),-FVector::UpVector,FVector::ZeroVector,68.f,46.f,5,2.6f);
}

void FPaint11::Fly(AZeroRunner& G,float D)
{
 if(Drops.IsEmpty()){
  if(auto* C=Cloud.Get();C&&C->IsVisible())C->SetVisibility(false);
  return;
 }
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 FCollisionQueryParams Skip(SCENE_QUERY_STAT(Paint11),false,&G);
 if(G.Rival8){Skip.AddIgnoredActor(G.Rival8.Get());if(G.Rival8->Driver)Skip.AddIgnoredActor(G.Rival8->Driver.Get());}
 if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
 if(G.NovaActor6)Skip.AddIgnoredActor(G.NovaActor6.Get());
 for(int32 I=Drops.Num()-1;I>=0&&D>0.f;--I){
  auto& A=Drops[I];
  A.Age+=D;
  A.V.Z-=980.*D;
  A.V*=FMath::Exp(-.35*D);
  const FVector To=A.P+A.V*D;
  FHitResult Hit;
  if(G.GetWorld()->LineTraceSingleByObjectType(Hit,A.P,To+A.V.GetSafeNormal()*A.Radius,Mask,Skip)){
   if(!Hit.bStartPenetrating&&A.Radius>.42f){
    // Rubble that is still falling takes no paint, or the mark would hang in the air.
    const auto* On=Hit.GetComponent();
    if(!On||On->GetComponentVelocity().SizeSquared()<900.)
     Splat(G,Hit.ImpactPoint,-FVector(Hit.ImpactNormal),A.V,FMath::Clamp(A.Radius*Dice.FRandRange(19.f,32.f),9.f,36.f),9.f,Dice.RandRange(0,6),.09f);
   }
   Drops.RemoveAtSwap(I,1,EAllowShrinking::No);
   continue;
  }
  A.P=To;
  if(A.Age>2.6f||A.P.Z<G.PavingZ(A.P)-20.)Drops.RemoveAtSwap(I,1,EAllowShrinking::No);
 }
 auto* C=Cloud.Get();
 if(!C){
  if(!G.Mat("Drop11")||!G.MeshFor("Sphere"))return;
  C=NewObject<UInstancedStaticMeshComponent>(&G);
  C->SetMobility(EComponentMobility::Movable);
  C->SetupAttachment(G.GetRootComponent());
  C->SetAbsolute(true,true,true);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetStaticMesh(G.MeshFor("Sphere"));
  C->SetMaterial(0,G.Mat("Drop11"));
  C->SetCastShadow(false);
  C->RegisterComponent();
  TArray<FTransform> Hidden;
  Hidden.Init(FTransform(FQuat::Identity,FVector(0.,0.,-400.),FVector(.0001)),MostDrops);
  C->AddInstances(Hidden,false,true,false);
  Cloud=C;
 }
 if(!C->IsVisible())C->SetVisibility(true);
 TArray<FTransform> Draw;
 Draw.Reserve(MostDrops);
 for(int32 I=0;I<MostDrops;++I){
  if(!Drops.IsValidIndex(I)){Draw.Emplace(FQuat::Identity,FVector(0.,0.,-400.),FVector(.0001));continue;}
  const auto& A=Drops[I];
  // A thread while it is fast, a bead when it slows down.
  const double Speed=A.V.Size(),Long=A.Radius*(1.+FMath::Min(5.5,Speed*.0085)*FMath::Clamp(1.6-A.Age*1.3,.35,1.)),Thin=A.Radius*FMath::Lerp(1.,.62,FMath::Min(1.,Speed/500.));
  Draw.Emplace(FRotationMatrix::MakeFromX(A.V.GetSafeNormal(1.e-4,FVector::UpVector)).ToQuat(),A.P,FVector(Long,Thin,Thin)*.02);
 }
 C->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
}

void FPaint11::Screen(AZeroRunner& G,int32 Kind,float Dry,float Fade)
{
 // Tests that count pixels of the plain interface keep a clean glass.
 auto* Source=G.Mat("Ink11");
 if(!Source||G.Test)return;
 struct FMark{float X,Y,Size;int32 Cell;float Delay;};
 static constexpr FMark Full[]={
  {.075f,.16f,.98f,0,0.f},{.945f,.13f,.86f,2,.05f},{.89f,.79f,.80f,5,.10f},{.33f,.02f,.56f,1,.04f},{.055f,.76f,.66f,4,.13f},
  {.69f,-.01f,.50f,3,.16f},{.60f,.95f,.46f,6,.21f},{.29f,.92f,.42f,1,.26f},{.985f,.46f,.46f,6,.30f},{.21f,.43f,.22f,3,.09f},{.77f,.34f,.19f,4,.19f}};
 static constexpr FMark Rim[]={{.02f,.30f,.34f,6,0.f},{.97f,.62f,.30f,3,.04f},{.88f,.02f,.24f,4,.07f}};
 static constexpr FMark Lens[]={{.90f,.20f,.30f,1,0.f},{.08f,.70f,.36f,4,.05f},{.24f,.10f,.16f,6,.08f},{.73f,.84f,.20f,3,.12f}};
 const TConstArrayView<FMark> Marks=Kind==0?MakeArrayView(Full):Kind==1?MakeArrayView(Rim):MakeArrayView(Lens);
 if(Kind==0||GlassAge>DryAt)Glass.Reset();
 if(Glass.IsEmpty()){GlassAge=0.f;Rewinding=false;}
 DryAt=GlassAge+Dry;DryFor=Fade;
 for(const auto& M:Marks){
  if(Glass.Num()>=14)break;
  auto One=MakeUnique<FGlass>();
  auto* Skin=UMaterialInstanceDynamic::Create(Source,&G);
  One->Skin.Reset(Skin);
  const bool Flip=Kind&&Dice.FRand()<.5f;
  One->At=FVector2f((Flip?1.f-M.X:M.X)+Dice.FRandRange(-.022f,.022f),M.Y+Dice.FRandRange(-.022f,.022f));
  One->Size=M.Size*Dice.FRandRange(.9f,1.12f);
  One->Delay=GlassAge+M.Delay;
  One->Run=Dice.FRandRange(.55f,1.f);
  Skin->SetScalarParameterValue("Cell",float(M.Cell));
  Skin->SetScalarParameterValue("Turn",Dice.FRandRange(0.f,UE_TWO_PI));
  Skin->SetScalarParameterValue("Seed",Dice.FRandRange(1.f,90.f));
  Skin->SetScalarParameterValue("Tall",Tall);
  Skin->SetScalarParameterValue("Grow",0.f);
  Skin->SetScalarParameterValue("Drip",0.f);
  One->Brush.SetResourceObject(Skin);
  One->Brush.ImageSize=FVector2D(256.,256.*Tall);
  One->Brush.DrawAs=ESlateBrushDrawType::Image;
  Glass.Add(MoveTemp(One));
 }
}

void FPaint11::Tick(AZeroRunner& G,float D)
{
 const float Real=Real11(G,D);
 const bool Tape=G.Tape10&&G.Tape10->Playing;
 if(Tape&&Fatal){
  // The kill cam starts before the blow. Nothing red is there until it lands again.
  const bool Struck=G.Tape10->S>=0.;
  if(!Struck&&!Again){
   Again=true;Drops.Reset();
   for(auto& S:Splats)if(auto* C=S.Decal.Get())C->SetVisibility(false);
   Glass.Reset();
  }
  if(Struck&&Again){
   Again=false;Age=0.f;Spurts=0;
   for(auto& S:Splats)if(auto* C=S.Decal.Get()){C->SetVisibility(true);S.Age=0.f;}
   if(!Who)Screen(G,2,2.2f,1.2f);
  }
 }
 if(Age>=0.f&&!Again){
  Age+=D;
  // Three beats of a heart, each weaker.
  static constexpr float When[]={0.f,.24f,.52f,.86f},Power[]={1.f,.55f,.36f,.2f};
  while(Spurts<UE_ARRAY_COUNT(When)&&Age>=When[Spurts]){Spurt(G,Power[Spurts]);++Spurts;}
  if(!Pooled&&Age>.7f){Pooled=true;Pool(G);}
  if(Age>6.f)Age=-1.f;
 }
 Fly(G,D);
 for(auto& S:Splats)if(S.Age<S.Time){
  S.Age+=D;
  const float U=FMath::Clamp(S.Age/S.Time,0.f,1.f);
  if(auto* Skin=S.Skin.Get())Skin->SetScalarParameterValue("Grow",S.Most*(1.f-FMath::Square(1.f-U)));
 }
 if(Glass.IsEmpty())return;
 GlassAge+=Rewinding?-Real*2.6f:Real;
 for(auto& One:Glass){
  const float T=GlassAge-One->Delay;
  One->Grow=1.12f*(1.f-FMath::Pow(1.f-FMath::Clamp(T/.15f,0.f,1.f),3.f));
  One->Drip=One->Run*(1.f-FMath::Exp(-FMath::Max(0.f,T-.12f)*.62f));
  One->Dry=Rewinding?FMath::Min(One->Dry,FMath::SmoothStep(DryAt,DryAt+DryFor,GlassAge)):FMath::SmoothStep(DryAt,DryAt+DryFor,GlassAge);
  if(auto* Skin=One->Skin.Get()){
   Skin->SetScalarParameterValue("Grow",One->Grow);
   Skin->SetScalarParameterValue("Drip",One->Drip);
   Skin->SetScalarParameterValue("Dry",One->Dry);
  }
 }
 if(GlassAge>DryAt+DryFor||(Rewinding&&GlassAge<=0.f)){Glass.Reset();Rewinding=false;}
}

void FPaint11::Paint(const FGeometry& Geo,FSlateWindowElementList& Out,int32& Layer) const
{
 const FVector2f Size(Geo.GetLocalSize());
 for(const auto& One:Glass){
  if(One->Grow<=.01f||One->Dry>=.999f)continue;
  // The hit itself: the mark is a little larger for an instant.
  const float Pop=1.f+.10f*FMath::Exp(-FMath::Max(0.f,GlassAge-One->Delay)*16.f);
  const float Wide=One->Size*Size.Y*Pop;
  const FVector2f At(One->At.X*Size.X-Wide*.5f,One->At.Y*Size.Y-Wide*.5f);
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(Wide,Wide*Tall),FSlateLayoutTransform(At)),&One->Brush,ESlateDrawEffect::None,FLinearColor::White);
 }
}

void FPaint11::Clear()
{
 for(auto& S:Splats)if(auto* C=S.Decal.Get())C->DestroyComponent();
 Splats.Reset();Drops.Reset();
 if(!Rewinding)Glass.Reset();
 if(auto* C=Cloud.Get())C->SetVisibility(false);
 Who=INDEX_NONE;Age=-1.f;Spurts=0;Pooled=Again=Fatal=false;
}
