#include "Echo11.h"
#include "EchoSkin11.h"
#include "Zero.h"
#include "Duel8.h"
#include "Paint11.h"
#include "Replay10.h"
#include "Rival8.h"
#include "Topple10.h"
#include "Algo/BinarySearch.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundMix.h"

namespace Echo11
{
constexpr int32 Slots[]={3,4,5,6,17,18}; // The same six things in the same order as on the kill cam tape.
constexpr int32 Wide=8;
constexpr double Grain=32.,Size=8192.;
const FLinearColor Tints[]={{1.f,.40f,.09f,1.f},{.24f,.74f,1.f,1.f}}; // The colours of the two jackets.
int16 Pack(double X){return int16(FMath::Clamp(FMath::RoundToInt32(X),-32767,32767));}
double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
FCollisionObjectQueryParams Solid()
{
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 return Mask;
}
// What to say about a death. Cause: whose hand brought the front down, now or in the last turn.
FString Words(int32 Who,int32 Cause,bool Several)
{
 if(Several)return TEXT("CHAIN REACTION");
 if(Who==0)switch(Cause){
  case 0:return TEXT("YOU BROUGHT IT DOWN YOURSELF");
  case 1:return TEXT("AXIOM BROUGHT IT DOWN ON YOU");
  case 3:return TEXT("ELIMINATED BY YOUR OWN PAST");
  case 4:return TEXT("THE PAST OF AXIOM CAUGHT YOU");
  default:return TEXT("BURIED BY THE CITY");
 }
 switch(Cause){
  case 0:return TEXT("YOU BURIED AXIOM");
  case 1:return TEXT("AXIOM BURIED ITSELF");
  case 3:return TEXT("YOUR PAST BURIED AXIOM");
  case 4:return TEXT("AXIOM WAS CAUGHT BY THE PAST");
  default:return TEXT("THE CITY BURIED AXIOM");
 }
}
}

void FEcho11::FTape::Reset()
{
 Joints=0;End=0.f;
 Times.Reset();Roots.Reset();Pose.Reset();Items.Reset();First.Reset();Things.Reset();Acts.Reset();
}

USkeletalMeshComponent* FEcho11::Body(const AZeroRunner& G,int32 Who) const
{
 return Who==0?G.NovaBody6.Get():G.Rival8?G.Rival8->Body.Get():nullptr;
}
UStaticMeshComponent* FEcho11::Thing(const AZeroRunner& G,int32 Who,int32 I) const
{
 const AActor* A=nullptr;
 if(Who==0)A=G.Wear.IsValidIndex(Echo11::Slots[I])?G.Wear[Echo11::Slots[I]].Get():nullptr;
 else A=G.Rival8&&G.Rival8->Held.IsValidIndex(I)?G.Rival8->Held[I].Get():nullptr;
 return A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
}
bool FEcho11::Live(const AZeroRunner& G) const
{
 return On&&G.Versus8&&G.Duel8&&G.Duel8->Stage==EStage8::Fight;
}
float FEcho11::Left(const AZeroRunner& G) const
{
 return G.Duel8?float(Length[FMath::Clamp(Turn,0,Turns-1)])-G.Duel8->Clock:0.f;
}

// ---------------------------------------------------------------- a match

void FEcho11::Open(AZeroRunner& G,int32 Seed)
{
 Turn=0;T=-1.f;Whole11=true;Dead=INDEX_NONE;Cause=INDEX_NONE;
 Sight[0]=Sight[1]=true;
 Reason.Reset();Line.Reset();LineAge=9.f;
 Flow=1.f;After=Drain=0.f;Wave=-1.f;Beat=0;
 for(int32 Who=0;Who<2;++Who){Now[Who].Reset();Past[Who].Reset();Due[Who]=0;Thrown[Who]=0;Hide(Who);}
 Falls.Reset();Before.Reset();Loose.Reset();Flying.Reset();
 Unmark();Fate[0]=FFate();Fate[1]=FFate();
 Skipped=Changed=Turned=0;WorstAct=RestoreMs=TapeMs=ShowMs=0.;Census=0;
 // One length for both, a whole number of seconds, never told.
 FRandomStream Roll(Seed^0xEC40);
 Length[0]=Roll.RandRange(20,28);Length[1]=Roll.RandRange(24,34);Length[2]=Roll.RandRange(34,40);
#if !UE_BUILD_SHIPPING
 FString Forced;
 if(FParse::Value(FCommandLine::Get(),TEXT("ZeroEcho11="),Forced,false)){
  TArray<FString> Parts;Forced.ParseIntoArray(Parts,TEXT("-"));
  for(int32 I=0;I<Turns&&I<Parts.Num();++I)Length[I]=FMath::Max(2,FCString::Atoi(*Parts[I]));
 }
#endif
 Muffle(G,false);
 UE_LOG(LogTemp,Display,TEXT("Echo11 match seed %d turns %d %d %d"),Seed,Length[0],Length[1],Length[2]);
}
void FEcho11::Leave(AZeroRunner& G)
{
 if(On)Muffle(G,false);
 On=false;T=-1.f;Whole11=true;Dead=INDEX_NONE;Drain=0.f;Wave=-1.f;
 for(int32 Who=0;Who<2;++Who){Hide(Who);Now[Who]=FTape();Past[Who]=FTape();}
 Unmark();Loose.Reset();Flying.Reset();
 if(auto* C=Trail.Get())C->SetVisibility(false);
}
void FEcho11::Closed(AZeroRunner& G,int32 Winner)
{
 if(!On)return;
 Muffle(G,false);
 for(int32 Who=0;Who<2;++Who)if(Fate[Who].Passed&&!Fate[Who].Told&&Winner!=1-Who){Fate[Who].Told=true;++Changed;}
 for(int32 Who=0;Who<2;++Who)Hide(Who);
 Unmark();
 Flow=1.f;Drain=0.f;Wave=-1.f;
 UE_LOG(LogTemp,Display,TEXT("Echo11 closed turn %d of %d winner %d reason %s sight %d %d thrown again %d %d skipped %d futures %d worst act %.4f s restore %.1f ms tape %.3f ms shadow %.3f ms"),
  Turn+1,Turns,Winner,*Reason,int32(Sight[0]),int32(Sight[1]),Thrown[0],Thrown[1],Skipped,Changed,WorstAct,RestoreMs,TapeMs,ShowMs);
}
// The last turn is over and both stand. Who never had to be saved is ahead.
void FEcho11::Finish(AZeroRunner& G)
{
 const int32 Winner=Sight[0]==Sight[1]?INDEX_NONE:Sight[0]?0:1;
 Reason=Winner==0?TEXT("YOU NEVER NEEDED A SECOND CHANCE"):Winner==1?TEXT("AXIOM NEVER NEEDED A SECOND CHANCE"):TEXT("TIME IS OUT");
 G.EndRound8(Winner);
 G.Enter(EScreen::Results);
}
void FEcho11::Say(const FString& Text){Line=Text;LineAge=0.f;}
void FEcho11::Muffle(AZeroRunner& G,bool Active)
{
 if(Active==Muffled||!G.Mixes42.IsValidIndex(3)||!G.Mixes42[3])return;
 Muffled=Active;
 if(Active)UGameplayStatics::PushSoundMixModifier(&G,G.Mixes42[3]);
 else UGameplayStatics::PopSoundMixModifier(&G,G.Mixes42[3]);
}

