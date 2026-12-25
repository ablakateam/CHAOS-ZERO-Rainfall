#include "Zero.h"
#include "City37.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

// One contact classification for the first hit, bounces and secondary breakage.
// Prioritize authored object semantics over a mixed mesh's first material slot.
int AZeroRunner::SurfaceOf(const FHitResult& Hit) const
{
 if(auto* Collection=Cast<UGeometryCollectionComponent>(Hit.GetComponent())){
  const auto* Group=GC5.FindByPredicate([Collection](const FCluster5& F){return F.Component.Get()==Collection;});
  return Group?Group->Surface:0;
 }
 auto* C=Cast<UStaticMeshComponent>(Hit.GetComponent());
 if(!C||!C->GetStaticMesh())return 0;
 const FName Asset=C->GetStaticMesh()->GetFName();
 if((Asset=="Substation03"&&C->ComponentHasTag(TEXT("StreetWreck")))||
    C->ComponentHasTag(TEXT("ElectricalPanel5")))return 7;
 if(Asset=="Can33")return 6;
 if(C->GetStaticMesh()->GetName().StartsWith(TEXT("Shard45_")))return 2;
 if(C->ComponentHasTag("Wood33"))return 4;
 if(C->ComponentHasTag("Girder33"))return 1;
 if(C->ComponentHasTag("RefuseBag")||C->ComponentHasTag("OfficeChair33")||C->ComponentHasTag("Papers33")||
    Asset=="Slip33"||Asset=="Film33")return 3;
 if(C->ComponentHasTag("OfficeDesk33")||C->ComponentHasTag("OfficeShelf33"))return 4;
 if(C->ComponentHasTag("TaskLamp33")||Asset=="Bin33"||C->ComponentHasTag("StreetProp")||
    C->ComponentHasTag("StreetWreck")||C->ComponentHasTag("Furniture"))return 1;
 const auto* Mat0=C->GetMaterial(0);
 const FName K=Mat0?Mat0->GetFName():NAME_None;
 if(K=="M_GC5_Panel_Surface")return 7;
 if(K=="M_GC5_Glass_Surface")return 2;
 if(K=="M_GC5_Wood_Surface")return 4;
 if(K=="M_Steel45"||K=="M_GC5_Metal_Surface")return 1;
 if(K=="M_Grain45")return 4;
 if(K=="M_Pane"||K=="M_Window"||K=="M_Glass45"||K=="M_Glass"||K=="M_Lite32")return 2;
 if(K=="M_Waste"||K=="M_Fabric"||K=="M_Twill"||K=="M_Canvas03")return 3;
 if(K=="M_Asphalt"||K=="M_Road"||(K=="M_Ink"&&Hit.ImpactPoint.Z<4&&Hit.ImpactNormal.Z>.68))return 5;
 if(const auto* I=Owners.Find(C);I&&City.IsValidIndex(*I)){
  const auto& B=City[*I];
  if(B.Type==EBlockType::Tower){
   // The upper glass sits just forward of the shared structural collision hull.
   const auto Local=B.R.UnrotateVector(Hit.ImpactPoint-B.P);
   if(Local.Z>566&&Local.Z<B.H&&Local.Y>-10&&Local.Y<3){
    const int Floor=FMath::FloorToInt((Local.Z-510.)/370.);
    const auto Height=Local.Z-510.-370.*Floor;
    const int Column=FMath::RoundToInt(Local.X/292.);
    const double X=Local.X-292.*Column;
    const int Style=B.ElevationStyle;
    if(Height>270.&&Height<356.&&FMath::Abs(X)<143.)return (Style==0||Style==2)?1:0;
    if(Height>=61.&&Height<=267.&&FMath::Abs(X)<134.){
     if(Style==3&&Column==1&&Floor%3==2)return 1;
     if(FMath::Abs(X-(Style==0?0.:Style==1?41.:-42.))<3.3||
        FMath::Abs(Height-(Style==2?111.:218.))<3.)return 1;
     return 2;
    }
   }else if(Local.Z>566.&&Local.Z<B.H){
    const int Floor=FMath::FloorToInt((Local.Z-510.)/370.);
    const double DZ=Local.Z-674.-370.*Floor;
    if(FMath::Abs(Local.X)>470.&&FMath::Abs(DZ)<92.5){
     const int Bay=FMath::RoundToInt((Local.Y-243.)/306.);
     const double DY=FMath::Abs(Local.Y-243.-306.*Bay);
     if(Bay>=0&&Bay<=2&&DY<126.){
      if((Bay==B.ElevationStyle&&Floor%4==1)||DY<3.||(Floor<4&&FMath::Abs(DZ-40.)<2.5))return 1;
      return 2;
     }
    }
    if(Local.Y>1120.&&FMath::Abs(DZ)<91.&&FMath::Abs(Local.X)<411.&&
       FMath::Abs(FMath::Fmod(Local.X+416.,208.)-104.)<98.5)return 2;
   }
  }
 }
 if(Asset=="Flake33"||K=="M_Frame32"||K=="M_Panel32"||K=="M_Slate"||K=="M_Brass"||
    K=="M_Trim"||K=="M_Rust"||K=="M_Band"||K=="M_Ink"||K=="M_Blue"||K=="M_EnamelRed"||K=="M_EnamelIvory")return 1;
 return 0;
}

