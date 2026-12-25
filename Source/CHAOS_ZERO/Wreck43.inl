// Development only. Drive CharacterMovement and Throw via the normal Step.
#include "Components/CapsuleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

namespace Wreck43
{
constexpr const TCHAR* Families[]={
 TEXT("Kei03"),TEXT("Vend09"),TEXT("Gate"),TEXT("Sign"),TEXT("Pole03"),TEXT("Slab"),
 TEXT("Span"),TEXT("Drink33"),TEXT("Utility33"),TEXT("Substation03"),TEXT("Salvage03"),
 TEXT("Yatai03"),TEXT("Barrier03"),TEXT("Hydrant03"),TEXT("Bin33")
};
constexpr int Lead=30,Drop=32,Walk=27,Release=Drop+Walk*4,Period=Release+45;
struct FTrial
{
 TWeakObjectPtr<AActor> Body;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Batch;
 TWeakObjectPtr<UStaticMesh> Mesh;
 int Item=INDEX_NONE;
 double Rise=0.;
 FVector Centre=FVector::ZeroVector,Extent=FVector::ZeroVector,Start=FVector::ZeroVector,Heading=FVector::ZeroVector;
};
static void Place(AZeroRunner& G,FVector P,FVector Direction)
{
 G.GetCharacterMovement()->StopMovementImmediately();
 const FRotator Rotation=Direction.GetSafeNormal2D().Rotation();
 G.SetActorLocationAndRotation(P,Rotation,false,nullptr,ETeleportType::TeleportPhysics);
 G.Look=FRotator(-14.,Rotation.Yaw,0.);
 G.RuinRunnerSet=false;
}
static UStaticMeshComponent* Root(AActor* A)
{
 return A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
}
static bool Break(AZeroRunner& G,FName Family,FTrial& Trial)
{
 // Break a real district prop/section and select its principal detached
 // hull. Test the same actor in a clear lane so a neighbouring fixture or
 // a second fragment cannot pass for contact with this instance.
 G.Start(2099);
 G.Follow=false;
 const bool Sign=Family=="Sign",Gate=Family=="Gate",Span=Family=="Span",Slab=Family=="Slab";
 for(int Index=0;Index<G.City.Num()&&G.Masonry.IsEmpty();++Index){
  const auto& B=G.City[Index];
  if(Sign||Gate||Span||Slab){
   if(Gate&&B.Type!=EBlockType::Gate)continue;
   if(Span&&B.Type!=EBlockType::Span)continue;
   if(Slab&&(B.Type!=EBlockType::Tower||B.P.Size2D()<3000.))continue;
   if(Sign&&(B.Type!=EBlockType::Street||!G.Circuits.ContainsByPredicate(
      [Index](const auto& S){return S.Section==Index&&S.bDoubleSided;})))continue;
   G.Collapse(Index);
   // Do not let a linked tower/bridge cascade reach the measuring lane.
   for(auto& Other:G.City)Other.Delay=-1.f;
  }else for(auto Ref:B.Solid){
   auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());
   if(!C||(!C->ComponentHasTag("Furniture")&&!C->ComponentHasTag("StreetProp")))continue;
   const FName Id=C->ComponentHasTag("Drink33")?FName("Drink33"):C->ComponentHasTag("Utility33")?FName("Utility33"):C->GetStaticMesh()->GetFName();
   if(Id!=Family||!C->GetInstanceCount())continue;
   G.BreakProp(C,0,Index,FVector(1300,0,0));
   break;
  }
 }
 for(auto& F:G.Masonry){
  auto* C=Root(F.Model.Get());
  if(!F.Large||!C)continue;
  if(Sign){
   if(!C->ComponentHasTag("Lightbox43"))continue;
  }else if(Gate||Span){
   if(!C->ComponentHasTag("Girder33"))continue;
  }else if(Slab){
   // Survey a floor deck, not the much taller wall cells of the same mesh family.
   const FVector Size=C->GetStaticMesh()->GetBounds().BoxExtent*2.*C->GetComponentScale();
   if(!C->GetStaticMesh()->GetName().StartsWith("Cell")||Size.Z>124.||Size.X<240.||Size.Y<240.)continue;
  }else if(!C->ComponentHasTag("StreetWreck"))continue;
  Trial.Body=F.Model;
  Trial.Mesh=C->GetStaticMesh();
  const FRotator R(0,0,Family=="Pole03"||Sign?90.:0.);
  const FVector P(0.,0.,355.);
  const FVector Offset=Trial.Mesh->GetBounds().Origin*C->GetComponentScale();
  // Never teleport a just-spawned Chaos handle across the district. It
  // can still have contacts or a pending initial transform at the source.
  // Re-register the same actor, hull, mass and channel settings in the lane.
  if(!C->IsSimulatingPhysics())return false;
  C->DestroyPhysicsState();
  C->SetWorldLocationAndRotation(P-R.RotateVector(Offset),R,false,nullptr,ETeleportType::TeleportPhysics);
  C->CreatePhysicsState();
  C->SetPhysicsLinearVelocity(FVector(0.,0.,-80.));
  C->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
  F.Previous=C->GetComponentTransform();F.Start=F.Previous.GetLocation();
  Place(G,{-465,0,96},FVector::ForwardVector);
  G.Look.Pitch=7.;
  return true;
 }
 return false;
}
static bool Blocking(AZeroRunner& G,UStaticMeshComponent* C,FVector Point,int Item)
{
 if(!C||!C->IsQueryCollisionEnabled()||C->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||
    C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block)return false;
 for(const auto Channel:{ECC_Pawn,ECC_Visibility}){
  FHitResult Hit;
  const FVector Offset(540,0,0);
  const auto Shape=Channel==ECC_Pawn?G.GetCapsuleComponent()->GetCollisionShape():FCollisionShape::MakeSphere(7.f);
  FVector P=Point;
  if(Item!=INDEX_NONE&&Channel==ECC_Pawn)P.Z=G.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.;
  if(!G.GetWorld()->SweepSingleByChannel(Hit,P-Offset,P+Offset,FQuat::Identity,Channel,Shape,
     FCollisionQueryParams(NAME_None,false,&G))||Hit.GetComponent()!=C||(Item!=INDEX_NONE&&Hit.Item!=Item))return false;
 }
 return true;
}
static bool Locate(AZeroRunner& G,FTrial& Trial)
{
 for(auto Ref:G.Ruins){
  auto* C=Cast<UInstancedStaticMeshComponent>(Root(Ref.Get()));
  if(!C||C->GetStaticMesh()!=Trial.Mesh.Get()||!C->ComponentHasTag("PersistentLarge"))continue;
  for(int I=0;I<C->GetInstanceCount();++I){
   FTransform Tx;
   if(!C->GetInstanceTransform(I,Tx,true))continue;
   const FVector P=Tx.TransformPosition(Trial.Mesh->GetBounds().Origin);
   if(P.Size2D()>3.)continue;
   Trial.Centre=P;Trial.Batch=C;Trial.Item=I;
   Trial.Extent=Trial.Mesh->GetBounds().TransformBy(Tx).BoxExtent;
   return Blocking(G,C,P,I);
  }
 }
 return false;
}
static bool Approach(AZeroRunner& G,FTrial& Trial,int Side)
{
 const FVector Axis=FRotator(0,90.*Side,0).Vector();
 FVector Point=Trial.Centre;
 Point.Z=G.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;
 FHitResult Hit;
 if(!G.GetWorld()->SweepSingleByChannel(Hit,Point+Axis*570.,Point-Axis*570.,FQuat::Identity,ECC_Pawn,
   G.GetCapsuleComponent()->GetCollisionShape(),FCollisionQueryParams(NAME_None,false,&G))||
   Hit.GetComponent()!=Trial.Batch.Get()||Hit.Item!=Trial.Item)return false;
 // Match the normal used by CharacterMovement for a swept capsule.
 // At a bevel this can differ from the impacted triangle normal.
 Trial.Heading=-Hit.Normal.GetSafeNormal2D();
 Trial.Start=Hit.Location-Trial.Heading*95.;
 if(Trial.Heading.Dot(Axis)>-.4)return false;
 Place(G,Trial.Start,Trial.Heading);
 return true;
}
template<class Test>
static void WalkTrial(AZeroRunner& G,int N,Test& Check,FString& Csv)
{
 static FTrial Trial;
 const int T=N%Period;
 const FName Family(Families[N/Period]);
 const FString Label=Family.ToString()+TEXT(" ");
 if(!T){
  Trial=FTrial();
  Check(Break(G,Family,Trial),Label+"released structural body");
 }
 if(T==3||T==7){
  auto* C=Root(Trial.Body.Get());
  if(C&&T==7){
   const int K=G.Masonry.IndexOfByPredicate([](const auto& F){return F.Model==Trial.Body;});
   if(K!=INDEX_NONE){G.HandOff(Trial.Body.Get(),G.Masonry[K].Large);G.Masonry.RemoveAtSwap(K);}
  }
  const bool Live=IsValid(C);
  const FVector P=Live?C->Bounds.Origin:FVector::ZeroVector;
  Check(Live&&C->IsSimulatingPhysics()==(T==3)&&P.Size2D()<3.&&Blocking(G,C,P,INDEX_NONE),
   Label+(T==3?"Chaos":"runout")+FString::Printf(TEXT(" blocks Pawn capsule and projectile, hull %s sim %d"),
    Live?*P.ToCompactString():TEXT("retired"),int(Live&&C->IsSimulatingPhysics())));
 }
 if(T<Drop)return;
 if(T==Drop)Check(Locate(G,Trial),Label+"retained ISM blocks Pawn capsule and projectile");
 if(!Trial.Batch.IsValid())return;
 auto* Batch=Trial.Batch.Get();
 if(T<Release){
  const int Side=(T-Drop)/Walk,Frame=(T-Drop)%Walk;
  if(!Frame){
   Trial.Rise=0.;
   Trial.Heading=FVector::ZeroVector;
   Check(Approach(G,Trial,Side),Label+FString::Printf(TEXT("approach %d hits intended instance"),Side));
  }
  const FVector P=G.GetActorLocation();
  Trial.Rise=FMath::Max(Trial.Rise,P.Z-Trial.Start.Z);
  const double Forward=(P-Trial.Start).Dot(Trial.Heading);
  const double Speed=G.GetVelocity().Size2D();
  FHitResult Stop;
  const bool Touch=G.GetWorld()->SweepSingleByChannel(Stop,P,P+Trial.Heading*3.,FQuat::Identity,ECC_Pawn,
    G.GetCapsuleComponent()->GetCollisionShape(),FCollisionQueryParams(NAME_None,false,&G))&&
    Stop.GetComponent()==Batch&&Stop.Item==Trial.Item&&!Stop.bStartPenetrating;
  Csv+=FString::Printf(TEXT("%d,%s,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.4f\n"),G.Frame-1,
    *Family.ToString(),Side,Frame,P.X,P.Y,P.Z,Forward,Speed,int(Touch),Touch?double(Stop.Distance):-1.);
  if(Frame==Walk-1){
   Check(Touch&&Forward>=86.&&Forward<=102.&&Speed<10.&&Trial.Rise<=2.&&G.GetCharacterMovement()->IsMovingOnGround(),
    Label+FString::Printf(TEXT("side %d frame %d advanced %.2f cm speed %.2f cm/s target gap %.3f cm rise %.3f cm"),
     Side,G.Frame-1,Forward,Speed,Touch?double(Stop.Distance):-1.,Trial.Rise));
  }else{
   G.GetCharacterMovement()->MaxWalkSpeed=225.f;
   // Keep pressing into the local contact even on a rounded edge.
   // Maintain full input and measure advance along the original heading.
   const FVector Inward=Touch?-Stop.Normal.GetSafeNormal2D():Trial.Heading;
   G.AddMovementInput(Inward.IsNearlyZero()?Trial.Heading:Inward);
  }
  G.ReviewFocus=P+Trial.Heading*89.;
  G.ReviewEye=G.ReviewFocus+(FVector::UpVector^Trial.Heading)*436.+FVector(0.,0.,111.);
 }else if(T<=Release+16){
  if(T==Release)Place(G,{-Trial.Extent.X-188.,0.,96.},FVector::ForwardVector);
  G.Charging=true;G.Power=FMath::Min(1.f,(T-Release+1)/16.f);
  G.AimAt(Trial.Centre+FVector(0,0,FMath::Min(5.,Trial.Extent.Z*.35)));
  if(T==Release+16)G.Throw();
 }else if(T==Period-1){
  FTransform Current;
  const bool Removed=!Batch->GetInstanceTransform(Trial.Item,Current,true)||
    FVector::Dist(Current.TransformPosition(Trial.Mesh->GetBounds().Origin),Trial.Centre)>3.;
  Check(Removed&&G.Rebreaks>0,Label+"stone hit the tested ISM and reactivated or split it");
 }
}
#include "Rust43.inl"