// ---------------------------------------------------------------- the tape

void FEcho11::Sample(AZeroRunner& G,int32 Who)
{
 if(!On||!G.Versus8||!G.Duel8||T>=0.f||G.Screen!=EScreen::Run)return;
 const bool Falling=Dead!=INDEX_NONE;
 if(Falling?Dead!=Who:G.Duel8->Stage!=EStage8::Fight)return;
 auto* C=Body(G,Who);
 if(!C)return;
 auto& Tape=Now[Who];
 const float At=G.Duel8->Clock+(Falling?After:0.f);
 if(Tape.Times.Num()&&At-Tape.Times.Last()<Every-.002f)return;
 Write(G,Who,Tape,At);
}
void FEcho11::Write(AZeroRunner& G,int32 Who,FTape& Tape,float At)
{
 auto* C=Body(G,Who);
 if(!C)return;
 const double Begun=FPlatformTime::Seconds();
 const auto& Bones=C->GetComponentSpaceTransforms();
 if(!Tape.Joints)Tape.Joints=Bones.Num();
 if(!Bones.Num()||Bones.Num()!=Tape.Joints)return;
 const FTransform Root=C->GetComponentTransform();
 Tape.Times.Add(At);
 Tape.Roots.Add(FTransform3f(Root));
 int32 K=Tape.Pose.AddUninitialized(Bones.Num()*Echo11::Wide);
 for(const auto& B:Bones){
  const FQuat Q=B.GetRotation();const FVector P=B.GetTranslation();
  int16* N=&Tape.Pose[K];K+=Echo11::Wide;
  N[0]=Echo11::Pack(Q.X*32767.);N[1]=Echo11::Pack(Q.Y*32767.);N[2]=Echo11::Pack(Q.Z*32767.);N[3]=Echo11::Pack(Q.W*32767.);
  N[4]=Echo11::Pack(P.X*Echo11::Grain);N[5]=Echo11::Pack(P.Y*Echo11::Grain);N[6]=Echo11::Pack(P.Z*Echo11::Grain);
  N[7]=Echo11::Pack(B.GetScale3D().X*Echo11::Size);
 }
 uint8 Seen=0;
 Tape.First.Add(Tape.Things.Num());
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Echo11::Slots));++I){
  const auto* M=Thing(G,Who,I);
  if(!M||M->GetOwner()->IsHidden())continue;
  Seen|=uint8(1u<<I);
  // Read through the socket: the attached copy moves only after this pose is out.
  const FTransform W=M->GetAttachParent()==C?M->GetRelativeTransform()*C->GetSocketTransform(M->GetAttachSocketName()):M->GetComponentTransform();
  Tape.Things.Add(FTransform3f(W.GetRelativeTransform(Root)));
 }
 Tape.Items.Add(Seen);
 TapeMs=FMath::Max(TapeMs,(FPlatformTime::Seconds()-Begun)*1000.);
}
bool FEcho11::Read(const FTape& Tape,float At,TArray<FTransform>& Out,FTransform& Root,uint8& Items,TArray<FTransform,TInlineAllocator<6>>& Things) const
{
 const int32 N=Tape.Times.Num();
 if(!N||!Tape.Joints)return false;
 const int32 B=FMath::Clamp(int32(Algo::LowerBound(Tape.Times,At)),0,N-1),A=FMath::Max(0,B-1);
 const float Gap=Tape.Times[B]-Tape.Times[A];
 const double U=Gap>1.e-4f?FMath::Clamp(double((At-Tape.Times[A])/Gap),0.,1.):1.;
 const FTransform Ra(Tape.Roots[A]),Rb(Tape.Roots[B]);
 Root.Blend(Ra,Rb,U);
 Out.SetNumUninitialized(Tape.Joints,EAllowShrinking::No);
 const int16* Pa=&Tape.Pose[A*Tape.Joints*Echo11::Wide];
 const int16* Pb=&Tape.Pose[B*Tape.Joints*Echo11::Wide];
 for(int32 I=0;I<Tape.Joints;++I,Pa+=Echo11::Wide,Pb+=Echo11::Wide){
  const FQuat Qa(Pa[0],Pa[1],Pa[2],Pa[3]);
  FQuat Qb(Pb[0],Pb[1],Pb[2],Pb[3]);
  if((Qa|Qb)<0.)Qb*=-1.;
  FQuat Q=Qa*(1.-U)+Qb*U;
  Q.Normalize();
  Out[I]=FTransform(Q,FVector(FMath::Lerp(double(Pa[4]),double(Pb[4]),U),FMath::Lerp(double(Pa[5]),double(Pb[5]),U),FMath::Lerp(double(Pa[6]),double(Pb[6]),U))/Echo11::Grain,
                    FVector(FMath::Lerp(double(Pa[7]),double(Pb[7]),U)/Echo11::Size));
 }
 // Things change hands at once. Their places run smoothly while the same ones are out.
 const int32 Near=U<.5?A:B;
 Items=Tape.Items[Near];
 Things.Reset();
 const int32 Many=FMath::CountBits(uint64(Items));
 for(int32 I=0;I<Many;++I){
  FTransform X(Tape.Things[Tape.First[Near]+I]);
  if(Tape.Items[A]==Tape.Items[B]){
   const FTransform Xa(Tape.Things[Tape.First[A]+I]),Xb(Tape.Things[Tape.First[B]+I]);
   X.Blend(Xa,Xb,U);
  }
  Things.Add(X);
 }
 return true;
}
void FEcho11::Note(AZeroRunner& G,const FShot& A,float Late)
{
 if(!Live(G)||A.Side<0||A.Side>1)return;
 auto& Act=Now[A.Side].Acts.AddDefaulted_GetRef();
 Act.At=G.Duel8->Clock+Late;Act.Tool=A.Tool;Act.Power=A.Power;Act.P=A.P;Act.V=A.V;Act.Aim=A.AimPoint;Act.Attitude=A.Attitude;
}
void FEcho11::Fell(AZeroRunner& G,int32 Section,int32 Author)
{
 if(On&&G.Versus8&&G.Duel8)Falls.Add({G.Duel8->Clock,Section,Author});
}