void AZeroRunner::SurfaceContact(int S,FVector P,FVector N,float Speed)
{
 const float Energy=FMath::Clamp(Speed*.00037f,.16f,1.f);
 const float Gain=.27f+Energy*.43f;
 const float Pitch=PaperRandom.FRandRange(.90f,1.11f);
 switch(S){
  case 6: Sound("Tin",P,Gain,2,Pitch);break;
  case 7: // A live electrical break adds one burst in UpdateGC5.
  case 1:
   ++MetalHits;FX(1,P+N*2.,.58f+.34f*Energy);
   BreakCue(EBreakCue::Girder,P,.115f+.117f*Energy,16.f);break;
  case 2:
   ++GlassHits;FX(2,P+N*3.,.77f);
   Layers5.Glass(*this,P,N,Energy);
   // Preserve the contact priority while giving the pane its own audible attack.
   BreakCue(EBreakCue::Pane,P,.32f+.31f*Energy,1.2f,1.2f*(.092f+.066f*Energy));break;
  case 3:
   ++PlasticHits;Sound("Paper",P,Gain,2,Pitch);break;
  case 4:
   ++WoodHits;Sound("Wood_Hit",P,Gain,2,Pitch);break;
  case 5:
   Sound(Life37&&Life37->Film38(*this,P,PavingZ(P))>=1.85?"Splash":"Contact",P,Gain);break;
  default:
   ++RockHits;FX(0,P+N*2.,.71f);Layers5.Crack(*this,P,N,Energy);Sound("Concrete_Hit",P,Gain);break;
 }
}

// Keeps the street audit inspectable in every packaged QA run. Test a representative
// contact on each instance batch, then exercise the actual collision in Proof.
void AZeroRunner::InspectStreet()
{
 FString Rows33=TEXT("section,asset,finish,instances,contact,blocking,tag\n");
 TInlineComponentArray<UInstancedStaticMeshComponent*> Groups(Block);
 static const TCHAR* SurfaceName[]={TEXT("masonry"),TEXT("metal"),TEXT("glass"),TEXT("soft"),TEXT("wood"),TEXT("wet"),TEXT("can"),TEXT("panel")};
 for(auto* C:Groups){
  if(!C->GetStaticMesh()||C->GetInstanceCount()==0)continue;
  FTransform T;C->GetInstanceTransform(0,T,true);
  FHitResult Hit;Hit.Component=C;Hit.Item=0;Hit.ImpactPoint=T.GetLocation();Hit.ImpactNormal=FVector::UpVector;
  const int* I=Owners.Find(C);
  const bool Solid=C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block&&C->IsCollisionEnabled();
  Rows33+=FString::Printf(TEXT("%d,%s,%s,%d,%s,%d,%s\n"),I?*I:-1,*C->GetStaticMesh()->GetName(),
    *GetNameSafe(C->GetMaterial(0)),C->GetInstanceCount(),Solid?SurfaceName[SurfaceOf(Hit)]:TEXT("detail"),int(Solid),
    C->ComponentTags.IsEmpty()?TEXT("-"):*C->ComponentTags[0].ToString());
 }
 FFileHelper::SaveStringToFile(Rows33,*(Folder/"street.csv"));
}

// The bag tears locally. Its contents use low masses and high drag, and never
// register as structural bodies. Discarded paper flutters before settling.
void AZeroRunner::Litter(FVector P,FVector Kick,int Kind)
{
 const int Count=Kind==0?15:Kind==1?9:6;
 for(int i=0;i<Count;i++){
  if(Bits.Num()>=128){HandOff(Bits[0].Model.Get(),false);Bits.RemoveAt(0);}
  const bool Can=Kind!=3&&(Kind==2?i<4:i==4||i==8);
  const bool Film=Kind==0&&i<4;
  const double Mult=PaperRandom.FRandRange(.68f,1.17f);
  const FVector Size=Can?FVector(6.7,6.7,11.8):(Film?FVector(28,23,7):FVector(16,10,3.6))*Mult;
  const FVector Scatter=PaperRandom.VRand();
  const FVector Spawn=P+Scatter*19.+FVector(0,0,12.+i*2.1);
  auto* A=Part(Can?"Can33":Film?"Film33":"Slip33",Can||Film?"Kit":i%4?"White":"Paint",Spawn,Size,Scatter.Rotation(),true);
  auto* C=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
  C->SetCollisionProfileName("PhysicsActor");
  for(auto Ch:{ECC_Pawn,ECC_Camera,ECC_Visibility,ECC_PhysicsBody})C->SetCollisionResponseToChannel(Ch,ECR_Ignore);
  C->SetSimulatePhysics(true);
  C->SetMassOverrideInKg(NAME_None,Can?.094f:Film?.019f:.008f);
  C->SetLinearDamping(Can?.35f:Film?2.4f:3.8f);
  C->SetAngularDamping(Can?.37f:1.12f);
  C->SetPhysicsLinearVelocity((Kick+Scatter*PaperRandom.RandRange(165,388)+FVector(0,0,PaperRandom.RandRange(198,438)))*(Can?.71:1.));
  C->SetPhysicsAngularVelocityInDegrees(PaperRandom.VRand()*PaperRandom.RandRange(276,734));
  FBit& Bit=Bits.AddDefaulted_GetRef();Bit.Model=A;Bit.Surface=Can?6:3;
  if(Can)++CanBits;else if(Film)++SoftBits;else ++PaperBits;
 }
 PeakBits=FMath::Max(PeakBits,Bits.Num());
}
