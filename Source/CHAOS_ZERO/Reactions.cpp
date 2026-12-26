#include "Zero.h"
#include "Paint11.h"
#include "Echo11.h"
#include "Replay10.h"
#include "Topple10.h"
#include "Duel8.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Edge13.h"
#include "Recall13.h"

void AZeroRunner::ClearRound()
{
 if(Rival8)Rival8->Stow(); // Release his body before its rubble is removed.
 Acting8=0;
 Finale5.Reset(*this);
 ResetPerformancePose();
 if(Edge13)Edge13->Forget();
 ClearDebrisAudio(); // Retire gameplay emitters while music and interface tails continue.
 RestoreCity();Clean=false;Chase=Turn=OrbitPitch=ShowTime=0;Inspect=false;
 LastReticleHit=-1.f;
 for(int i=RemovedProps.Num()-1;i>=0;--i){
  const auto& Item=RemovedProps[i];
  if(Item.Batch.IsValid())Item.Batch->AddInstance(Item.Tx,true);
 }
 RemovedProps.Reset();
 if(Crushed){
  BodyPose->SetVisibility(!NativeBody);
  GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 }
 SafetyProbe=Crushed=ReviewImpact=false;
 BagsOpened=PaperBits=SoftBits=CanBits=HardBits=PlasticHits=GlassHits=MetalHits=RockHits=WoodHits=0;
 for(auto& A:Shots)if(A.Model.IsValid())A.Model->Destroy();
 for(auto& A:Bits)if(A.Model.IsValid())A.Model->Destroy();
 for(auto& A:Plumes)if(A.IsValid())A->DestroyComponent();
 Shots.Reset();Bits.Reset();Plumes.Reset();
 DirectProps=Combo=Peak=Score=PropsBroken=0;Shoulder=Chain=Settle=Release=Gate=Swap=0;
}
void AZeroRunner::Start(int NextSeed)
{
 const bool Retry42=Screen==EScreen::Pause||Screen==EScreen::Results;
 const bool FromRubble5=Crushed&&Finale5.Active;
 if(Recall13)Recall13->Reset();
 ClearRound();Seed=NextSeed;Rand.Initialize(Seed);CityRand.Initialize(Seed+3945);PaperRandom.Initialize(Seed+872);Ammo=Versus8?FDuel8::Magazine:Budget;Tool=0;
 SetActorLocationAndRotation(Home,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
 GetCharacterMovement()->StopMovementImmediately();
 Look=FRotator(0,0,0);
 Enter(EScreen::Run);
 ResetSource5();
 if(FromRubble5&&Source5&&NativeBody){
  // A retry is a new round. Discard cached feet from the previous slab.
  Source5->GetMesh()->InitAnim(true);
 }
 OpenRound8();
 if(Echo11&&Echo11->Turning())return; // The turn of time has its own sound.
 if(Recall13&&Recall13->On)return;
 if(Retry42)Cue42("Retry","retry",{},.6f,4);
 Cue42("Round_Start","round_start",{},.84f,4);
 Cue42("Grip","pickup",Origin(),.48f);
}
FVector AZeroRunner::Origin() const
{
 int Grip=Tool==1?17:Tool==2?18:3+Tool;
 if(Wear.IsValidIndex(Grip)&&Wear[Grip].IsValid()&&FVector::Dist(GetActorLocation(),Wear[Grip]->GetActorLocation())<198)return Wear[Grip]->GetActorLocation();
 return GetActorLocation()+FRotator(0,Look.Yaw,0).RotateVector({46,35,58});
}
float AZeroRunner::Gravity(int Index) const
{
 constexpr float Grav[]={1110,97,505,0};return Grav[Index];
}
FVector AZeroRunner::ViewGoal() const
{
 const FVector Aim=Look.Vector(),Far=Eye+Aim*8000.;
 const double StandOff=FMath::Max(0.,(GetActorLocation()-Eye).Dot(Aim)-15.);
 FHitResult Hit;
 const FVector From=Eye+Aim*StandOff;
 const FVector Goal=GetWorld()->LineTraceSingleByChannel(Hit,From,Far,ECC_Visibility,
     FCollisionQueryParams(NAME_None,false,this))?FVector(Hit.ImpactPoint):Far;
 // R12. The lens looks past the shoulder. Led to a wall far behind AXIOM, a stone left the hand
 // seventy centimetres beside the line of sight where he stood. With him under the reticle, or the
 // reticle held above him for the drop, hand and lens meet at his distance.
 if(Versus8&&Rival8&&Rival8->Active&&Rival8->Alive()){
  const FVector To=Rival8->Centre()-From,Flat(Aim.X,Aim.Y,0.);
  const double Way=Flat.SizeSquared()>.02?(To.X*Aim.X+To.Y*Aim.Y)/Flat.SizeSquared():-1.;
  const FVector P=From+Aim*Way;
  if(Way>60.&&Way<FVector::Dist(From,Goal)+60.&&FVector::Dist2D(P,Rival8->Centre())<95.&&P.Z>Rival8->Centre().Z-130.&&P.Z<Rival8->Centre().Z+420.)return P;
 }
 return Goal;
}
FVector AZeroRunner::VelocityFor(float Force) const
{
 constexpr float Lower[]={510,1460,810,960},Span[]={1720,3270,2760,1900};
 return (Lower[Tool]+Span[Tool]*Force)*(ViewGoal()-Origin()).GetSafeNormal();
}
void AZeroRunner::Throw()
{
 if(!Charging||Ammo<=0||Gate>0||Screen!=EScreen::Run||Wheel)return;
 auto& A=Shots.AddDefaulted_GetRef();A.P=Origin();A.Tool=Tool;A.Power=Power;A.V=VelocityFor(Power);
 A.AimPoint=ViewGoal();
 const int Slot=Tool==1?17:Tool==2?18:3+Tool;
 auto* Held=CastChecked<AStaticMeshActor>(Wear[Slot].Get())->GetStaticMeshComponent();
 A.Attitude=Held->GetComponentRotation();
 auto* Copy=GetWorld()->SpawnActor<AStaticMeshActor>(A.P,A.Attitude);
 auto* M=Copy->GetStaticMeshComponent();M->SetMobility(EComponentMobility::Movable);
 M->SetCollisionProfileName("NoCollision");M->SetGenerateOverlapEvents(false);
 M->SetStaticMesh(Held->GetStaticMesh());M->SetWorldScale3D(Held->GetComponentScale()*(NovaBody6&&Tool==2?1.9:1.));
 for(int i=0;i<Held->GetNumMaterials();i++)M->SetMaterial(i,Held->GetMaterial(i));
 Copy->SetActorHiddenInGame(true);A.Model=Copy;A.Windup=Tool==0?.197f:Tool==3?.158f:.078f;
 BeginPerformanceRelease(A.Windup,A.Power);
 // Action and flight cues start at the actual display handoff in Step.
 if(!Free&&--Ammo==1&&!Versus8)Cue42("Last_Try","last_try",{},.9f,4);
 Launches[Tool]++;TotalShots++;
 Charging=false;Power=0;Release=1;Gate=Tool==2?.13f:.3f;
}
void AZeroRunner::Flash(FVector Point,bool Big)
{
 FlashLights.RemoveAll([](const auto& Light){return !Light.IsValid();});
 if(FlashLights.Num()>=(Quality<2?3:5)||FVector::DistSquared(Point,Eye)>FMath::Square(4850.))return;
 auto* A=GetWorld()->SpawnActor<AActor>(Point,FRotator::ZeroRotator);
 auto* L=NewObject<UPointLightComponent>(A);A->SetRootComponent(L);L->SetWorldLocation(Point);
 L->SetLightColor({1,.28f,.05f});L->SetIntensity(Big?19000:5000);L->SetAttenuationRadius(Big?690:360);
 L->SetCastShadows(false);L->SetSourceRadius(Big?69.f:24.f);
 L->SetVolumetricScatteringIntensity(.32f);L->RegisterComponent();
 A->SetLifeSpan(Big&&Layers5.Ready()?.68f:.12f);
 FlashLights.Add(A);
}
void AZeroRunner::FX(int Kind,FVector P,float Scale,bool Ground45,const TCHAR* SparkSync)
{
 if(!Systems.IsValidIndex(Kind))return;
 UNiagaraSystem* System=Ground45&&GroundDust45?GroundDust45.Get():Systems[Kind].Get();
 if(!System)return;
 // Keep the camera clear of opaque dirt bursts when it closes in on Nova.
 if(Crushed&&(Kind==4||Kind==6||Kind==9)&&FVector::DistSquared(P,CrushPoint)<FMath::Square(460.))return;
 Plumes.RemoveAll([](auto& S){return !S.IsValid();});
 const int Limit=Quality<2?(Kind>=6?23:14):(Kind>=6?34:22);
 if(Plumes.Num()>=Limit)return;
 // The old debris burst originates 18 cm above grade. The baked sprite
 // pivot is its ground plane, so use the exact surface elevation.
 const FVector Anchor45=System==GroundDust45?P-FVector(0.,0.,18.):P;
 auto* Comp=UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),System,Anchor45,FRotator(0,0,0),FVector(Scale*(Kind==4?.64:1.)),true,true,ENCPoolMethod::None,false);
 if(Comp&&Ground45){
  ++GroundPulses45;
  if(Capture&&Reel42=="Destruction")
   Report+=FString::Printf(TEXT("Ground45 %d %.5f %d %.2f %.2f %.2f %.3f %d\n"),Frame,Clock,Kind,P.X,P.Y,P.Z,Scale,int(System==GroundDust45));
  if(System==GroundDust45){
   ++GroundSprites45;
   // The system ends itself at 113/60 s. Bound an accidental editor loop
   // without retaining its component or leaving a timer on the actor.
   FTimerHandle Limit45;
   TWeakObjectPtr<AZeroRunner> Owner45(this);
   GetWorldTimerManager().SetTimer(Limit45,FTimerDelegate::CreateWeakLambda(Comp,[Comp,Owner45](){
    if(!Comp->IsActive())return;
    if(Owner45.IsValid())++Owner45->GroundTimeouts45;
    Comp->DeactivateImmediate();
   }),2.2f,false);
  }
 }
 if(Comp){Plumes.Add(Comp);if(Kind==3)Cue42("Spark",SparkSync,P,.44f);}
}
void AZeroRunner::RegisterBreak()
{
 if(Acting8)return; // Only the player's own damage builds the chain.
 const int PreviousChain=Combo;
 Combo=Chain>0?FMath::Min(Combo+1,8):1;
 if(PreviousChain!=Combo||Chain<=0)Cue42("Chain_x"+FString::FromInt(Combo),"chain",{},.72f,4);
 Chain=1.85f;Peak=FMath::Max(Peak,Combo);MaxCombo=FMath::Max(MaxCombo,Peak);
}
bool AZeroRunner::Spill10(const FVector& Here) const
{
 for(int32 I=0;I<City.Num();++I){
  const auto& B=City[I];
  if(Threat10(I)&&B.Type!=EBlockType::Cable&&
     FVector::DistSquared2D(B.P,Here)<FMath::Square(Versus8&&!Lean8(I).IsNearlyZero()?1720.:1180.))return true;
  // A tower that tips over reaches the far pavement. Measured landings end at 22 metres.
  if(B.Type==EBlockType::Tower&&Threat10(I)){
   const FVector L=B.R.UnrotateVector(Here-B.P);
   const double Tip=B.R.UnrotateVector(Lean8(I)).X,Over=Topples10?Topples10->Sideways(I):0.;
   const double Left=FMath::Max(Tip<-.5?620.:0.,Over<-.4?940.:0.),Right=FMath::Max(Tip>.5?620.:0.,Over>.4?940.:0.);
   const bool Back=Topples10&&Topples10->Backward(I);
   if(L.X>-740.-Left&&L.X<740.+Right&&L.Y>(Back?-420.:-1900.)&&L.Y<(Back?2700.:1250.))return true;
  }
 }
 return false;
}
bool AZeroRunner::InDanger() const
{
 const FVector Here=GetActorLocation();
 if(Spill10(Here))return true;
 auto Near=[&](const auto& F){
  if(!F.Large||!F.Model.IsValid())return false;
  // A slab at rest on top of the heap is no longer coming down.
  if constexpr(requires{F.Velocity;}){if(F.Velocity.SizeSquared()<14400.)return false;}
  else if(F.Age>.25f&&F.Model->GetVelocity().SizeSquared()<14400.)return false;
  const auto P=F.Model->GetActorLocation();
  return P.Z>Here.Z+50&&FVector::DistSquared2D(Here,P)<FMath::Square(815.);
 };
 return Masonry.ContainsByPredicate(Near)||Runout.ContainsByPredicate(Near);
}
void AZeroRunner::Crush(FVector Location,FVector ImpactVelocity,FVector ImpactNormal,UPrimitiveComponent* Fragment)
{
 if(Screen!=EScreen::Run||Crushed||(SafetyProbe&&(Test||(Capture&&(Reel42=="Edge13"||Reel42=="Recall13")))))return;
 // Once AXIOM is down the round is decided. Late rubble cannot flip it.
 if(Versus8&&Duel8&&Duel8->Stage!=EStage8::Fight)return;
 if(Recall13&&Recall13->On)return; // Nobody is there.
 const FVector ApproachSpeed7=GetVelocity()*FVector(1.,1.,0.);
 Crushed=true;CrushPoint=Location;Chase=0;Inspect=false;
#if UE_BUILD_DEVELOPMENT
 if(Test)Report+=FString::Printf(TEXT("Crush8 phase %d clock %.2f player %s contact %s velocity %s piece %s\n"),int(Phase),double(Clock),
   *GetActorLocation().ToCompactString(),*Location.ToCompactString(),*ImpactVelocity.ToCompactString(),
   *GetNameSafe(Fragment?Fragment->GetOwner():nullptr));
 if(Test)if(const auto* Piece10=Fragment?Fragment->GetOwner():nullptr){
  const auto* Shape10=Cast<UStaticMeshComponent>(Fragment);
  const auto* Fall10=Masonry.FindByPredicate([&](const FFalling& F){return F.Model.Get()==Piece10;});
  const auto* Slide10=Runout.FindByPredicate([&](const FRunout& F){return F.Model.Get()==Piece10;});
  Report+=FString::Printf(TEXT("Crush10 mesh %s size %s born %s age %.2f runout %.2f\n"),*GetNameSafe(Shape10?Shape10->GetStaticMesh():nullptr),
    *Fragment->Bounds.BoxExtent.ToCompactString(),Fall10?*Fall10->Start.ToCompactString():TEXT("-"),Fall10?Fall10->Age:-1.f,Slide10?Slide10->Age:-1.f);
 }
#endif
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->DisableMovement();
 Finale5.Start(*this,Fragment,Location,ImpactVelocity,ApproachSpeed7);
 // R12. A knock-down that can be survived still costs health, and the last of it cannot.
 if(Finale5.Nonlethal&&Versus8&&Duel8){
  auto& D=*Duel8;
  D.Loss[0]=12.f;D.LossAge[0]=0.f;D.Life[0]=FMath::Max(0.f,D.Life[0]-12.f);
  if(D.Life[0]<=.5f){D.Life[0]=0.f;D.Felled=D.FelledBy=FDuel8::Rubble;Finale5.Nonlethal=false;}
 }
 if(Finale5.Active){
  Wheel=Charging=Zoom=false;Power=0;
  UGameplayStatics::SetGlobalTimeDilation(this,1.f);
 }
 BeginImpactPose(Location,ImpactVelocity,ImpactNormal,Fragment);
 for(auto& Slot:Wear)if(Slot.IsValid())Slot->SetActorHiddenInGame(true);
 for(auto& Glow:GlowStrips)if(Glow.IsValid())Glow->SetActorHiddenInGame(true);
 for(auto& Shot:Shots)if(!Shot.Side&&Shot.Model.IsValid())Shot.Model->SetActorHiddenInGame(true);
 Cue42("Concrete_Hit","body_contact",Location,.96f);
 Cue42("Hard_Land","body_contact",Location,.82f);
 if(!Finale5.Nonlethal)Cue42("Knockout","knockout",{},.9f,4);
 for(auto& Emitter:Plumes)if(auto* Effect=Cast<UNiagaraComponent>(Emitter.Get());Effect&&FVector::DistSquared(Effect->GetComponentLocation(),Location)<FMath::Square(460.)){
  const UNiagaraSystem* System=Effect->GetAsset();
  if(System==Systems[4]||System==Systems[6]||System==Systems[9]||System==GroundDust45)Effect->DeactivateImmediate();
 }
 if(Fragment){
  if(Layers5.Ready())Finale5.FX=Layers5.Knockout(*this,Location);
  else FX(0,Location,.32f);
 }
 if(Paint11){
  if(Finale5.Nonlethal)Paint11->Graze(*this,0,Location,ImpactVelocity);
  else Paint11->Fatal11(*this,0,Location,ImpactVelocity);
 }
 if(!Finale5.Nonlethal){
  // The first death in ECHO has not happened yet.
  if(Echo11&&Echo11->Saves(*this,0,Location))return;
  EndRound8(1);
  if(Versus8&&Tape10)Tape10->Mark(*this,0,Location);
  Enter(EScreen::Results);
  if(Finale5.Active&&PC)PC->bShowMouseCursor=false;
 }
}
void AZeroRunner::BreakProp(UInstancedStaticMeshComponent* Source,int32 Item,int Section,FVector Incoming)
{
 FTransform Tx;
 if(!Source||!Source->GetStaticMesh()||!Source->GetInstanceTransform(Item,Tx,true))return;
 const UStaticMesh* PropMesh=Source->GetStaticMesh();
 const auto Local=PropMesh->GetBounds();
 const FString Shape=PropMesh->GetName();
 const bool Furniture=Source->ComponentHasTag(TEXT("Furniture"));
 const bool Van=Shape=="Kei03",Cart=Shape=="Yatai03",Mast=Shape=="Pole03";
 const bool Drinks=Source->ComponentHasTag("Drink33");
 const bool Cabinet=Drinks||Source->ComponentHasTag("Utility33");
 const FVector Center=Tx.TransformPosition(Local.Origin);
 const FRotator Facing=Tx.Rotator();
 const FVector Side=Facing.RotateVector({0,1,0});
 const double Lean=CityRand.RandRange(0,1)?1.:-1.;
 const FVector Kick=Side*(Lean*(Van?98.:139.))+FVector(0,0,Van?134.:174.);
 if(!Source->RemoveInstance(Item))return;
 Loosen9(PropMesh->GetBoundingBox().TransformBy(Tx));
 FRemovedProp& Entry=RemovedProps.AddDefaulted_GetRef();
 Entry.Batch=Source;Entry.Tx=Tx;Entry.Section=Section;++PropsBroken;
 if(Shape=="Hydrant03")HydrantJet(Center-FVector(0,0,Local.BoxExtent.Z*Tx.GetScale3D().Z));
 else if(!Mast&&!Van){
  const FString Family=Drinks?"Vending":Cart?"Canopy":Shape=="Bin33"?"Bin":
   Source->ComponentHasTag("OfficeChair33")?"Chair":Source->ComponentHasTag("TaskLamp33")?"Lamp":
   Source->ComponentHasTag("OfficeDesk33")?"Desk":Source->ComponentHasTag("Papers33")?"Paper":
   Shape.Contains("Sign")?"Sign":Furniture?"Wood_Hit":"Metal_Hit";
  Cue42(Family,"prop_break",Center,Incoming.IsNearlyZero()?.39f:.94f);
 }
 if(Cabinet||Mast){
  // Retire the associated banner, wiring and faceplates with their support.
  const FName Label=Mast?"PoleDressing35":Drinks?"Drink33":"Utility33";
  for(auto Ref:City[Section].Sources){
   auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());
   if(!C||C==Source||!C->ComponentHasTag(Label))continue;
   for(int j=C->GetInstanceCount()-1;j>=0;j--){
    FTransform T;
    if(C->GetInstanceTransform(j,T,true)&&C->RemoveInstance(j))RemovedProps.Add(FRemovedProp{C,T,Section});
   }
  }
 }
 if(Van||Mast){
  const FVector Drive=Incoming.IsNearlyZero()?Kick.GetSafeNormal2D()*73.:Incoming.GetClampedToMaxSize(3100.)*(Van?.039:.061);
  BreakStreet35(PropMesh->GetFName(),Center,Tx.GetRotation(),Drive,FVector::ZeroVector,false);
  return;
 }
 if(Cabinet){
  const FString Model=Drinks?"Vend09":"Substation03";
  const FRotator Turned(0,Facing.Yaw-90,0);
  const auto Bounds=MeshFor(Model)->GetBounds();
  const FVector Size(2.*Local.BoxExtent*Tx.GetScale3D());
  const FVector MobileSize(Size.Y,Size.X,Size.Z);
  const FVector Pivot=Center-Turned.RotateVector(Bounds.Origin*MobileSize/(Bounds.BoxExtent*2.));
  Debris(Model,"Kit",Pivot,MobileSize,Turned,Kick,true);
 }else Debris(Shape,Furniture?FString("Kit"):Shape,Tx.GetLocation(),Local.BoxExtent*Tx.GetScale3D()*2.,Facing,Kick,true);
 if(auto* A=Masonry.Last().Model.Get()){
  auto* Body=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
  Body->ComponentTags.AddUnique(TEXT("StreetWreck"));
  if(auto* Info=AudioBodies.Find(Body))Info->Surface=EBreakCue::Girder;
  if(!Cabinet)for(int Slot=0;Slot<Source->GetNumMaterials();++Slot)Body->SetMaterial(Slot,Source->GetMaterial(Slot));
  Body->SetPhysicsAngularVelocityInDegrees(Facing.RotateVector({Lean*(Cart||Furniture?148.:83.),-16.,Lean*21.}));
 }
 if(Furniture)return;
 const FVector Top=Center+FVector(0,0,Local.BoxExtent.Z*Tx.GetScale3D().Z+9.);
 Debris("Cube",Cart?"Stripe":"Rust",Top,Cart?FVector(7,171,6):FVector(91,9,5),Facing,
        Kick+Side*(Lean*96.)+FVector(0,0,114.),false);
 Debris("Flake33","Trim",Top+FVector(0,0,26),{34,23,8},Facing,
        Kick-Side*(Lean*145.)+FVector(0,0,83.),false);
 FX(1,Top,.94f);
}
bool AZeroRunner::Strike(const FHitResult& Hit,FVector Incoming,int ToolIndex)
{
 auto* Body=Hit.GetComponent();
 if(auto* Loose=IsValid(Body)?Body->GetOwner():nullptr;Loose&&Bags9.Contains(Loose)){
  // A bag that was kicked away earlier still tears like the others.
  const FVector P=Body->Bounds.Origin;
  Bags9.Remove(Loose);Loose->Destroy();
  ++BagsOpened;++PropsBroken;++DirectProps;++PlasticHits;
  Litter(P,Incoming.GetSafeNormal()*117.+FVector(Hit.ImpactNormal)*76.,0);
  Cue42("Bag","prop_break",Hit.ImpactPoint,.95f);
  return true;
 }
 if(Refracture(Hit,Incoming,ToolIndex))return true;
 const auto* OwnerIndex=Owners.Find(Body);
 const FVector Point=Hit.ImpactPoint,Normal=Hit.ImpactNormal;
 auto* Batch=Cast<UInstancedStaticMeshComponent>(Body);
 const bool Bag=Batch&&Batch->ComponentHasTag("RefuseBag");
 if(!Bag&&(!OwnerIndex||!City.IsValidIndex(*OwnerIndex)||City[*OwnerIndex].Down))return false;
 const int S=SurfaceOf(Hit);
 if(Batch&&(Bag||Body->ComponentHasTag(TEXT("Furniture"))||Body->ComponentHasTag(TEXT("StreetProp")))){
  int32 Index=Hit.Item;
  if(Index<0||Index>=Batch->GetInstanceCount()){
   double Best=FMath::Square(14.);
   for(int32 i=0;i<Batch->GetInstanceCount();i++){
    FTransform T;if(!Batch->GetInstanceTransform(i,T,true))continue;
    const double Distance=Batch->GetStaticMesh()->GetBoundingBox().TransformBy(T).ComputeSquaredDistanceToPoint(Point);
    if(Distance<Best){Best=Distance;Index=i;}
   }
  }
  const FVector Scatter=Incoming.GetSafeNormal()*117.+Normal*76.;
  if(Bag){
   FTransform T;
   if(!Batch->GetInstanceTransform(Index,T,true)||!Batch->RemoveInstance(Index))return false;
   auto& Entry=RemovedProps.AddDefaulted_GetRef();Entry.Batch=Batch;Entry.Tx=T;
   ++BagsOpened;++PropsBroken;++DirectProps;++PlasticHits;
   Litter(T.TransformPosition(Batch->GetStaticMesh()->GetBounds().Origin),Scatter,0);
   Cue42("Bag","prop_break",Point,.95f);
   return true;
  }
  const int Before=PropsBroken;
  const FName Key=Batch->ComponentHasTag("Drink33")?FName("Vend09"):Batch->ComponentHasTag("Utility33")?FName("Substation03"):Batch->GetStaticMesh()->GetFName();
  BreakProp(Batch,Index,*OwnerIndex,Incoming);
  if(PropsBroken==Before)return false;
  ++DirectProps;RegisterBreak();
  if(!Acting8)Score+=(Key=="Kei03"?550:175)*Combo;
  if(S==1)++MetalHits;
  if(Key=="Bin33"||Key=="Vend09"||Key=="Yatai03"){
   Litter(Point+Normal*18.,Scatter,Key=="Vend09"?2:1);
  }else if(Key=="Kei03"){
   // The generic explosion emits concrete. Here only metal, glass and a spill belong.
   FX(3,Point,1.25f);Flash(Point,true);Burn(Point,true);
   Splinters(Point+Normal*29.,2);
   Layers5.Blast(*this,"Blast_02_Vault",Point,.84f);
   Cue42("Blast_02_Vault","vfx_spawn",Point,.78f);
  }else if(Key=="Substation03"||Key=="Pole03"){
   FX(3,Point);Flash(Point,false);
   if(Key=="Substation03"){
    Layers5.Blast(*this,"Blast_05_Grid",Point,.82f);
    Cue42("Blast_05_Grid","vfx_spawn",Point,.65f);
   }
  }
  return true;
 }
 if(City[*OwnerIndex].Delay>=0)return false;
 const bool Heavy8=City[*OwnerIndex].Type==EBlockType::Tower||City[*OwnerIndex].Type==EBlockType::Span;
 const bool Tower10=City[*OwnerIndex].Type==EBlockType::Tower;
 QueueSection(*OwnerIndex,Tower10?FTopples10::Lead:Versus8&&Heavy8?FDuel8::Groan:.18f);
 if(Tower10&&Topples10)Topples10->Strike(*this,*OwnerIndex,Point,Normal,ToolIndex);
#if UE_BUILD_DEVELOPMENT
 if(Capture&&ReviewTower44==INDEX_NONE&&City[*OwnerIndex].Type==EBlockType::Tower)
  ReviewTower44=*OwnerIndex;
#endif
 if(City[*OwnerIndex].Type==EBlockType::Tower&&S==0){++RockHits;FX(0,Point,.71f);Cue42("Facade","hit",Point,.76f);}
 else if(S==2&&Point.Z<550){++GlassHits;FX(2,Point,.77f);Cue42("Glassfront","hit",Point,.76f);}
 else SurfaceContact(S,Point,Normal,Incoming.Size());
 const bool Heavy=City[*OwnerIndex].Type==EBlockType::Tower||City[*OwnerIndex].Type==EBlockType::Span;
 if(Heavy){
  Flash(Point,true);
  if(!Layers5.Ready())FX(6,Point,1.26f);
  else if(Tower10&&(ToolIndex==1||ToolIndex==2)){
   // An arrow or a steel ball goes off inside the wall.
   Layers5.Blast(*this,"Blast_01_Breach",Point,.58f);
   Cue42("Blast_01_Breach","breach10",Point,.52f);
  }
  else if(S==0||Tower10)Layers5.Fracture(*this,Point,.72f,Tower10?"Facade":"Concrete_Hit");
 }
 if(S<=2)Splinters(Point+Normal*35.,S);
 return true;
}
void AZeroRunner::Splinters(FVector P,int S)
{
 for(int j=0;j<(S==1?6:12);j++){
  if(Bits.Num()>=128){
   HandOff(Bits[0].Model.Get(),false);Bits.RemoveAt(0);
  }
  FVector D(Rand.FRandRange(-1,1),Rand.FRandRange(-1,1),Rand.FRandRange(.1f,1.f));
  const FVector Where=P+FVector((j%2)*24-12,(j/2%3)*27-27,(j/6)*42-16);
  const FString Shape=S==0?"Chip"+FString::FromInt(1+j%3):FString("Flake33");
  auto* A=Part(Shape,S==2?"Glass":S==1?j%2?"Rust":"Trim":"Pier",Where,
    S==0?FVector(19,24+Rand.FRand()*9,29+Rand.FRand()*25):
         FVector(11+Rand.FRand()*13,4+Rand.FRand()*6,S==2?1.6:2.8),D.Rotation(),true);
  auto* C=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
  C->SetCollisionProfileName("PhysicsActor");C->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
  C->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
  C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
  C->SetSimulatePhysics(true);C->SetLinearDamping(S==2?.68f:.19f);
  C->SetPhysicsLinearVelocity(D*(S==0?446.:S==1?467.:534.));
  C->SetPhysicsAngularVelocityInDegrees(Rand.VRand()*580);
  FBit Bit;Bit.Model=A;Bit.Surface=S;Bits.Add(Bit);++HardBits;
 }
 PeakBits=FMath::Max(PeakBits,Bits.Num());
}
void AZeroRunner::Step(float Dt)
{
 bool Pending=AdvanceCity(Dt);
 if(Crushed)return;
 Bodies9();
 Chain=FMath::Max(0.f,Chain-Dt);
 if(Chain<=0)Combo=0;
 StepShots8(Dt,false);
 // The spill clip contains the fine particles. Keep only the strongest
 // substantial secondary collision this frame, with no per-shard clicks.
 float BestContact=0.f,BitMass=0.f;
 FVector BitPoint=FVector::ZeroVector;
 EBreakCue BitCue=EBreakCue::Spill;
 for(int i=Bits.Num()-1;i>=0;i--){
  auto& B=Bits[i];B.Age+=Dt;
  if(!B.Model.IsValid()||B.Age>5.5f){
   HandOff(B.Model.Get(),false);
   Bits.RemoveAtSwap(i);continue;
  }
  const FVector P=B.Model->GetActorLocation();float Speed=B.Model->GetVelocity().Size();
  if(B.Age<1.45f&&Speed>105)Pending=true;
  if(B.Surface==3&&B.Age<1.57f&&P.Z>12&&Speed>35){
   const double Phase33=B.Age*9.5+i*1.56;
   CastChecked<UPrimitiveComponent>(B.Model->GetRootComponent())->AddForce(
    FVector(sin(Phase33)*254,cos(Phase33*.74)*221,540.+122.*cos(Phase33)),NAME_None,true);
  }
  if(!B.bTouched&&P.Z<31){
   B.bTouched=true;
   if(B.Surface==6&&Speed>104.f)Sound("Tin",P,.29f);
   if(B.Surface<2&&Speed>260.f){
    auto* Piece=CastChecked<UPrimitiveComponent>(B.Model->GetRootComponent());
    const float Mass=Piece->GetMass();
    const float Merit=Mass*Speed*Speed;
    if(Mass>3.f&&Merit>BestContact){
     BestContact=Merit;BitMass=Mass;BitPoint=P;
     BitCue=B.Surface==1?EBreakCue::Girder:EBreakCue::Spill;
    }
   }
  }
 }
 if(BestContact>0.f)BreakCue(BitCue,BitPoint,.09f+.11f*FMath::Sqrt(BestContact/(BestContact+3200000.f)),BitMass);
 // One slab that keeps turning over does not hold up the end of a round that is shown again anyway.
 if(Pending&&!Free&&!Versus8&&Ammo==0&&Shots.IsEmpty()&&Recall13&&Recall13->Wanted(*this)&&!(Topples10&&Topples10->Live.Num())&&
    !City.ContainsByPredicate([](const FBlockSection& B){return !B.Down&&B.Delay>=0.f;})){
  Recall13->Idle+=Dt;
  if(Recall13->Idle>3.4f)Pending=false;
 }else if(Recall13&&Pending)Recall13->Idle=0.f;
 if(!Free&&!Versus8&&Ammo==0&&!Pending&&Shots.IsEmpty()&&!(Recall13&&Recall13->On)){
  Settle+=Dt;
  // The last house may finish falling before it is shown again.
  const bool Air13=Recall13&&Recall13->Wanted(*this);
  if(Settle>(Air13?Topples10&&Topples10->Live.Num()&&Settle<6.f?6.f:1.9f:1.18f)){
   // The round is over. Once more from above, then the results.
   if(Air13)Recall13->Begin(*this);
   else Enter(EScreen::Results);
  }
 }else Settle=0;
}
// One flight model for both sides. The rival's items keep flying while the
// player is on the ground, so the player's own are the only ones that wait.
void AZeroRunner::StepShots8(float Dt,bool RivalOnly)
{
 if(Echo11&&Echo11->On)Echo11->Emit(*this,Dt);
 for(int j=Shots.Num()-1;j>=0;j--){
  auto& A=Shots[j];bool Done=false;
  if(RivalOnly&&!A.Side)continue;
  const bool Old11=A.Side>1; // Thrown by a shadow: place and speed come from the tape.
  auto* Piece8=Old11?nullptr:HeldPiece8(A);
  if(!Piece8&&!Old11){Shots.RemoveAtSwap(j);continue;}
  TGuardValue<int32> Author8(Acting8,Old11?A.Side+1:A.Side);
  float FlightDt=Dt;
  if(Old11&&A.Age<=0.f&&!A.DidBreak){
   A.Windup-=Dt;
   FlightDt=FMath::Max(-A.Windup,0.f);
   if(A.Windup>0.f)continue;
   A.Windup=0.f;
   Cue42(A.Tool==3?"Spin_Out":"Throw","release",A.P,.6f);
  }else if(A.Windup>0){
   A.Windup-=Dt;
   // Consume only the part of this frame following the animated handoff.
   FlightDt=FMath::Max(-A.Windup,0.f);
   A.P=Piece8->GetActorLocation();
   A.Attitude=Piece8->GetActorRotation();
   if(A.Model.IsValid()){
    A.Model->SetActorLocationAndRotation(A.P,A.Attitude);
    A.Model->SetActorHiddenInGame(A.Windup>0&&!Piece8->IsHidden());
   }
   if(A.Sound.IsValid())A.Sound->SetWorldLocation(A.P);
   if(A.Windup>0)continue;
   Piece8->SetActorHiddenInGame(true);
   Cue42(A.Tool==3?"Spin_Out":"Throw","release",A.P,.85f);
   if(!A.Side){
    ReleaseGap[A.Tool]=FMath::Max(ReleaseGap[A.Tool],FVector::Dist(A.P,ReleaseSocket));
    ++ReleaseSamples[A.Tool];
   }
   A.V=A.V.Size()*(A.AimPoint-A.P).GetSafeNormal();
   if(Echo11&&Echo11->On)Echo11->Note(*this,A,Dt-FlightDt);
   if(Recall13)Recall13->Note(*this,A,Dt-FlightDt);
#if UE_BUILD_DEVELOPMENT
   if(Capture&&Reel42.StartsWith(TEXT("Hands"))){
    UE_LOG(LogTemp,Display,TEXT("Arc7 release %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f"),
      Frame,A.Tool,A.P.X,A.P.Y,A.P.Z,A.V.X,A.V.Y,A.V.Z,A.AimPoint.X,A.AimPoint.Y,A.AimPoint.Z,double(A.Power));
   }
#endif
  }
  int Count=FMath::CeilToInt(FlightDt*120);float D=FlightDt/FMath::Max(1,Count);
  const FVector ReturnPoint=Old11?Echo11->Hand(A.Side-2):A.Side?Rival8->ReturnPoint():A.Tool==3?(Tool==3?Wear[6]->GetActorLocation():Wear[19]->GetActorLocation()):FVector::ZeroVector;
  for(int k=0;k<Count&&!Done;k++){
   A.Age+=D;A.V.Z-=Gravity(A.Tool)*D;
   if(A.Tool==3){
    if(A.Age>=1.07f&&!A.Turned42){A.Turned42=true;Cue42("Spin_Return","turn",A.P,.82f);}
    if(A.Age<1.07f)A.V+=FVector::CrossProduct(FVector::UpVector,A.V)*(.31*D);
    else A.V=FMath::VInterpTo(A.V,(ReturnPoint-A.P).GetSafeNormal()*3390,D,13);
    if(A.Age>1.f&&FVector::Dist(ReturnPoint,A.P)<68){
     if(!A.Side)Returns++;
     // Pose placed the fitted display before Step advanced the returning
     // copy. Transfer visibility on the catch exposure instead of leaving
     // one blank frame between retirement and the next pose evaluation.
     if(!A.Side&&Tool==3&&Swap<=.58f&&!Charging&&Wear.IsValidIndex(6)&&Wear[6].IsValid())
      Wear[6]->SetActorHiddenInGame(false);
     Cue42("Catch","catch",ReturnPoint,.86f);Cue42("Grip","catch",ReturnPoint,.39f);
     Done=true;break;
    }
   }
   FVector To=A.P+A.V*D;
   if(!A.Passed42&&A.Age>.04f&&(!A.Side||FVector::DistSquared(Eye,A.P)<90000.)&&FVector::DistSquared(Eye,A.P)<360000.&&(Eye-A.P).Dot(A.V)>0&&(Eye-To).Dot(A.V)<=0){
    Cue42("Pass","pass",A.P,.69f);A.Passed42=true;
   }
   FHitResult Hit;
   bool Blocked=GetWorld()->SweepSingleByChannel(Hit,A.P,To,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(A.Tool==3?18:7),FCollisionQueryParams(NAME_None,false,this));
   TouchLine37(A.P,Blocked?Hit.Location:To,7.);
   if(BodyHit8(A,Blocked?FVector(Hit.Location):To)){
    if(A.Tool==3){A.Age=1.08f;A.V*=-.5;}
    else if(A.Tool==0){A.V=A.V*FVector(-.16,-.16,.1)+FVector(0.,0.,90.);A.Bounces=2;}
    else Done=true;
    continue;
   }
   if(Blocked&&!(A.Tool==3&&A.Age>=1.07f)){
    if(Test||Demo||Capture){
     auto* Batch=Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
     auto* SectionIndex=Owners.Find(Hit.GetComponent());
     Report+=FString::Printf(TEXT("Contact tool %d  %s  %s  section %d  item %d\n"),A.Tool,*Hit.ImpactPoint.ToCompactString(),Batch?*Batch->GetStaticMesh()->GetName():TEXT("-"),SectionIndex?*SectionIndex:-1,Hit.Item);
    }
    if(!A.Side){HitMask|=1<<A.Tool;LastReticleHit=Clock;}
    const int S=SurfaceOf(Hit);
    if(!A.DidBreak)A.DidBreak=Strike(Hit,A.V,A.Tool);
    else SurfaceContact(S,Hit.ImpactPoint,Hit.ImpactNormal,float(A.V.Size()*.52));
    if(!A.DidBreak)SurfaceContact(S,Hit.ImpactPoint,Hit.ImpactNormal,A.V.Size());
    if(A.Tool==3){A.Age=1.08f;A.V*=-.6;}
    else if(S!=3&&A.Tool==0&&A.Bounces++<2&&A.V.Size()>325){A.V=A.V.MirrorByVector(Hit.Normal)*.59;A.P=Hit.Location+Hit.Normal*4;}
    else Done=true;
   }else A.P=To;
   if(A.Age>3.3f||A.P.Z<-250)Done=true;
  }
  if(A.Model.IsValid()){
   FRotator Spin=A.V.Rotation();
   if(A.Tool==3){
    Spin=FRotator(8*sin(A.Age*11),A.Attitude.Yaw+A.Age*940,9+12*sin(A.Age*5));
    Spin.Pitch=FMath::Lerp(A.Attitude.Pitch,Spin.Pitch,FMath::SmoothStep(0.,.14,double(A.Age)));
    Spin.Roll=FMath::Lerp(A.Attitude.Roll,Spin.Roll,FMath::SmoothStep(0.,.14,double(A.Age)));
   }
   if(A.Tool==0)Spin=A.Attitude+FRotator(A.Age*383,A.Age*162,A.Age*259);
   if(A.Tool==2)Spin.Roll=A.Age*740;
   FVector Visual=A.P;
   if(A.Tool==3&&A.Age>1.06f){
    const double Dock=1.-FMath::SmoothStep(68.,203.,FVector::Dist(A.P,ReturnPoint));
    Visual=FMath::Lerp(A.P,ReturnPoint,Dock);
    Spin=FQuat::Slerp(Spin.Quaternion(),Old11?Spin.Quaternion():A.Side?Rival8->ItemRotation(3):Wear[Tool==3?6:2]->GetActorQuat(),Dock).Rotator();
   }
   if(A.Tool==1){
    // Parallel-transport the last visible nock frame onto the velocity.
    // Both transforms are world-space, before any first-person projection.
    // Using a quaternion keeps the fletching continuous on steep shots too.
    const FQuat Held7=A.Attitude.Quaternion();
    const FVector Nose7=Held7.GetAxisX();
    const FVector Flight7=A.V.IsNearlyZero()?Nose7:A.V.GetSafeNormal();
    const FQuat Swing7=FQuat::FindBetweenNormals(Nose7,Flight7);
    const FQuat Roll7=FRotator(0.,0.,double(A.Age)*326.).Quaternion();
    A.Model->SetActorLocationAndRotation(Visual,(Swing7*Held7*Roll7).GetNormalized());
   }else A.Model->SetActorLocationAndRotation(Visual,Spin);
   if(Done)A.Model->Destroy();
  }
  if(A.Sound.IsValid())A.Sound->SetWorldLocation(A.P);
  if(Done){if(!A.DidBreak&&!A.Side)Cue42("Miss","miss",{},.56f,4);Shots.RemoveAtSwap(j);}
 }
}