// ---------------------------------------------------------------- the shadows

void FEcho11::Build(AZeroRunner& G)
{
 for(int32 Who=0;Who<2;++Who){
  auto& Ghost=Ghosts[Who];
  if(Ghost.Home.IsValid())continue;
  auto* Source=Body(G,Who);
  auto* Flesh=Source?Source->GetSkeletalMeshAsset():nullptr;
  if(!Flesh)continue;
  auto* Home=G.GetWorld()->SpawnActor<AActor>();
  auto* Ink=UMaterialInstanceDynamic::Create(G.Mat("Ghost11"),Home);
  Ink->SetVectorParameterValue("Tint",Echo11::Tints[Who]);
  Ink->SetScalarParameterValue("Dash",Who?1.f:0.f);
  auto Dress=[&](UMeshComponent* C){
   C->SetMobility(EComponentMobility::Movable);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->SetGenerateOverlapEvents(false);
   C->SetCanEverAffectNavigation(false);
   C->SetCastShadow(false);
   C->SetReceivesDecals(false);
  };
  auto Coat=[&](UMeshComponent* C){for(int32 I=0;I<C->GetNumMaterials();++I)C->SetMaterial(I,Ink);};
  auto* Skin=NewObject<UEchoSkin11>(Home);
  Dress(Skin);
  Skin->SetBoundsScale(1.6f);
  Home->SetRootComponent(Skin);
  Home->AddInstanceComponent(Skin);
  Skin->RegisterComponent();
  Skin->SetSkinnedAssetAndUpdate(Flesh,true);
  Coat(Skin);
  // The tape holds the joints of the detail level the fighter was drawn at. The coarsest of them is safe for all.
  auto Coarse=[](USkinnedMeshComponent* C){
   C->SetForcedLOD(FMath::Min(3,C->GetSkinnedAsset()->GetLODNum()));
   C->UpdateLODStatus();
  };
  Coarse(Skin);
  auto* Jacket=Who?G.Rival8->Outfit.Get():G.NovaOutfit6.Get();
  auto* Face=Who?G.Rival8->Head.Get():G.NovaHead6.Get();
  for(auto* Other:{Jacket,Face})if(Other&&Other->GetSkeletalMeshAsset()){
   auto* C=NewObject<USkeletalMeshComponent>(Home);
   Dress(C);
   C->SetupAttachment(Skin);
   C->bUseAttachParentBound=true;
   C->SetSkeletalMesh(Other->GetSkeletalMeshAsset());
   Home->AddInstanceComponent(C);
   C->RegisterComponent();
   C->SetLeaderPoseComponent(Skin);
   C->SetComponentTickEnabled(false);
   Coat(C);Coarse(C);
   Skin->Clothes.Add(C);
  }
  // Hair rides on the head as one piece.
  Ghost.Crown=Source->GetBoneIndex(TEXT("head"));
  if(auto* Lock=G.MeshFor(Who?"Hair11Rival":"Hair11Nova");Lock&&Face&&Face->GetSkeletalMeshAsset()&&Ghost.Crown!=INDEX_NONE){
   const auto& Bones=Face->GetSkeletalMeshAsset()->GetRefSkeleton();
   FTransform Rest=FTransform::Identity;
   for(int32 I=Bones.FindBoneIndex(TEXT("head"));I!=INDEX_NONE;I=Bones.GetParentIndex(I))Rest=Rest*Bones.GetRefBonePose()[I];
   Ghost.Scalp=Rest.Inverse();
   auto* C=NewObject<UStaticMeshComponent>(Home);
   Dress(C);C->SetupAttachment(Skin);C->SetStaticMesh(Lock);Coat(C);
   Home->AddInstanceComponent(C);C->RegisterComponent();
   Ghost.Hair=C;
  }
  for(int32 I=0;I<int32(UE_ARRAY_COUNT(Echo11::Slots));++I)if(const auto* M=Thing(G,Who,I);M&&M->GetStaticMesh()){
   auto* C=NewObject<UStaticMeshComponent>(Home);
   Dress(C);C->SetupAttachment(Skin);C->SetStaticMesh(M->GetStaticMesh());Coat(C);
   Home->AddInstanceComponent(C);C->RegisterComponent();
   Ghost.Items[I]=C;
  }
  Home->SetActorHiddenInGame(true);
  Ghost.Home=Home;Ghost.Skin=Skin;Ghost.Ink=Ink;
  UE_LOG(LogTemp,Display,TEXT("Echo11 shadow %d ready joints %d clothes %d hair %d crown %d"),Who,Skin->GetNumComponentSpaceTransforms(),Skin->Clothes.Num(),int32(Ghost.Hair.IsValid()),Ghost.Crown);
 }
 if(!Bound&&Body(G,0)&&Body(G,1)){
  Bound=true;
  for(int32 Who=0;Who<2;++Who)
   Body(G,Who)->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(&G,[this,&G,Who]{Sample(G,Who);}));
 }
 if(!Glass.IsValid())if(auto* Look=G.Mat("Rewind11"))Glass.Reset(UMaterialInstanceDynamic::Create(Look,GetTransientPackage()));
 if(!Trail.IsValid()){
  auto* Home=G.GetWorld()->SpawnActor<AActor>();
  auto* C=NewObject<UInstancedStaticMeshComponent>(Home);
  Home->SetRootComponent(C);
  C->SetMobility(EComponentMobility::Movable);
  C->SetStaticMesh(G.MeshFor("Plane"));
  C->SetMaterial(0,G.Mat("Glow11"));
  C->SetNumCustomDataFloats(4);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);
  C->SetVisibility(false);
  C->RegisterComponent();
  Trail=C;
 }
}
void FEcho11::Hide(int32 Who)
{
 auto& Ghost=Ghosts[Who];
 Ghost.Fade=0.f;Ghost.Leaving=-1.f;
 if(Ghost.Shown&&Ghost.Home.IsValid())Ghost.Home->SetActorHiddenInGame(true);
 Ghost.Shown=false;
}
void FEcho11::Show(AZeroRunner& G,int32 Who,const FTape& Tape,float At,float Fade,float Heat)
{
 auto& Ghost=Ghosts[Who];
 auto* Skin=Ghost.Skin.Get();
 FTransform Root;
 uint8 Items=0;
 TArray<FTransform,TInlineAllocator<6>> Things;
 const double Begun=FPlatformTime::Seconds();
 if(!Skin||!Read(Tape,At,Shown,Root,Items,Things)){Hide(Who);return;}
 Ghost.At=Root.GetLocation()+FVector(0.,0.,95.);
 Ghost.Fade=Fade;
 const bool Seen=Fade>.012f;
 if(Seen!=Ghost.Shown){Ghost.Home->SetActorHiddenInGame(!Seen);Ghost.Shown=Seen;}
 if(!Seen)return;
 Skin->SetWorldTransform(Root);
 Skin->Take(Shown);
 if(auto* C=Ghost.Hair.Get();C&&Shown.IsValidIndex(Ghost.Crown))C->SetRelativeTransform(Ghost.Scalp*Shown[Ghost.Crown]);
 int32 K=0;
 for(int32 I=0;I<6;++I)if(auto* C=Ghost.Items[I].Get()){
  const bool Out=(Items>>I)&1;
  if(C->IsVisible()!=Out)C->SetVisibility(Out);
  if(Out&&Things.IsValidIndex(K))C->SetRelativeTransform(Things[K]);
  if(Out)++K;
 }
 if(auto* Ink=Ghost.Ink.Get()){
  Ink->SetScalarParameterValue("Fade",Fade);
  Ink->SetScalarParameterValue("Heat",Heat);
 }
 ShowMs=FMath::Max(ShowMs,(FPlatformTime::Seconds()-Begun)*1000.);
}
FVector FEcho11::Hand(int32 Who) const
{
 const auto& Ghost=Ghosts[FMath::Clamp(Who,0,1)];
 const auto* Skin=Ghost.Skin.Get();
 return Skin&&Ghost.Shown?Skin->GetSocketLocation(TEXT("hand_r")):Ghost.At+FVector(0.,0.,30.);
}
// A shadow throws again what was thrown in the last turn, once each, on the same moment of the clock.
void FEcho11::Emit(AZeroRunner& G,float Dt)
{
 if(!Live(G)||Turn==0)return;
 const float Clock=G.Duel8->Clock;
 for(int32 Who=0;Who<2;++Who){
  const auto& Acts=Past[Who].Acts;
  while(Due[Who]<Acts.Num()&&Acts[Due[Who]].At<Clock+Dt){
   const auto& Act=Acts[Due[Who]++];
   const auto* Like=Thing(G,Who,Act.Tool==1?4:Act.Tool==2?5:Act.Tool);
   FCollisionQueryParams Skip(NAME_None,false,&G);
   if(!Like||G.GetWorld()->OverlapAnyTestByObjectType(Act.P,FQuat::Identity,Echo11::Solid(),FCollisionShape::MakeSphere(4.f),Skip)){
    // Rubble of this turn lies where the hand was.
    ++Skipped;
    UE_LOG(LogTemp,Display,TEXT("Echo11 act skipped turn %d side %d at %.3f tool %d"),Turn+1,Who,Act.At,Act.Tool);
    continue;
   }
   auto* Copy=G.GetWorld()->SpawnActor<AStaticMeshActor>(Act.P,Act.Attitude);
   auto* M=Copy->GetStaticMeshComponent();
   M->SetMobility(EComponentMobility::Movable);
   M->SetCollisionProfileName(TEXT("NoCollision"));
   M->SetGenerateOverlapEvents(false);
   M->SetCastShadow(false);
   M->SetStaticMesh(Like->GetStaticMesh());
   M->SetWorldScale3D(Like->GetComponentScale()*(Act.Tool==2?2.2:1.15));
   auto* Ink=UMaterialInstanceDynamic::Create(G.Mat("Ghost11"),Copy);
   Ink->SetVectorParameterValue("Tint",Echo11::Tints[Who]*1.6f);
   for(int32 I=0;I<M->GetNumMaterials();++I)M->SetMaterial(I,Ink);
   auto& A=G.Shots.AddDefaulted_GetRef();
   A.Side=2+Who;A.Tool=Act.Tool;A.Power=Act.Power;A.P=Act.P;A.V=Act.V;A.AimPoint=Act.Aim;A.Attitude=Act.Attitude;
   A.Windup=FMath::Max(0.f,Act.At-Clock);
   A.Model=Copy;
   ++Thrown[Who];
   WorstAct=FMath::Max(WorstAct,double(FMath::Max(0.f,Clock-Act.At)));
   UE_LOG(LogTemp,Display,TEXT("Echo11 act turn %d side %d tool %d at %.4f clock %.4f"),Turn+1,Who,Act.Tool,Act.At,Clock+A.Windup);
  }
 }
}