template<class Test,class Store>
static void Tick(AZeroRunner& G,Test& Check,Store& Save)
{
 static FString Csv;
 const bool Rust=FParse::Param(FCommandLine::Get(),TEXT("ZeroRust43"));
 const bool Side=FParse::Param(FCommandLine::Get(),TEXT("ZeroSide43"));
 const int Count=Rust?RustFrames:Lead+Period*(FParse::Param(FCommandLine::Get(),TEXT("ZeroBrief43"))?6:int(UE_ARRAY_COUNT(Families)));
 const int N=G.Frame++;
 if(!N){
  G.Free=true;G.Start(2099);G.Follow=false;
  Csv=Rust?RustHeader:TEXT("frame,family,side,tick,x_cm,y_cm,z_cm,advance_cm,speed_cm_s,touch,gap_cm\n");
  if(G.Capture)G.FilmHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(&G,
   [&G](int32 W,int32 H,const TArray<FColor>& Pixels){
    const FString File=G.Folder/FString::Printf(TEXT("frame_%05d.jpg"),G.Frame-1);
    if(Pixels.Num()==W*H&&FImageUtils::SaveImageByExtension(*File,FImageView(Pixels.GetData(),W,H),97))++G.FilmFrames;
   });
 }
 if(N>=Count){
  if(N==Count){
   if(G.Capture){
    UGameViewportClient::OnScreenshotCaptured().Remove(G.FilmHandle);
    Check(G.FilmFrames==Count,FString::Printf(TEXT("1x film %d/%d frames"),G.FilmFrames,Count));
   }
   Check(FMath::Abs(G.Clock-Count/30.)<.15,TEXT("30 Hz simulation clock"));
   Check(FFileHelper::SaveStringToFile(Csv,*(G.Folder/(Rust?"rust43.csv":"wreck43.csv")),
    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Saved measurements"));
   G.Phase=91;Save();
  }
  if(N>=Count+15)FPlatformMisc::RequestExitWithStatus(false,G.Failures?1:0);
  return;
 }
 if(Rust)RustTest(G,N,Side,Check,Csv);
 else if(N>=Lead){
  WalkTrial(G,N-Lead,Check,Csv);
  G.ReviewImpact=Side;
  if((N-Lead)%Period<Drop||(N-Lead)%Period>=Release){
   G.ReviewFocus={-80,0,141};G.ReviewEye={-138,735,308};
  }
 }
 if(G.Capture)FScreenshotRequest::RequestScreenshot(false);
}
}