// ---------------------------------------------------------------- a death that has not happened yet

int32 FEcho11::Blame(const AZeroRunner& G,const FVector& Point,bool& Several) const
{
 // The front that stood nearest and was struck within the last ten seconds.
 Several=false;
 const float Clock=G.Duel8->Clock;
 double Best=2300.;
 int32 Who=2;
 for(const auto& F:Falls)if(F.At>Clock-11.f&&G.City.IsValidIndex(F.Section)){
  const auto& B=G.City[F.Section];
  if(B.Type!=EBlockType::Tower&&B.Type!=EBlockType::Span)continue;
  const double L=FVector::Dist2D(B.P,Point);
  if(L<Best-420.){Best=L;Who=F.Cause;Several=false;}
  else if(L<Best+420.&&F.Cause!=Who){
   if(L<Best){Best=L;Who=F.Cause;}
   Several=true;
  }
 }
 return Who;
}
bool FEcho11::Saves(AZeroRunner& G,int32 Who,const FVector& Point)
{
 if(!On||!G.Duel8||Turning())return false;
 bool Several=false;
 Cause=Blame(G,Point,Several);
 Reason=Echo11::Words(Who,Cause,Several);
 if(const auto& D=*G.Duel8;D.Felled!=INDEX_NONE){
  // Health ran out. Whose hand it was is known, nothing has to be guessed.
  Several=false;
  Cause=D.FelledBy<2?D.FelledBy:D.FelledBy<4?D.FelledBy+1:2;
  Reason=D.Told(Who);
 }
 const bool Seen=!Last()&&Sight[Who];
 UE_LOG(LogTemp,Display,TEXT("Echo11 death turn %d side %d clock %.2f cause %d several %d %s: %s"),Turn+1,Who,G.Duel8->Clock,Cause,int32(Several),Seen?TEXT("premonition"):TEXT("final"),*Reason);
 if(!Seen)return false;
 Sight[Who]=false;Dead=Who;After=0.f;
 auto& F=Fate[Who];
 F=FFate();
 F.Set=true;F.At=G.Duel8->Clock;
 F.P=Who?G.Rival8->Centre():G.GetActorLocation();
 F.P.Z=G.PavingZ(F.P)+3.;
 if(!Who){G.Duel8->Stage=EStage8::Vision;G.Duel8->Age=0.f;}
 return true;
}
void FEcho11::Unmark()
{
 for(auto& F:Fate)if(auto* C=F.Mark.Get()){C->DestroyComponent();F.Mark.Reset();}
}
void FEcho11::Mark(AZeroRunner& G)
{
 for(int32 Who=0;Who<2;++Who){
  auto& F=Fate[Who];
  auto* Look=G.Mat("Fate11");
  if(!F.Set||!Look)continue;
  auto* C=NewObject<UDecalComponent>(&G);
  C->DecalSize=FVector(130.,Who?165.:195.,Who?165.:195.);
  C->SetAbsolute(true,true,true);
  C->SetupAttachment(G.GetRootComponent());
  C->SetSortOrder(30);
  C->SetFadeScreenSize(.0008f);
  auto* Ink=UMaterialInstanceDynamic::Create(Look,C);
  Ink->SetVectorParameterValue("Tint",Who?Echo11::Tints[1]:FLinearColor(1.f,.06f,.03f,1.f));
  Ink->SetScalarParameterValue("Fade",0.f);
  C->SetDecalMaterial(Ink);
  C->RegisterComponent();
  C->SetWorldLocationAndRotation(F.P,FRotator(-90.,0.,0.));
  F.Mark=C;F.Ink=Ink;
 }
}

// ---------------------------------------------------------------- time stops and runs back

void FEcho11::Conceal(AZeroRunner& G) const
{
 if(!G.PC)return;
 TArray<AActor*> Parts;
 G.GetAttachedActors(Parts,true,true);
 Parts.AddUnique(&G);
 if(G.NovaActor6)Parts.AddUnique(G.NovaActor6.Get());
 if(G.Source5)Parts.AddUnique(G.Source5.Get());
 for(auto* Skin:{G.NativeBody.Get(),G.NovaBody6.Get(),G.NovaOutfit6.Get(),G.NovaHead6.Get()})if(Skin&&Skin->GetOwner())Parts.AddUnique(Skin->GetOwner());
 for(const auto& Piece:G.Wear)if(Piece.IsValid())Parts.AddUnique(Piece.Get());
 for(const auto& Strip:G.GlowStrips)if(Strip.IsValid())Parts.AddUnique(Strip.Get());
 for(const auto& Bind:G.NockLines7)if(Bind.IsValid()&&Bind->GetOwner())Parts.AddUnique(Bind->GetOwner());
 if(auto* R=G.Rival8.Get()){
  Parts.AddUnique(R);
  if(R->Driver)Parts.AddUnique(R->Driver.Get());
  if(R->Assembly)Parts.AddUnique(R->Assembly.Get());
  for(const auto& Strip:R->Strings)if(Strip)Parts.AddUnique(Strip.Get());
  for(const auto& Piece:R->Held)if(Piece)Parts.AddUnique(Piece.Get());
 }
 for(auto* A:Parts)G.PC->HiddenActors.AddUnique(A);
}
void FEcho11::Begin(AZeroRunner& G)
{
 auto& Duel=*G.Duel8;
 T=0.f;Room=0.;Wide=false;Whole11=false;Turned11=Freed=false;++Turned;
 for(auto& Tape:Now)Tape.End=Tape.Times.Num()?Tape.Times.Last():0.f;
 UE_LOG(LogTemp,Display,TEXT("Echo11 turn %d ends at %.2f of %d dead %d acts %d %d samples %d %d falls %d"),Turn+1,Duel.Clock,Length[Turn],Dead,Now[0].Acts.Num(),Now[1].Acts.Num(),
  Now[0].Times.Num(),Now[1].Times.Num(),Falls.Num());
 Duel.Stage=EStage8::Rewind;Duel.Age=0.f;
 G.Charging=G.Zoom=G.Wheel=G.Inspect=false;
 G.Power=G.Chase=0.f;
 From=G.Eye;FromTurn=G.Look.Quaternion();FromFov=78.f;
 if(const auto* Camera=G.PC?G.PC->PlayerCameraManager.Get():nullptr){
  From=Camera->GetCameraLocation();FromTurn=Camera->GetCameraRotation().Quaternion();FromFov=Camera->GetFOVAngle();
 }
 // The turn ran out before the dust settled. Who still stands has changed it all the same.
 for(int32 Who=0;Who<2;++Who)if(Fate[Who].Passed&&!Fate[Who].Told&&Dead!=Who){Fate[Who].Told=true;++Changed;}
 for(int32 Who=0;Who<2;++Who)Hide(Who);
 Unmark();
 if(G.Paint11)G.Paint11->Rewinding=true;
 Muffle(G,true);
 G.Cue42("Echo_Stop","time_stop",{},1.f,4);
 Freeze(G);
}
// Whatever is in the air stops, and then goes back the way it came.
void FEcho11::Freeze(AZeroRunner& G)
{
 Loose.Reset();Flying.Reset();
 for(const auto& F:G.Masonry){
  auto* A=F.Model.Get();
  auto* C=A?Cast<UPrimitiveComponent>(A->GetRootComponent()):nullptr;
  if(!C||!C->IsSimulatingPhysics()||Loose.Num()>=200)continue;
  const FVector V=C->GetPhysicsLinearVelocity();
  if(V.SizeSquared()<FMath::Square(90.)||FVector::DistSquared2D(C->GetComponentLocation(),From)>FMath::Square(6500.))continue;
  Loose.Add({C,C->GetComponentLocation(),V,C->GetPhysicsAngularVelocityInRadians(),C->GetComponentQuat(),double(F.Age)});
 }
 for(const auto& L:Loose)if(auto* C=L.Piece.Get()){C->SetSimulatePhysics(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 if(G.Topples10)for(const auto& B:G.Topples10->Scatter.Active)Flying.Add({nullptr,B.P,B.V,B.Spin,B.Q,double(B.Age)});
 if(G.Topples10)G.Topples10->Scatter.Let();
}
void FEcho11::Draw(AZeroRunner& G,float U)
{
 const float Share=1.f-FMath::Pow(U,1.7f);
 for(int32 Who=0;Who<2;++Who)Show(G,Who,Now[Who],Now[Who].End*Share,FMath::SmoothStep(0.f,.12f,U),Dead==Who?1.f-FMath::SmoothStep(0.f,.5f,U):0.f);
 // Back along their paths, no further than to where they broke off.
 const double Since=2.6*U;
 const auto Undo=[&](const FHeld& L,FVector& P,FQuat& Q){
  const double S=FMath::Min(Since,L.Age);
  P=L.P-L.V*S-FVector(0.,0.,490.*S*S);
  const double W=L.W.Size();
  Q=W>1.e-3?FQuat(L.W/W,-FMath::Min(W,9.)*S)*L.Q:L.Q;
 };
 FVector P;
 FQuat Q;
 for(const auto& L:Loose)if(auto* C=L.Piece.Get()){Undo(L,P,Q);C->SetWorldLocationAndRotation(P,Q,false,nullptr,ETeleportType::TeleportPhysics);}
 if(G.Topples10&&G.Topples10->Scatter.Active.Num()==Flying.Num())for(int32 I=0;I<Flying.Num();++I){
  auto& B=G.Topples10->Scatter.Active[I];
  if(B.Tall>0.||Flying[I].V.SizeSquared()<8100.)continue;
  Undo(Flying[I],B.P,B.Q);
  G.Topples10->Scatter.Drop(B);
 }
 // The light they leave: where they have just been, and it thins out behind them.
 auto* C=Trail.Get();
 if(!C)return;
 C->SetVisibility(true);
 C->ClearInstances();
 for(int32 Who=0;Who<2;++Who){
  const auto& Tape=Now[Who];
  const int32 N=Tape.Roots.Num();
  if(N<4)continue;
  const int32 Head=FMath::Clamp(int32(Algo::LowerBound(Tape.Times,Tape.End*Share)),0,N-1);
  const int32 Tail=FMath::Min(N-1,Head+FMath::Max(12,FMath::CeilToInt32(N*.42f)));
  constexpr int32 Pieces=44;
  auto Point=[&](double X){
   const double K=FMath::Lerp(double(Head),double(Tail),X);
   const int32 I=FMath::Clamp(int32(K),0,N-2);
   return FMath::Lerp(FVector(Tape.Roots[I].GetTranslation()),FVector(Tape.Roots[I+1].GetTranslation()),K-I);
  };
  for(int32 I=0;I<Pieces;++I){
   const double X=double(I)/Pieces;
   const FVector A=Point(X),B=Point(double(I+1)/Pieces),Along=B-A;
   if(Along.SizeSquared()<4.)continue;
   for(int32 Band=0;Band<3;++Band){
    const FVector Mid=(A+B)*.5+FVector(0.,0.,Band==0?118.:Band==1?74.:30.);
    const FVector Facing=(G.Eye-Mid).GetSafeNormal();
    const int32 Id=C->AddInstance(FTransform(FRotationMatrix::MakeFromYZ(Along,Facing).ToQuat(),Mid,FVector((Band==0?.44:.28)*(1.-.55*X),Along.Size()*.0135,1.)),true);
    const float Level=float(FMath::Pow(1.-X,1.8)*(Band==0?1.9:.85))*FMath::SmoothStep(0.f,.10f,U);
    const auto& Tint=Echo11::Tints[Who];
    C->SetCustomDataValue(Id,0,Level,false);
    C->SetCustomDataValue(Id,1,Tint.R,false);
    C->SetCustomDataValue(Id,2,Tint.G,false);
    C->SetCustomDataValue(Id,3,Tint.B,false);
   }
  }
 }
 C->MarkRenderStateDirty();
}
void FEcho11::Restore(AZeroRunner& G)
{
 const double Begun=FPlatformTime::Seconds();
 for(int32 Who=0;Who<2;++Who){
  Hide(Who);
  Swap(Past[Who],Now[Who]);
  Now[Who].Reset();Due[Who]=0;
  if(Dead!=Who)Fate[Who]=FFate();
 }
 Before=MoveTemp(Falls);
 Falls.Reset();Loose.Reset();Flying.Reset();
 if(auto* C=Trail.Get()){C->ClearInstances();C->SetVisibility(false);}
 const int32 Saved=Dead;
 ++Turn;
 Dead=INDEX_NONE;After=0.f;Beat=0;Wave=-1.f;Drain=0.f;Whole11=true;
 G.Start(G.Seed); // The same street, the same numbers. The match keeps what AXIOM has learned.
 Mark(G);
 if(G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 const double Took=(FPlatformTime::Seconds()-Begun)*1000.;
 RestoreMs=FMath::Max(RestoreMs,Took);
 const int32 Stands=Count(G);
 UE_LOG(LogTemp,Display,TEXT("Echo11 restored for turn %d in %.1f ms street %d first %d %s"),Turn+1,Took,Stands,Census,Stands==Census?TEXT("same"):TEXT("DIFFERENT"));
 if(Saved==0)Say(TEXT("YOU SAW YOUR DEATH.  CHANGE IT"));
 else if(Saved==1)Say(TEXT("AXIOM SAW THE END COMING.  BURY AXIOM AGAIN"));
 else Say(TEXT("YOUR SHADOWS REPEAT THE LAST TURN"));
}
int32 FEcho11::Count(AZeroRunner& G) const
{
 int32 Sum=0;
 TSet<const UInstancedStaticMeshComponent*> Seen;
 for(const auto& B:G.City){
  Sum+=B.Down||B.Delay>=0.f?1000003:0;
  for(const auto& Ref:B.Sources)if(const auto* C=Cast<UInstancedStaticMeshComponent>(Ref.Get());C&&!Seen.Contains(C)){
   Seen.Add(C);
   Sum+=C->GetInstanceCount()+(C->IsVisible()?0:7919);
  }
 }
 return Sum+31*(G.Masonry.Num()+G.Runout.Num()+G.Ruins.Num()+G.Shots.Num()+G.Bits.Num()+G.RemovedProps.Num());
}
float FEcho11::Pace(const AZeroRunner& G) const
{
 if(Turning())return Whole11?1.f:.02f;
 if(Dead==0)return FOrbit10::Pace(G.Flight10&&G.Flight10->On?G.Flight10->Age:0.f);
 return 1.f;
}
double FEcho11::Street(float D) const
{
 if(!Turning())return D*Flow;
 const double Rate=T<Stop?FMath::Lerp(.5,0.,double(T/Stop)):T<Back+.25f?-3.6:FMath::Lerp(-3.6,1.,Echo11::Ease(Back+.25,Whole,T));
 return RealStep*Rate;
}
float FEcho11::Veil() const
{
 return Turning()?FMath::SmoothStep(Back-.34f,Back-.05f,T)*(1.f-FMath::SmoothStep(Back+.20f,Whole-.12f,T)):0.f;
}
// Time has stopped. The picture cuts to a place on the street from where the whole scene can be seen,
// on the side the shadow is going to run to. Without a good place the lens goes on from where it was.
void FEcho11::Stand(AZeroRunner& G)
{
 const UWorld* World=G.GetWorld();
 const FVector Spot=Now[0].Roots.Num()?FVector(Now[0].Roots.Last().GetTranslation()):G.GetActorLocation();
 FVector Way=(G.Home-Spot)*FVector(1.,1.,0.);
 Way=Way.Size()<700.?FVector(-1.,0.,0.):Way.GetSafeNormal();
 FCollisionQueryParams Skip(NAME_None,false,&G);
 Skip.AddIgnoredActor(G.Rival8.Get());
 double Best=.62;
 int32 Order=0;
 FVector Place=From;
 for(const double Far:{1500.,1150.,1900.,820.})for(const double Side:{0.,20.,-20.,42.,-42.})for(const double High:{430.,640.,250.}){
  ++Order;
  FVector P=Spot+Way.RotateAngleAxis(Side,FVector::UpVector)*Far;
  P.Z=G.Home.Z+High;
  const double X=FMath::Abs(P.X),Y=FMath::Abs(P.Y);
  if(FMath::Min(X,Y)>620.||FMath::Max(X,Y)>4650.)continue; // Over one of the two streets.
  if(World->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(85.f),Skip))continue;
  // How much of the way to the place, to what stands over it and to both sides is free.
  double Free11=0.;
  const FVector Across=FVector::CrossProduct(FVector::UpVector,(Spot-P).GetSafeNormal2D());
  for(const FVector& Mark11:{FVector(0.,0.,40.),FVector(0.,0.,420.),Across*420.+FVector(0.,0.,200.),Across*-420.+FVector(0.,0.,200.)}){
   FHitResult Hit;
   const FVector To=Spot+Mark11;
   Free11+=.25*(World->LineTraceSingleByChannel(Hit,P,To,ECC_Visibility,Skip)?Hit.Distance/FVector::Dist(P,To):1.);
  }
  const double Merit=Free11-.004*Order;
  if(Merit>Best){Best=Merit;Place=P;Wide=true;}
 }
 if(Wide){
  From=Place;FromTurn=(Spot+FVector(0.,0.,230.)-Place).Rotation().Quaternion();FromFov=80.f;Room=60.;
  if(G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 }else{
  FHitResult Hit;
  constexpr double High=640.;
  Room=World->SweepSingleByChannel(Hit,From,From+FVector(0.,0.,High),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(28.f),Skip)?FMath::Max(0.,Hit.Distance-20.):High;
 }
 UE_LOG(LogTemp,Display,TEXT("Echo11 rewind seen from %s wide %d merit %.2f rise %.0f"),*From.ToCompactString(),int32(Wide),Best,Room);
}
bool FEcho11::Lens(AZeroRunner& G,FMinimalViewInfo& V)
{
 if(!Holding())return false;
 // The lens rises over the rubble and draws back towards the start, ahead of the shadow and still
 // facing the place. So the fall is seen running backwards, and the shadow comes back to the lens.
 const double U=FMath::Clamp(double((T-Stop)/(Back-Stop)),0.,1.);
 const FVector Start=G.Home+FVector(-388.,84.,58.);
 const FVector Person=Ghosts[0].Shown?Ghosts[0].At:From+FromTurn.GetForwardVector()*400.;
 const FVector Ahead=G.Home+FVector(900.,0.,20.);
 const double Go=Echo11::Ease(Wide?.42:.22,1.,U),Hump=4.*Go*(1.-Go);
 const double Up=Room*Echo11::Ease(0.,.40,U)*(1.-Echo11::Ease(.72,1.,U));
 V.Location=FMath::Lerp(From,Start,Go)+FVector(0.,0.,Up);
 if(FMath::Abs(From.Y)<870.)V.Location.Y*=1.-.85*Hump; // Along the middle of the avenue, clear of canopies and signs.
 // Between the shadow and what stands up again behind it.
 const FVector Scene=From+FromTurn.GetForwardVector()*1500.+FVector(0.,0.,Wide?90.:260.);
 const FVector Watch=FMath::Lerp(FMath::Lerp(Scene,Person,Wide?.35*Echo11::Ease(.0,.5,U):.45+.35*Echo11::Ease(.2,.7,U)),Ahead,Echo11::Ease(.70,1.,U));
 V.Rotation=FQuat::Slerp(FromTurn,(Watch-V.Location).Rotation().Quaternion(),Echo11::Ease(.02,.50,U)).Rotator();
 V.FOV=FMath::Lerp(FromFov,78.f,float(Go))+12.f*float(Echo11::Ease(0.,.4,U)*(1.-Echo11::Ease(.7,1.,U)));
 V.PostProcessSettings.bOverride_MotionBlurAmount=true;
 V.PostProcessSettings.MotionBlurAmount=.06f;
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.PerspectiveNearClipPlane=12.f;
 G.Eye=V.Location;
 return true;
}
void FEcho11::Grade(FMinimalViewInfo& V) const
{
 auto* Ink=Glass.Get();
 if(!Ink||!On)return;
 float Level=0.f,Rise=0.f;
 if(Turning()){
  Level=Whole11?1.f-FMath::SmoothStep(Back+.1f,Whole,T):.08f+.10f*FMath::SmoothStep(0.f,Stop,T)+.82f*FMath::SmoothStep(Back-.72f,Back-.08f,T); // First the street is seen going back.
  Rise=(.42f*FMath::SmoothStep(Stop-.08f,Stop+.42f,T)+.58f*FMath::SmoothStep(Back-.8f,Back-.2f,T))*(1.f-FMath::SmoothStep(Back+.25f,Whole,T));
 }
 const float Shut=Veil();
 if(Level<=.001f&&Rise<=.001f&&Shut<=.001f&&Drain<=.001f&&Wave<-.5f)return;
 Ink->SetScalarParameterValue("Level",Level);
 Ink->SetScalarParameterValue("Vision",Drain);
 Ink->SetScalarParameterValue("Rise",Rise);
 Ink->SetScalarParameterValue("Veil",Shut);
 Ink->SetScalarParameterValue("Run",Run);
 Ink->SetScalarParameterValue("Wave",Wave);
 V.PostProcessSettings.AddBlendable(Ink,1.f);
}

// ---------------------------------------------------------------- frame by frame

void FEcho11::Tick(AZeroRunner& G,float D)
{
 RealStep=0.f;
 if(!On||!G.Versus8||!G.Duel8||!G.Rival8||G.Screen!=EScreen::Run)return;
 Build(G);
 const auto* World=G.GetWorld();
 const float Scale=World->GetWorldSettings()?World->GetWorldSettings()->GetEffectiveTimeDilation():1.f;
 RealStep=FMath::Clamp(D/FMath::Max(.02f,Scale),0.f,.12f);
 LineAge+=RealStep;
 auto& Duel=*G.Duel8;
 for(auto& F:Fate)F.Since+=RealStep;
 if(!Census&&Duel.Stage==EStage8::Count)Census=Count(G);
 if(Turning()){
  T+=RealStep;
  Run+=RealStep*FMath::SmoothStep(Stop-.1f,Stop+.3f,T)*(1.f-1.15f*FMath::SmoothStep(Back+.35f,Whole,T));
  if(T>=Stop&&!Turned11){
   Turned11=true;
   Conceal(G);
   Stand(G);
   G.Cue42("Echo_Rewind","time_back",{},1.f,4);
  }
  if(T>=Stop&&!Whole11){
   Draw(G,FMath::Clamp((T-Stop)/(Back-Stop),0.f,1.f));
   if(T>=Back)Restore(G);
  }else if(Whole11&&T>=Back+.30f&&!Freed){
   Freed=true;
   Muffle(G,false);
   G.Cue42("Echo_Release","time_forward",{},1.f,4);
  }
  if(T>=Whole){
   T=-1.f;Flow=1.f;
   Duel.Stage=EStage8::Fight;Duel.Age=0.f;Duel.Clock=0.f;
   for(auto& F:Fate)if(F.Set)F.Since=0.f;
  }
  UGameplayStatics::SetGlobalTimeDilation(&G,Pace(G));
  return;
 }
 if(Dead!=INDEX_NONE){
  // It is shown as it would be: slow, close, and then the colour runs out of everything but the paint.
  After+=D;
  Drain=FMath::SmoothStep(.55f,1.35f,Duel.Age);
  if(Duel.Age>=Dying)Begin(G);
  return;
 }
 if(Duel.Stage!=EStage8::Fight)return;
 const float Rest=Left(G);
 Wave=-1.f;Flow=1.f;
 if(Rest<=0.f){
  if(Last())Finish(G);else Begin(G);
  return;
 }
 if(!Last()&&Rest<Warning){
  // The rain slows down, the city goes quiet, three waves run through the light.
  Flow=FMath::Lerp(.14f,1.f,FMath::SmoothStep(.4f,Warning,Rest));
  Wave=1.08f-1.25f*FMath::Frac(Warning-Rest);
  Muffle(G,true);
  const int32 Told=1+FMath::FloorToInt32(Warning-Rest);
  if(Told>Beat){Beat=Told;G.Cue42("Trace","turn_ends",{},.9f,4);}
 }
 if(Turn==0)return;
 const float Next=Duel.Clock+D;
 for(int32 Who=0;Who<2;++Who){
  const auto& Tape=Past[Who];
  auto& Ghost=Ghosts[Who];
  if(!Tape.Times.Num())continue;
  const float Gone=Next-Tape.End;
  if(Gone>Fading){if(Ghost.Shown)Hide(Who);continue;}
  if(Gone>0.f&&Ghost.Leaving<0.f){
   Ghost.Leaving=0.f;
   G.Cue42("Trace_Dissolve","shadow_gone",Ghost.At,.8f);
  }
  const FVector Owner=Who?G.Rival8->Centre():G.GetActorLocation();
  // While it runs in the body of its owner there is nothing to see, and right before the lens it would only blind.
  const double Apart=FVector::Dist(Owner,Ghost.At);
  float Fade=float(Echo11::Ease(70.,210.,Apart)*Echo11::Ease(70.,190.,FVector::Dist(G.Eye,Ghost.At)));
  Fade*=1.f-FMath::SmoothStep(0.f,Fading,Gone);
  const auto& F=Fate[Who];
  const float Heat=F.Set?FMath::SmoothStep(-6.f,-.4f,Next-F.At)*(Who?.55f:1.f):0.f;
  Show(G,Who,Tape,FMath::Min(Next,Tape.End),FMath::Max(.013f,Fade),Heat);
 }
 for(int32 Who=0;Who<2;++Who){
  auto& F=Fate[Who];
  if(!F.Set)continue;
  const float Ahead=F.At-Next;
  if(!F.Passed&&Ahead<=0.f){
   // The moment has come and the fighter still stands.
   F.Passed=true;F.Since=0.f;
   UE_LOG(LogTemp,Display,TEXT("Echo11 fate passed turn %d side %d at %.2f"),Turn+1,Who,Duel.Clock);
  }
  // It is changed only when the same fall can no longer bury them.
  if(F.Passed&&!F.Told&&Dead==INDEX_NONE&&F.Since>.6f&&(F.Since>5.f||!(Who?G.Rival8->Threat(G.Rival8->GetActorLocation())>.3:G.InDanger()))){
   F.Told=true;++Changed;
   Say(Who?TEXT("AXIOM CHANGED THE FUTURE"):TEXT("FUTURE CHANGED"));
   G.Cue42(Who?"Danger":"Confirm","future_changed",{},.9f,4);
   UE_LOG(LogTemp,Display,TEXT("Echo11 future changed turn %d side %d at %.2f"),Turn+1,Who,Duel.Clock);
  }
  if(auto* Ink=F.Ink.Get()){
   const float Clear=F.Passed?1.f-FMath::SmoothStep(.1f,1.1f,F.Since):FMath::SmoothStep(0.f,.7f,F.Since);
   Ink->SetScalarParameterValue("Near",F.Passed?1.f:1.f-FMath::Clamp(Ahead/FMath::Max(3.f,F.At),0.f,1.f));
   Ink->SetScalarParameterValue("Fade",Clear*(Who?.55f:1.f));
   if(F.Passed&&F.Since>1.2f&&F.Mark.IsValid()){F.Mark->DestroyComponent();F.Mark.Reset();}
  }
 }
}
