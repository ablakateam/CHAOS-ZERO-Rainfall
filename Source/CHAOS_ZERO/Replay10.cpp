#include "Replay10.h"
#include "UObject/UObjectIterator.h"
#include "Zero.h"
#include "Duel8.h"
#include "Rival8.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"

namespace Replay10
{
const FTransform Away(FQuat::Identity,FVector(0,0,-300),FVector(.0001));
constexpr int32 Slots[]={3,4,5,6,17,18}; // The things in hand and on the back, in the order AXIOM keeps his.
constexpr int32 Shots=340;
constexpr double Near=2400.;  // Rubble farther from both fighters is not taped.
double Ease(double A,double B,double X){return FMath::SmoothStep(A,B,X);}
FCollisionObjectQueryParams Solid()
{
 FCollisionObjectQueryParams Mask(ECC_WorldStatic);
 Mask.AddObjectTypesToQuery(ECC_WorldDynamic);
 Mask.AddObjectTypesToQuery(ECC_PhysicsBody);
 return Mask;
}
void Ignore(const AZeroRunner& G,FCollisionQueryParams& Skip)
{
 Skip.AddIgnoredActor(&G);
 if(G.Source5)Skip.AddIgnoredActor(G.Source5.Get());
 if(G.NovaActor6)Skip.AddIgnoredActor(G.NovaActor6.Get());
 if(G.Rival8){Skip.AddIgnoredActor(G.Rival8.Get());Skip.AddIgnoredActor(G.Rival8->Driver.Get());}
}
// How far along A to B a turned box is met, or a negative value.
double Meets(const FVector& A,const FVector& B,const FVector& Centre,const FQuat& Q,const FVector& Half)
{
 const FVector P=Q.UnrotateVector(A-Centre),D=Q.UnrotateVector(B-A);
 double In=0.,Out=1.;
 for(int32 K=0;K<3;++K){
  if(FMath::Abs(D[K])<1.e-6){if(FMath::Abs(P[K])>Half[K])return -1.;continue;}
  double T0=(-Half[K]-P[K])/D[K],T1=(Half[K]-P[K])/D[K];
  if(T0>T1)::Swap(T0,T1);
  In=FMath::Max(In,T0);Out=FMath::Min(Out,T1);
  if(In>Out)return -1.;
 }
 return In;
}
double Apart(const FVector& P,const FVector& Centre,const FQuat& Q,const FVector& Half)
{
 const FVector L=Q.UnrotateVector(P-Centre).GetAbs()-Half;
 return L.ComponentMax(FVector::ZeroVector).Size();
}
// R12. The box around everything that is fixed to a piece, in its own turned frame, in centimetres. The
// core of a girder is a third as wide as its flanges: they filled the lens at the blow and nobody saw it.
FBox Whole(const AActor& Model)
{
 const FTransform Own(Model.GetActorQuat(),Model.GetActorLocation());
 FBox All(ForceInit);
 TInlineComponentArray<UStaticMeshComponent*> Every(&Model);
 for(const auto* C:Every){
  if(!C->GetStaticMesh()||C!=Model.GetRootComponent()&&!C->IsVisible())continue;
  const FBox Bare=C->GetStaticMesh()->GetBounds().GetBox();
  if(const auto* Many=Cast<UInstancedStaticMeshComponent>(C)){
   FTransform At10;
   for(int32 I=0;I<Many->GetInstanceCount();++I)if(Many->GetInstanceTransform(I,At10,true))All+=Bare.TransformBy(At10.GetRelativeTransform(Own));
  }else All+=Bare.TransformBy(C->GetComponentTransform().GetRelativeTransform(Own));
 }
 return All.IsValid?All:FBox(FVector::ZeroVector,FVector::ZeroVector);
}
// What stands between the lens and the figure, well clear of it, is left out of the shot.
// The planner and the picture have to agree on this.
bool Covers(double Cross,double Line,double Skin10){return Cross>=0.&&(1.-Cross)*Line>Skin10;}
const FVector Chin(0.,0.,15.);
bool Cleared(double Cross,double Line){return Cross>=0.&&Cross<.74&&(1.-Cross)*Line>82.;}
template<typename F> void Each(const FReplay10& R,const FReplay10::FShot10& Shot,double T,F&& Do)
{
 for(const auto& Piece:Shot.Pieces)Do(R.Tracks[Piece.Track],FVector(Piece.P),FQuat(Piece.Q));
 for(const auto& Still:R.Stills)if(Still.From<=R.Hit+T&&Still.To>R.Hit+T&&R.Tracks[Still.Track].Half.Size()>=34.)Do(R.Tracks[Still.Track],Still.P,Still.Q);
}
FReplay10::FWallPose PoseOf(const FTopple10& T)
{
 FReplay10::FWallPose W;
 W.Section=T.Section;W.Move[0]=T.Move[0];W.Move[1]=T.Move[1];
 T.Extent(W.Stump,W.Base,W.Top);
 return W;
}
// The leaning copy of a building has no body. How far along A to B it is met, or a negative value.
double Screens(const AZeroRunner& G,const FReplay10::FWallPose& W,const FVector& A,const FVector& B)
{
 const auto& H=G.City[W.Section];
 double First=-1.;
 for(int32 K=0;K<2;++K){
  const double Low=K?W.Base:0.,High=K?W.Top:W.Stump;
  if(High<Low+20.)continue;
  const FVector P=H.R.UnrotateVector(W.Move[K].InverseTransformPosition(A)-H.P),Q=H.R.UnrotateVector(W.Move[K].InverseTransformPosition(B)-H.P);
  const double At10=Meets(P,Q,FVector(0.,535.,.5*(Low+High)),FQuat::Identity,FVector(488.,602.,.5*(High-Low)));
  if(At10>=0.&&(First<0.||At10<First))First=At10;
 }
 return First;
}
// Awnings, lanterns and shop signs of a front that stands have no body either.
bool Shopfront(const AZeroRunner& G,const FVector& P)
{
 for(const auto& B:G.City)if(!B.Down&&B.Type==EBlockType::Tower&&FVector::DistSquared2D(B.P,P)<FMath::Square(1300.)){
  const FVector L=B.R.UnrotateVector(P-B.P);
  if(FMath::Abs(L.X)<520.&&L.Y>-230.&&L.Y<1140.&&L.Z<620.)return true;
 }
 return false;
}
}

// ---------------------------------------------------------------- the live flight
float FOrbit10::Pace(float T)
{
 const float Low=FMath::Lerp(FMath::Lerp(.35f,.12f,FMath::SmoothStep(0.f,.10f,T)),.26f,FMath::SmoothStep(.45f,.9f,T));
 return FMath::Lerp(Low,1.f,FMath::SmoothStep(1.9f,2.8f,T));
}
void FOrbit10::Begin(AZeroRunner& G,const FVector& Subject,bool CutTo,TOptional<double> End)
{
 using namespace Replay10;
 Reset();On=true;Cut=CutTo;Focus=Subject;
 if(const auto* Camera=G.PC?G.PC->PlayerCameraManager.Get():nullptr){
  From=Camera->GetCameraLocation();FromTurn=Camera->GetCameraRotation().Quaternion();FromFov=Camera->GetFOVAngle();
 }else{From=G.Eye;FromTurn=(Subject-G.Eye).Rotation().Quaternion();}
 const FVector Arm=From-Subject;
 const auto Mask=Solid();
 FCollisionQueryParams Skip(NAME_None,false);
 Ignore(G,Skip);
 auto Open=[&](double Yaw,double Pitch,double Reach){
  const FVector P=Subject+FRotator(Pitch,Yaw,0.).Vector()*Reach;
  if(G.GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(28.f),Skip))return 0.;
  FHitResult Met;
  return G.GetWorld()->LineTraceSingleByObjectType(Met,P,Subject,Mask,Skip)&&FVector::Dist(Met.ImpactPoint,Subject)>115.?.25:1.;
 };
 double Top=-1.;
 const int32 Starts=Cut?12:1;
 for(int32 I=0;I<Starts;++I)for(const double Side:{1.,-1.}){
  const double First=Arm.Rotation().Yaw+30.*I;
  double Merit=0.;
  for(int32 K=0;K<8;++K)Merit+=FMath::Max(Open(First+Side*30.*K,13.,240.),.8*Open(First+Side*30.*K,34.,240.));
  if(Merit>Top+.01){Top=Merit;Yaw0=First;Dir=Side;}
 }
 if(End.IsSet()){
  // The longer way round, at least half a turn.
  const double Ahead=FRotator::ClampAxis(End.GetValue()-Yaw0);
  Dir=Ahead>=180.?1.:-1.;Sweep=Ahead>=180.?Ahead:360.-Ahead;
 }
 Reach0=Cut?430.:FMath::Clamp(Arm.Size(),200.,520.);
 Lift0=Cut?16.:FMath::Clamp(Arm.Rotation().Pitch,4.,40.);
 Lens=Cut?Subject+FRotator(Lift0,Yaw0,0.).Vector()*Reach0:From;
 if(Cut&&G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 UE_LOG(LogTemp,Display,TEXT("Orbit10 cut %d open %.1f of 8 yaw %.0f dir %.0f at %s"),int(Cut),Top,Yaw0,Dir,*Subject.ToCompactString());
}
void FOrbit10::View(AZeroRunner& G,FMinimalViewInfo& V,const FVector& Subject,float Real)
{
 using namespace Replay10;
 Age+=Real;
 Focus=FMath::VInterpTo(Focus,Subject,Real,9.f);
 const double U=FMath::Clamp(double(Age)/Length,0.,1.);
 auto YawAt=[&](double X){return Yaw0+Dir*Sweep*(.5*X+.5*Ease(0.,1.,X));};
 const double Lift=FMath::Lerp(Lift0,10.,Ease(0.,.55,Age))+12.*Ease(2.1,3.4,Age);
 const double Near10=FMath::Lerp(270.,205.,Ease(.4,1.7,Age));
 const double Reach=FMath::Lerp(FMath::Lerp(Reach0,Near10,Ease(0.,.6,Age)),370.,Ease(1.9,3.4,Age));
 const auto Mask=Solid();
 FCollisionQueryParams Skip(NAME_None,false);
 Ignore(G,Skip);
 auto Spot=[&](double Yaw,double Up,double Part){
  FVector P=Focus+FRotator(FMath::Min(78.,Lift+Up),Yaw,0.).Vector()*(Reach*Part);
  P.Z=FMath::Max(P.Z,G.PavingZ(P)+26.);
  return P;
 };
 TArray<FReplay10::FWallPose,TInlineAllocator<4>> Leaning;
 if(G.Topples10)for(const auto& T:G.Topples10->Live)if(T->Built)Leaning.Add(PoseOf(*T));
 auto Shut=[&](const FVector& P){
  FHitResult Met;
  for(const auto& W:Leaning)if(const double Cross=Screens(G,W,P,Focus);Cross>=0.&&(1.-Cross)*FVector::Dist(P,Focus)>90.)return true;
  return G.GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(20.f),Skip)||
   (G.GetWorld()->LineTraceSingleByObjectType(Met,P,Focus,Mask,Skip)&&FVector::Dist(Met.ImpactPoint,Focus)>105.);
 };
 // Over or in front of whatever comes between, whichever is the shorter way.
 double Low=1.e9,Up=Rise,Part=Scale;
 for(const double Lifted:{0.,9.,20.,34.,50.})for(const double Closer:{1.,.78,1.3}){
  double Cost=FMath::Abs(Lifted-Rise)*.02+FMath::Abs(Closer-Scale)*.8+Lifted*.012;
  if(Cost>=Low)continue;
  if(Shut(Spot(YawAt(U),Lifted,Closer)))Cost+=10.;
  if(Cost<Low&&Shut(Spot(YawAt(FMath::Min(1.,U+.055)),Lifted,Closer)))Cost+=3.;
  if(Cost<Low){Low=Cost;Up=Lifted;Part=Closer;}
 }
 Rise=FMath::FInterpTo(Rise,Up,double(Real),5.);
 Scale=FMath::FInterpTo(Scale,Part,double(Real),5.);
 FVector P=Spot(YawAt(U),Rise,Scale);
 FHitResult Wall;
 const FVector Heart=Focus+FVector(0.,0.,22.);
 if(G.GetWorld()->SweepSingleByObjectType(Wall,Heart,P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(9.f),Skip)&&!Wall.bStartPenetrating&&Wall.Distance>125.)
  P=Wall.Location;
 const double Join=Cut?1.:Ease(0.,.6,Age);
 Lens=FMath::Lerp(From,P,Join);
 Unveil(G,Lens,Focus,Real);
 V.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 V.Location=Lens;
 FRotator Facing=(Focus+FVector(0.,0.,10.)-Lens).Rotation();
 Facing.Roll=-Dir*5.5*FMath::Sin(UE_PI*U);
 V.Rotation=FQuat::Slerp(FromTurn,Facing.Quaternion(),Cut?1.:Ease(0.,.42,Age)).Rotator();
 V.FOV=float(FMath::Lerp(FMath::Lerp(Cut?60.:double(FromFov),52.,Ease(0.,.6,Age)),62.,Ease(2.,3.4,Age)));
 V.PerspectiveNearClipPlane=12.f;
 const double Jolt=.9*FMath::Exp(-5.5*Age);
 V.Rotation+=FRotator(Jolt*FMath::Sin(Age*71.),.7*Jolt*FMath::Cos(Age*57.),.9*Jolt*FMath::Sin(Age*43.));
}

void FOrbit10::Unveil(AZeroRunner& G,const FVector& Glass,const FVector& Mark10,float Real)
{
 using namespace Replay10;
 if(!G.PC)return;
 const double Line=FVector::Dist(Glass,Mark10);
 // 2 touches the glass, 1 stands between, 0 is out of the way.
 auto Before=[&](const FVector& Centre,const FQuat& Q,const FVector& Half){
  if(FMath::PointDistToSegment(Centre,Glass,Mark10)>Half.Size()+50.)return 0;
  if(Apart(Glass,Centre,Q,Half)<44.)return 2;
  const double Cross=Meets(Glass,Mark10,Centre,Q,Half);
  return Cross>=0.&&(1.-Cross)*Line>105.?1:0;
 };
 auto Veil=[&](AActor* A){
  const auto* C=A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
  if(!C||!C->GetStaticMesh()||G.PC->HiddenActors.Contains(A))return;
  const FBox* Known12=Wholes.Find(A);
  const FBox& B=Known12?*Known12:Wholes.Add(A,Whole(*A));
  const FVector Half=B.GetExtent();
  if(Half.Size()<30.)return;
  const FQuat Q=A->GetActorQuat();
  const int32 State=Before(A->GetActorLocation()+Q.RotateVector(B.GetCenter()),Q,Half);
  if(!State)return;
  // A slab may sweep through the picture. In slow motion that is a tenth of a second, no more.
  float& Stood=Veils.FindOrAdd(A);
  Stood+=Real;
  if(State==2||Stood>.10f)G.PC->HiddenActors.Add(A);
 };
 for(const auto& F:G.Masonry)Veil(F.Model.Get());
 for(const auto& F:G.Runout)Veil(F.Model.Get());
 if(G.Topples10)for(auto* List:{&G.Topples10->Scatter.Active,&G.Topples10->Scatter.Rested})for(auto& B:*List)
  if(!B.Out&&B.Half.Size()>26.&&Before(B.P,B.Q,B.Half))G.Topples10->Scatter.Drop(B);
}
bool FOrbit10::Bars(const UStaticMesh* Shape,const FTransform& Tx) const
{
 using namespace Replay10;
 if(!Rest||!Shape)return false;
 const auto B=Shape->GetBounds();
 const FVector Size=Tx.GetScale3D(),Half=B.BoxExtent*Size.GetAbs(),Centre=Tx.TransformPosition(B.Origin);
 if(Apart(RestAt,Centre,Tx.GetRotation(),Half)<60.)return true;
 const double Cross=Meets(RestAt,Focus,Centre,Tx.GetRotation(),Half);
 return Cross>=0.&&(1.-Cross)*FVector::Dist(RestAt,Focus)>105.;
}
// The closing view of the finale stands at the kerb. Under a whole building it saw the side of a slab.
// The flight ends above the rubble instead, where most of the body can be seen.
void FOrbit10::Settle(AZeroRunner& G,const FVector& Subject,const USkeletalMeshComponent* Who)
{
 using namespace Replay10;
 if(Judged)return;
 Judged=true;
 const auto Mask=Solid();
 FCollisionQueryParams Skip(NAME_None,false);
 Ignore(G,Skip);
 if(G.PC)for(const auto& A:G.PC->HiddenActors)if(A)Skip.AddIgnoredActor(A.Get());
 // What still moves and what never had a body stands in the way as well.
 struct FSolid10 { FVector C,Half; FQuat Q; };
 TArray<FSolid10> Loose;
 auto Take=[&](AActor* A){
  const auto* C=A?Cast<UStaticMeshComponent>(A->GetRootComponent()):nullptr;
  if(!C||!C->GetStaticMesh()||(G.PC&&G.PC->HiddenActors.Contains(A)))return;
  const FBox B=Whole(*A);
  const FVector Half=B.GetExtent();
  const FQuat Q=A->GetActorQuat();
  const FVector Centre=A->GetActorLocation()+Q.RotateVector(B.GetCenter());
  if(Half.Size()>18.&&FVector::Dist(Centre,Subject)<1000.)Loose.Add({Centre,Half,Q});
 };
 for(const auto& F:G.Masonry)Take(F.Model.Get());
 for(const auto& F:G.Runout)Take(F.Model.Get());
 if(G.Topples10)for(const auto* List:{&G.Topples10->Scatter.Active,&G.Topples10->Scatter.Rested})for(const auto& B:*List)
  if(!B.Out&&B.Half.Size()>18.&&FVector::Dist(B.P,Subject)<1000.)Loose.Add({B.P,B.Half,B.Q});
 // How far from A something is met on the way to B, or the whole way.
 auto Free10=[&](const FVector& A,const FVector& B){
  const double Way=FVector::Dist(A,B);
  double First=Way;
  FHitResult Met;
  if(G.GetWorld()->LineTraceSingleByObjectType(Met,A,B,Mask,Skip))First=Met.Distance;
  for(const auto& X:Loose){
   if(FMath::PointDistToSegment(X.C,A,B)>X.Half.Size())continue;
   if(const double Cross=Meets(A,B,X.C,X.Q,X.Half);Cross>=0.)First=FMath::Min(First,Cross*Way);
  }
  return First;
 };
 TArray<FVector,TInlineAllocator<4>> Marks;
 for(const TCHAR* Bone:{TEXT("head"),TEXT("spine_05"),TEXT("pelvis"),TEXT("calf_l")})
  Marks.Add((Who?Who->GetBoneLocation(Bone):G.NovaBody6?G.NovaBody6->GetBoneLocation(Bone):Subject)+FVector(0,0,10));
 const double Now=(Lens-Subject).Rotation().Yaw;
 double Top=-1.e9,Saw=0.,Clutter=0.;
 // R12. Closer and lower as well: under a slab the body is often open only from the side.
 for(const double Reach:{235.,340.,480.,660.})for(const double Lift:{14.,28.,41.,56.})for(int32 I=0;I<12;++I){
  const double Yaw=Now+30.*I,Room12=Reach<300.?34.:60.;
  const FVector P=Subject+FRotator(Lift,Yaw,0.).Vector()*Reach;
  if(P.Z<G.PavingZ(P)+(Lift<20.?52.:120.)||Shopfront(G,P))continue;
  if(G.GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(float(Room12)),Skip))continue;
  if(Loose.ContainsByPredicate([&](const FSolid10& X){return Apart(P,X.C,X.Q,X.Half)<Room12;}))continue;
  // What lies right on the body cannot be avoided, but a side from which nothing covers it is worth more.
  // Before H1219 both counted the same, and the result showed the slab.
  double Bare12=0.,Laid12=0.;
  for(const FVector& M:Marks){
   const double Gap12=FVector::Dist(P,M)-Free10(P,M);
   if(Gap12<4.)Bare12+=1./Marks.Num();else if(Gap12<45.)Laid12+=1./Marks.Num();
  }
  const double Seen=Bare12+.4*Laid12;
  if(2.*Seen<=Top)continue;
  double Near10=0.;
  const FRotator Aim=(Subject-P).Rotation();
  for(const double Side:{-24.,0.,24.})for(const double Up:{-13.,13.})
   if(Free10(P,P+(Aim+FRotator(Up,Side,0.)).Vector()*Reach*.5)<Reach*.49)Near10+=1./6.;
  const double Merit=2.*Seen-1.2*Near10-FMath::Abs(Reach-480.)/900.-FMath::Abs(Lift-41.)/90.
   -FMath::Abs(FMath::FindDeltaAngleDegrees(Now,Yaw))/260.-(Free10(Lens,P)<FVector::Dist(Lens,P)-1.?.35:0.);
  if(Merit>Top){Top=Merit;RestSeen=Saw=Seen;Clutter=Near10;RestAt=P;Rest=true;}
 }
 UE_LOG(LogTemp,Display,TEXT("Orbit10 rest %d seen %.2f clutter %.2f merit %.2f at %s"),int(Rest),Saw,Clutter,Top,*RestAt.ToCompactString());
 if(!Rest)return;
 RestTurn=(Subject+FVector(0.,0.,24.)-RestAt).Rotation();
 RestTurn.Yaw-=11.; // The result stands on the left.
}

// ---------------------------------------------------------------- the tape
double FReplay10::Pace(double T)
{
 static constexpr double At10[]={-.55,-.20,-.05,.07,.40,.75},Of[]={.85,.30,.10,.10,.32,.85};
 if(T<=At10[0])return Of[0];
 for(int32 I=1;I<UE_ARRAY_COUNT(At10);++I)if(T<At10[I])return FMath::Lerp(Of[I-1],Of[I],(T-At10[I-1])/(At10[I]-At10[I-1]));
 return Of[UE_ARRAY_COUNT(Of)-1];
}
USkeletalMeshComponent* FReplay10::Skin(const AZeroRunner& G,int32 Who) const
{
 return Who==0?G.NovaBody6.Get():G.Rival8?G.Rival8->Body.Get():nullptr;
}
AActor* FReplay10::Item(const AZeroRunner& G,int32 Who,int32 I) const
{
 if(Who==0)return G.Wear.IsValidIndex(Replay10::Slots[I])?G.Wear[Replay10::Slots[I]].Get():nullptr;
 return G.Rival8&&G.Rival8->Held.IsValidIndex(I)?G.Rival8->Held[I].Get():nullptr;
}
// What a piece looks like is noted once, so it can be shown after the piece itself is gone.
int32 FReplay10::TrackOf(AZeroRunner& G,AActor* Model)
{
 if(const int32* Old=Known.Find(Model))return *Old;
 const int32 Id=Tracks.AddDefaulted();
 Known.Add(Model,Id);
 auto& T=Tracks[Id];
 const FTransform Own(Model->GetActorQuat(),Model->GetActorLocation());
 const FBox Box12=Replay10::Whole(*Model);
 T.Mid=Box12.GetCenter();T.Half=Box12.GetExtent();
 TInlineComponentArray<UStaticMeshComponent*> Parts(Model);
 for(auto* C:Parts){
  if(!C->GetStaticMesh())continue;
  if(!C->IsVisible())continue;
  if(auto* Many=Cast<UInstancedStaticMeshComponent>(C)){
   const int32 Pool=Many->GetInstanceCount()?Ghost.PoolFor(G,C):INDEX_NONE;
   for(int32 I=0;Pool!=INDEX_NONE&&I<Many->GetInstanceCount();++I){
    FTransform At10;Many->GetInstanceTransform(I,At10,true);
    T.Parts.Add({Pool,INDEX_NONE,At10.GetRelativeTransform(Own)});
   }
  }else if(const int32 Pool=Ghost.PoolFor(G,C);Pool!=INDEX_NONE)
   T.Parts.Add({Pool,INDEX_NONE,C->GetComponentTransform().GetRelativeTransform(Own)});
 }
 return Id;
}
int32 FReplay10::TrackOf(AZeroRunner& G,const FScatter10::FBody& Body)
{
 if(const int32* Old=Loose.Find(Body.Id))return *Old;
 const int32 Id=Tracks.AddDefaulted();
 Loose.Add(Body.Id,Id);
 Tracks[Id].Half=Body.Half;
 const auto& From=G.Topples10->Scatter.Pools;
 for(const auto& Part:Body.Parts)if(From.IsValidIndex(Part.Pool))
  if(const int32 Pool=Ghost.PoolFor(G,From[Part.Pool].Comp.Get());Pool!=INDEX_NONE)Tracks[Id].Parts.Add({Pool,INDEX_NONE,Part.Rel});
 return Id;
}
void FReplay10::Rest(UInstancedStaticMeshComponent* Batch,const FTransform& Tx)
{
 if(!Done&&Bound)Stamps.Add({Batch,Tx,Now});
}
void FReplay10::Lie(AZeroRunner& G,const FScatter10::FBody& Body)
{
 if(!Done&&Bound)Stills.Add({TrackOf(G,Body),Body.P,Body.Q,Now});
}
void FReplay10::Rise(const FScatter10::FBody& Body)
{
 if(Done||!Bound)return;
 if(const int32* Id=Loose.Find(Body.Id))for(int32 I=Stills.Num()-1;I>=0;--I)if(Stills[I].Track==*Id){Stills[I].To=Now;break;}
}
// Rubble settles into batches while the live flight goes on. For the cut such a batch steps aside
// as a whole, without touching its bodies, and is drawn again as it was at each moment of the tape.
void FReplay10::Absorb(AZeroRunner& G)
{
 const double Zero=Hit+S0;
 auto Put=[&](UInstancedStaticMeshComponent* C,const FTransform& Tx,double From){
  const int32 Pool=Ghost.PoolFor(G,C);
  if(Pool==INDEX_NONE)return;
  const int32 Id=Tracks.AddDefaulted();
  auto& T=Tracks[Id];
  const auto B=C->GetStaticMesh()->GetBounds();
  const FVector Size=Tx.GetScale3D();
  T.Used=true;T.Mid=B.Origin*Size;T.Half=B.BoxExtent*Size.GetAbs();
  T.Parts.Add({Pool,INDEX_NONE,FTransform(FQuat::Identity,FVector::ZeroVector,Size)});
  Stills.Add({Id,Tx.GetLocation(),Tx.GetRotation(),From});
 };
 for(;StampNext<Stamps.Num();++StampNext){
  const auto& New=Stamps[StampNext];
  auto* C=New.Batch.Get();
  if(New.Time<=Zero||!C||!C->GetStaticMesh())continue;
  if(!Batches.Contains(C)){
   Batches.Add(C);
   for(int32 I=0;I<C->GetInstanceCount();++I){
    FTransform Tx;
    if(!C->GetInstanceTransform(I,Tx,true))continue;
    bool Later=false;
    for(int32 K=StampNext;K<Stamps.Num()&&!Later;++K)Later=Stamps[K].Batch==C&&Stamps[K].Tx.GetLocation().Equals(Tx.GetLocation(),.1);
    if(!Later)Put(C,Tx,-1.e9);
   }
  }
  if(New.Time<=Hit+S1)Put(C,New.Tx,New.Time);
 }
}
void FReplay10::Lay(int32 Budget)
{
 for(;Built<Tracks.Num()&&Budget>0;++Built)if(Tracks[Built].Used)for(auto& Part:Tracks[Built].Parts){
  if(auto* C=Ghost.Pools[Part.Pool].Comp.Get())Part.Slot=C->AddInstance(Replay10::Away,true);
  --Budget;
 }
}
void FReplay10::Record(AZeroRunner& G,float Dt)
{
 using namespace Replay10;
 if(Dt<=0.f||!G.Rival8||!G.NovaBody6||!G.Duel8)return;
 Now+=Dt;
 if(Sealed||Done||Playing)return;
 if(Victim==INDEX_NONE&&G.Duel8->Stage!=EStage8::Fight)return;
 // Finer around the blow, where the cut runs ten times slower.
 if(Now-Last<(Victim==INDEX_NONE?1./90.:1./220.))return;
 const double Begin=FPlatformTime::Seconds();
 if(!Bound){
  Bound=true;
  for(int32 Who=0;Who<2;++Who)
   Skin(G,Who)->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(&G,[this,&G,Who]{Publish(G,Who);}));
 }
 Last=Now;
 if(Ring.Num()<Shots)Ring.SetNum(Shots);
 auto& Shot=Ring[Next];
 Next=(Next+1)%Shots;Filled=FMath::Min(Filled+1,Shots);
 Shot.Time=Now;
 for(int32 Who=0;Who<2;++Who){
  auto* C=Skin(G,Who);
  auto& F=Shot.Figure[Who];
  F.Root=C->GetComponentTransform();
  const auto& Pose=C->GetComponentSpaceTransforms();
  F.Bones.SetNumUninitialized(Pose.Num(),EAllowShrinking::No);
  for(int32 I=0;I<Pose.Num();++I)F.Bones[I]=FTransform3f(Pose[I]);
  F.Items=0;
  for(int32 I=0;I<UE_ARRAY_COUNT(Slots);++I)if(const auto* A=Item(G,Who,I);A&&!A->IsHidden())F.Items|=1u<<I;
 }
 Shot.Pieces.Reset();
 const FVector One=G.GetActorLocation(),Two=G.Rival8->Centre();
 auto Take=[&](AActor* Model){
  if(!Model||!Model->GetRootComponent())return;
  const FVector P=Model->GetActorLocation();
  if(FMath::Min(FVector::DistSquared2D(P,One),FVector::DistSquared2D(P,Two))>FMath::Square(Near))return;
  Shot.Pieces.Add({TrackOf(G,Model),FVector3f(P),FQuat4f(Model->GetActorQuat())});
 };
 for(const auto& F:G.Masonry)Take(F.Model.Get());
 for(const auto& F:G.Runout)Take(F.Model.Get());
 for(const auto& Flying:G.Shots)if(Flying.Windup<=0.f)Take(Flying.Model.Get()); // It may be the one.
 // A part that the live lens left out of its own picture still belongs on the tape.
 if(G.Topples10)for(const auto& B:G.Topples10->Scatter.Active)
  if(FMath::Min(FVector::DistSquared2D(B.P,One),FVector::DistSquared2D(B.P,Two))<FMath::Square(Near))Shot.Pieces.Add({TrackOf(G,B),FVector3f(B.P),FQuat4f(B.Q)});
 Shot.Walls.Reset();
 if(G.Topples10)for(const auto& T:G.Topples10->Live)if(T->Built)Shot.Walls.Add(PoseOf(*T));
 if(Victim==INDEX_NONE){
  // Nothing older than the tape is of use.
  const double Old=Now-Before-.6;
  int32 Spent=0;
  while(Spent<Hides.Num()&&Hides[Spent].Time<Old)++Spent;
  if(Spent>64)Hides.RemoveAt(0,Spent,EAllowShrinking::No);
  for(int32 I=Walls.Num()-1;I>=0;--I)if(Walls[I].Time<Old){
   if(auto* A=Walls[I].Frame.Get())A->Destroy();
   Walls.RemoveAtSwap(I);
  }
 }else if(Now>=Hit+Beyond)Sealed=true;
 WorstTape=FMath::Max(WorstTape,(FPlatformTime::Seconds()-Begin)*1000.);
}
void FReplay10::Hide(UInstancedStaticMeshComponent* Batch,int32 Item10,const FTransform& Rest)
{
 if(Batch&&!Sealed&&!Done)Hides.Add({Batch,Item10,Rest,Now});
}
bool FReplay10::Keep(int32 Section,AActor* Frame,USceneComponent* A,USceneComponent* B)
{
 if(!Frame||Sealed||Done||Playing||!Filled)return false;
 Frame->SetActorHiddenInGame(true);
 Walls.Add({Section,Now,Frame,{A,B}});
 return true;
}
void FReplay10::Mark(AZeroRunner& G,int32 Who,const FVector& Point)
{
 if(Victim!=INDEX_NONE||Done||!G.Cine10())return;
 if(Filled<24){Done=true;return;} // Nothing to show yet.
 Victim=Who;Hit=Now;Blow=Point;
}

// ---------------------------------------------------------------- the plan of the cut
int32 FReplay10::At(double T,double& Alpha) const
{
 int32 Low=0,High=Order.Num()-1;
 while(High-Low>1){const int32 Mid10=(Low+High)/2;(Ring[Order[Mid10]].Time-Hit<=T?Low:High)=Mid10;}
 const double A=Ring[Order[Low]].Time-Hit,B=Ring[Order[High]].Time-Hit;
 Alpha=B>A?FMath::Clamp((T-A)/(B-A),0.,1.):0.;
 return Low;
}
FVector FReplay10::Along(const TArray<FVector>& Line,double T) const
{
 double Alpha=0.;
 const int32 I=At(T,Alpha);
 return FMath::Lerp(Line[I],Line[FMath::Min(I+1,Line.Num()-1)],Alpha);
}
// Wide and falling back while the figure runs. Then close, almost still at the blow, round and out.
void FReplay10::Look(const FPath& Path,double U,double T,FVector& P,FVector& To,float& Angle,float& Roll) const
{
 using namespace Replay10;
 const FVector Heart=AimAt(T);
 double Reach,Lift,Yaw;
 if(Path.Shot==0){
  Reach=FMath::Lerp(640.,400.,Ease(0.,1.,U));
  Lift=Path.Lift+5.*(1.-U);
  Yaw=Path.Yaw+Path.Dir*46.*U;
  To=Heart+FVector(0.,0.,FMath::Lerp(86.,52.,U));
  Angle=float(FMath::Lerp(66.,57.,U));
 }else{
  Reach=FMath::Lerp(FMath::Lerp(350.,256.,Ease(Splice,.05,T)),450.,Ease(.16,1.08,T));
  Lift=Path.Lift+12.*Ease(.18,1.1,T);
  Yaw=Path.Yaw+Path.Dir*165.*(.7*U+.3*Ease(0.,1.,U));
  To=FMath::Lerp(Heart,Along(Crown,T),FMath::Lerp(.48,.2,Ease(.05,.4,T)))+FVector(0.,0.,8.);
  Angle=float(FMath::Lerp(FMath::Lerp(57.,51.,Ease(Splice,.05,T)),61.,Ease(.2,1.08,T)));
 }
 P=Heart+FRotator(Lift,Yaw,0.).Vector()*(Reach*Path.Near);
 Roll=float(-Path.Dir*(Path.Shot?5.5:2.5)*FMath::Sin(UE_PI*U));
}
void FReplay10::Try(AZeroRunner& G,FPath& Path,const FCollisionQueryParams& Skip)
{
 using namespace Replay10;
 const int32 Samples=Path.Shot?12:6;
 const FCollisionObjectQueryParams Mask=Solid();
 const double From=Path.Shot?First:0.,Long=Path.Shot?Total-First:First;
 double Merit=0.,Clear10=0.;
 for(int32 K=0;K<Samples;++K){
  // Even steps of real time, so the slow part counts most.
  const double U=(K+.5)/Samples,T=Times[FMath::Clamp(int32((From+U*Long)*60.),0,Times.Num()-1)];
  FVector P,To;float Angle,Roll;
  Look(Path,U,T,P,To,Angle,Roll);
  P.Z=FMath::Max(P.Z,G.PavingZ(P)+30.);
  const FVector Heart=AimAt(T),Head=Along(Crown,T);
  double Alpha=0.;
  const auto& Shot=Ring[Order[At(T,Alpha)]];
  bool Chest=true,Face=true;
  if(G.GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,Mask,FCollisionShape::MakeSphere(34.f),Skip)){Chest=Face=false;Merit-=1.6;}
  if(Shopfront(G,P))Merit-=.6;
  FHitResult Met;
  if(G.GetWorld()->LineTraceSingleByObjectType(Met,P,Heart,Mask,Skip)&&FVector::Dist(Met.ImpactPoint,Heart)>90.){Chest=Face=false;Merit-=.5;}
  const double Line=FVector::Dist(P,Heart),LineHead=FVector::Dist(P,Head);
  Each(*this,Shot,T,[&](const FTrack& Kind,const FVector& At10,const FQuat& Q){
   const FVector C=At10+Q.RotateVector(Kind.Mid);
   const double Big=Kind.Half.Size();
   if(FMath::PointDistToSegment(C,P,Heart)>Big+90.)return;
   if(Apart(P,C,Q,Kind.Half)<48.){Merit-=.15;return;}
   const double Cross=Meets(P,Heart,C,Q,Kind.Half),Brow=Meets(P,Head,C,Q,Kind.Half);
   if(Cleared(Cross,Line)||Cleared(Brow,Line)){Merit-=.05;return;}
   if(Big<34.)return;
   // A slab that lies on them from this side hides everything there is to see, however close it is.
   if(Covers(Cross,Line,34.))Chest=false;
   // The top of the hair above an edge is not a face.
   if(Covers(Brow,LineHead,14.)||Covers(Meets(P,Head-Chin,C,Q,Kind.Half),LineHead,14.))Face=false;
  });
  for(const auto& Wall:Shot.Walls){
   const double Cross=Screens(G,Wall,P,Heart);
   if(Cross>=0.&&(1.-Cross)*Line>80.){Chest=Face=false;Merit-=.7;}
   // The house that comes down belongs behind the figure in the first second.
   else if(Path.Shot==0){
    const auto& B=G.City[Wall.Section];
    Merit+=.4*(Heart-P).GetSafeNormal2D().Dot((B.P+B.R.RotateVector(FVector(0,500,0))-Heart).GetSafeNormal2D());
   }
  }
  // Rather the face than the back.
  Merit+=.35*Shot.Figure[Victim].Root.GetUnitAxis(EAxis::Y).GetSafeNormal2D().Dot((P-Heart).GetSafeNormal2D());
  Clear10+=.5*Chest+.5*Face;
  // The last thing seen stays in the mind: it may not be the back of a slab.
  Merit+=(Path.Shot&&K>=Samples-2?2.6:1.1)*(double(Chest)+double(Face));
 }
 Path.Seen=float(Clear10/Samples);
 Path.Merit=Merit/Samples-.004*Path.Lift-.12*FMath::Abs(Path.Near-1.);
}
// The blow first. The opening then has to cut well against it.
void FReplay10::Choose()
{
 for(const auto& Path:Paths)if(Path.Shot==1&&Path.Merit>Best[1].Merit)Best[1]=Path;
 const FVector Heart=AimAt(Splice),Run2=Heart-Aim[0];
 FVector P,To;float Angle,Roll;
 Look(Best[1],0.,Splice,P,To,Angle,Roll);
 const FVector Next10=(P-Heart).GetSafeNormal2D();
 const bool Moves=Run2.SizeSquared2D()>FMath::Square(60.);
 for(auto& Path:Paths)if(Path.Shot==0){
  Look(Path,1.,Splice,P,To,Angle,Roll);
  const FVector End=(P-Heart).GetSafeNormal2D();
  const double Turn10=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(End.Dot(Next10),-1.,1.)));
  // A cut of a few degrees looks like a fault. Changing sides turns the runner round.
  if(Turn10<34.)Path.Merit-=.9;
  if(Moves&&FVector::CrossProduct(Run2,End).Z*FVector::CrossProduct(Run2,Next10).Z<0.)Path.Merit-=.35;
  if(Path.Merit>Best[0].Merit)Best[0]=Path;
 }
}
void FReplay10::Prepare(AZeroRunner& G)
{
 using namespace Replay10;
 const double Begin=FPlatformTime::Seconds();
 if(Order.IsEmpty()){
  for(int32 K=0;K<Filled;++K){
   const int32 I=(Next-Filled+K+2*Shots)%Shots;
   const double T=Ring[I].Time-Hit;
   if(T>-Before-.04&&T<Beyond+.04)Order.Add(I);
  }
  if(Order.Num()<20){Done=true;return;}
  S0=FMath::Max(-Before,Ring[Order[0]].Time-Hit);S1=FMath::Min(Beyond,Ring[Order.Last()].Time-Hit);
  First=0.f;
  for(double T=S0;T<S1;T+=Pace(T)/60.){Times.Add(T);if(T<Splice)First+=1.f/60.f;}
  Total=Times.Num()/60.f;
  // The chest and the hip, smoothed over a tenth of a second.
  auto* C=Skin(G,Victim);
  const int32 Skull=C->GetBoneIndex(TEXT("head")),High=C->GetBoneIndex(TEXT("spine_05")),Mid10=C->GetBoneIndex(TEXT("pelvis"));
  TArray<FVector> Raw;
  for(const int32 I:Order){
   const auto& F=Ring[I].Figure[Victim];
   auto Bone=[&](int32 B){return F.Root.TransformPosition(FVector(F.Bones[B].GetLocation()));};
   FVector P=F.Bones.IsValidIndex(High)&&F.Bones.IsValidIndex(Mid10)?(Bone(High)+Bone(Mid10))*.5:F.Root.GetLocation();
   P.Z=FMath::Max(P.Z,G.PavingZ(P)+30.);
   Raw.Add(P);
   Crown.Add(F.Bones.IsValidIndex(Skull)?Bone(Skull)+FVector(0.,0.,6.):P+FVector(0.,0.,40.));
  }
  Aim.SetNum(Raw.Num());
  for(int32 I=0;I<Raw.Num();++I){
   FVector Sum=FVector::ZeroVector;double Weight=0.;
   for(int32 J=0;J<Raw.Num();++J){
    const double Off=(Ring[Order[J]].Time-Ring[Order[I]].Time)/.085;
    if(FMath::Abs(Off)>3.)continue;
    const double W=FMath::Exp(-.5*Off*Off);
    Sum+=Raw[J]*W;Weight+=W;
   }
   Aim[I]=Sum/Weight;
  }
  for(const int32 I:Order)for(const auto& Piece:Ring[I].Pieces)Tracks[Piece.Track].Used=true;
  Stills.RemoveAll([&](const FStill& Still){return Still.From>Hit+S1;});
  for(const auto& Still:Stills)Tracks[Still.Track].Used=true;
  Absorb(G);
  for(int32 I=0;I<20;++I)for(const double Side:{1.,-1.}){
   for(const double Up:{5.,17.}){FPath Path;Path.Yaw=18.*I;Path.Dir=Side;Path.Lift=Up;Paths.Add(Path);}
   for(const double Up:{4.,16.,31.})for(const double Near10:{1.,.84}){FPath Path;Path.Shot=1;Path.Yaw=18.*I;Path.Dir=Side;Path.Lift=Up;Path.Near=Near10;Paths.Add(Path);}
  }
  return;
 }
 Absorb(G);
 Lay(90);
 if(Tried<Paths.Num()){
  FCollisionQueryParams Skip(NAME_None,false);
  Ignore(G,Skip);
  for(const auto& F:G.Masonry)if(auto* A=F.Model.Get())Skip.AddIgnoredActor(A);
  for(const auto& F:G.Runout)if(auto* A=F.Model.Get())Skip.AddIgnoredActor(A);
  for(const auto& C:Batches)if(C.IsValid())Skip.AddIgnoredComponent(C.Get());
  // Slow machines get through it in the same real time.
  while(Tried<Paths.Num()&&(FPlatformTime::Seconds()-Begin)*1000.<FMath::Clamp(double(G.GetWorld()->DeltaRealTimeSeconds)*90.,.9,3.))Try(G,Paths[Tried++],Skip);
  if(Tried==Paths.Num())Choose();
 }
 WorstPlan=FMath::Max(WorstPlan,(FPlatformTime::Seconds()-Begin)*1000.);
 if(Built<Tracks.Num()||Tried<Paths.Num())return;
 Ready=true;
 UE_LOG(LogTemp,Display,TEXT("Replay10 round %d victim %d shots %d from %.2f to %.2f runs %.2f s bones %d pieces %d walls %d hides %d pools %d opening yaw %.0f dir %.0f lift %.0f seen %.2f merit %.2f, blow yaw %.0f dir %.0f lift %.0f near %.2f seen %.2f merit %.2f; tape %.2f ms plan %.2f ms"),
        G.Duel8?G.Duel8->Round:0,Victim,Order.Num(),S0,S1,Total,Ring[Order[0]].Figure[Victim].Bones.Num(),Ring[Order.Last()].Pieces.Num(),Walls.Num(),Hides.Num(),
        Ghost.Pools.Num(),Best[0].Yaw,Best[0].Dir,Best[0].Lift,Best[0].Seen,Best[0].Merit,Best[1].Yaw,Best[1].Dir,Best[1].Lift,Best[1].Near,Best[1].Seen,Best[1].Merit,WorstTape,WorstPlan);
 if(Best[1].Seen<.3f){Done=true;UE_LOG(LogTemp,Display,TEXT("Replay10 has no open view and is left out"));}
}

// ---------------------------------------------------------------- the cut itself
void FReplay10::Start(AZeroRunner& G)
{
 if(!Ready||Playing||Done)return;
 Playing=true;Struck=Second=false;LitShot=INDEX_NONE;S=S0;Run=0.f;HideNext=0;PairAt=INDEX_NONE;
 const double Zero=Hit+S0;
 TSet<const AActor*> Ours;
 for(const auto& Wall:Walls)if(auto* A=Wall.Frame.Get()){A->SetActorHiddenInGame(false);Ours.Add(A);}
 // The wall is whole again at the start of the tape.
 for(const auto& Item10:Hides)if(auto* C=Item10.Batch.Get();C&&Ours.Contains(C->GetOwner())&&Item10.Time>Zero){
  if(Item10.Item==INDEX_NONE)C->SetVisibility(true);
  else{C->UpdateInstanceTransform(Item10.Item,Item10.Rest,false,false,true);if(!C->IsVisible())C->SetVisibility(true);}
 }
 while(HideNext<Hides.Num()&&Hides[HideNext].Time<=Zero)++HideNext;
 G.Cue42("Focus_In","focus",{},.9f,4);
 Tick(G,0.f);
}
void FReplay10::Draw(AZeroRunner& G)
{
 using namespace Replay10;
 double Alpha=0.;
 const int32 I=At(S,Alpha);
 const auto& A=Ring[Order[I]];
 const auto& B=Ring[Order[FMath::Min(I+1,Order.Num()-1)]];
 for(int32 Who=0;Who<2;++Who){
  const auto& X=A.Figure[Who];const auto& Y=B.Figure[Who];
  if(X.Bones.Num()!=Y.Bones.Num())continue;
  auto Mix10=[Alpha](const FTransform& M,const FTransform& N){
   FTransform R;R.Blend(M,N,Alpha);return R;
  };
  ShownRoot[Who]=Mix10(X.Root,Y.Root);
  Shown[Who].SetNumUninitialized(X.Bones.Num(),EAllowShrinking::No);
  for(int32 K=0;K<X.Bones.Num();++K)Shown[Who][K]=Mix10(FTransform(X.Bones[K]),FTransform(Y.Bones[K]));
 }
 for(int32 K=0;K<UE_ARRAY_COUNT(Slots);++K)if(auto* Thing=Item(G,Victim,K)){
  const bool Off=S>=0.||!(A.Figure[Victim].Items&(1u<<K));
  if(Thing->IsHidden()!=Off)Thing->SetActorHiddenInGame(Off);
 }
 // Rubble.
 if(PairAt!=I){
  PairAt=I;Pair.Reset();
  for(int32 K=0;K<B.Pieces.Num();++K)Pair.Add(B.Pieces[K].Track,K);
 }
 for(auto& T:Tracks)T.Drawn=false;
 const double Line=FVector::Dist(Lens,Focus);
 const FVector Brow10=Along(Crown,S);
 bool NoChest=false,NoFace=false;
 auto Count10=[&](const FTrack& T,const FVector& P,const FQuat& Q){
  if(T.Half.Size()<34.||NoChest&&NoFace)return;
  const FVector Centre=P+Q.RotateVector(T.Mid);
  if(FMath::PointDistToSegment(Centre,Lens,Focus)>T.Half.Size()+90.)return;
  const double Far=FVector::Dist(Lens,Brow10);
  NoChest|=Covers(Meets(Lens,Focus,Centre,Q,T.Half),Line,34.);
  NoFace|=Covers(Meets(Lens,Brow10,Centre,Q,T.Half),Far,14.)||Covers(Meets(Lens,Brow10-Chin,Centre,Q,T.Half),Far,14.);
 };
 // A slab that would fill the lens is left out of this shot.
 auto Veils10=[&](const FTrack& T,const FVector& P,const FQuat& Q){
  const FVector Centre=P+Q.RotateVector(T.Mid);
  const double Big=T.Half.Size();
  if(Run<=0.f||Big<22.)return false;
  // Neither the body nor the face may be covered from afar. What comes down on the figure stays.
  for(const FVector& Mark10:{Focus,Brow10}){
   if(FMath::PointDistToSegment(Centre,Lens,Mark10)>Big+50.)continue;
   if(Apart(Lens,Centre,Q,T.Half)<48.)return true;
   if(Cleared(Meets(Lens,Mark10,Centre,Q,T.Half),Line))return true;
  }
  return false;
 };
 for(const auto& Still:Stills){
  auto& T=Tracks[Still.Track];
  if(!T.Used||T.Out||Still.From>Hit+S||Still.To<=Hit+S)continue;
  if(Veils10(T,Still.P,Still.Q)){T.Out=true;continue;}
  T.Drawn=true;
  Count10(T,Still.P,Still.Q);
  if(T.Placed)continue;
  T.Placed=true;
  const FTransform Own(Still.Q,Still.P);
  for(const auto& Part:T.Parts)if(auto* C=Ghost.Pools[Part.Pool].Comp.Get())C->UpdateInstanceTransform(Part.Slot,Part.Rel*Own,true,false,true);
 }
 for(const auto& Piece:A.Pieces){
  auto& T=Tracks[Piece.Track];
  if(!T.Used||T.Out)continue;
  FVector P(Piece.P);FQuat Q(Piece.Q);
  if(const int32* K=Pair.Find(Piece.Track)){
   P=FMath::Lerp(P,FVector(B.Pieces[*K].P),Alpha);Q=FQuat::Slerp(Q,FQuat(B.Pieces[*K].Q),Alpha);
  }
  if(Veils10(T,P,Q)){T.Out=true;continue;}
  if(T.Drawn)continue;
  T.Drawn=true;T.Placed=false;
  Count10(T,P,Q);
  const FTransform Own(Q,P);
  for(const auto& Part:T.Parts)if(auto* C=Ghost.Pools[Part.Pool].Comp.Get())C->UpdateInstanceTransform(Part.Slot,Part.Rel*Own,true,false,true);
 }
 for(auto& T:Tracks)if(T.Used&&!T.Drawn){T.Placed=false;for(const auto& Part:T.Parts)if(auto* C=Ghost.Pools[Part.Pool].Comp.Get()){
  FTransform Was;
  if(C->GetInstanceTransform(Part.Slot,Was,true)&&Was.GetScale3D().X>.001)C->UpdateInstanceTransform(Part.Slot,Away,true,false,true);
 }}
 Behind=NoChest&&NoFace;
#if UE_BUILD_DEVELOPMENT
 // -ZeroVeil12 names everything that stands between the lens and the figure, whether the replay knows it or not.
 static const bool Veil12=FParse::Param(FCommandLine::Get(),TEXT("ZeroVeil12"));
 if(Veil12){
  int32 Told12=0;
  auto Tell12=[&](const UPrimitiveComponent* C12,const UStaticMesh* M12,const FTransform& T12,int32 Item12){
   const FBox Box12=M12->GetBoundingBox();
   const FVector Half12=Box12.GetExtent()*T12.GetScale3D().GetAbs();
   if(Half12.Size()<40.||Told12>=9)return;
   const double Cross12=Meets(Lens,Focus,T12.TransformPosition(Box12.GetCenter()),T12.GetRotation(),Half12);
   if(Cross12<0.||(1.-Cross12)*Line<=34.)return;
   ++Told12;
   UE_LOG(LogTemp,Display,TEXT("Veil12 %.2f shot %d: %s of %s, %s #%d, met at %.0f of %.0f cm, half %.0f %.0f %.0f"),S,int(Second),*C12->GetName(),*GetNameSafe(C12->GetOwner()),
          *M12->GetName(),Item12,Cross12*Line,Line,Half12.X,Half12.Y,Half12.Z);
  };
  for(TObjectIterator<UStaticMeshComponent> It;It;++It){
   if(It->GetWorld()!=G.GetWorld()||!It->IsRegistered()||!It->IsVisible()||It->bHiddenInGame||!It->GetStaticMesh()||It->GetOwner()&&It->GetOwner()->IsHidden())continue;
   if(const auto* Many12=Cast<UInstancedStaticMeshComponent>(*It)){
    FTransform T12;
    for(int32 K=0;K<Many12->GetInstanceCount();++K)if(Many12->GetInstanceTransform(K,T12,true)&&T12.GetScale3D().X>.001)Tell12(Many12,Many12->GetStaticMesh(),T12,K);
   }else Tell12(*It,It->GetStaticMesh(),It->GetComponentTransform(),INDEX_NONE);
  }
 }
#endif
 // The leaning wall.
 for(const auto& Wall:Walls)for(const auto& Pose10:A.Walls)if(Pose10.Section==Wall.Section){
  const auto* Then=B.Walls.FindByPredicate([&](const FWallPose& W){return W.Section==Wall.Section;});
  for(int32 K=0;K<2;++K)if(auto* C=Wall.Root[K].Get()){
   FTransform T=Pose10.Move[K];
   if(Then)T.Blend(Pose10.Move[K],Then->Move[K],Alpha);
   C->SetWorldTransform(T);
  }
  // Seen from inside, a facade is a black board. It leaves this shot.
  if(auto* Frame10=Wall.Frame.Get();Frame10&&!Frame10->IsHidden()&&Run>0.f)
   if(const double Cross=Screens(G,Pose10,Lens,Focus);Cross>=0.&&(1.-Cross)*Line>80.)Frame10->SetActorHiddenInGame(true);
 }
 for(;HideNext<Hides.Num()&&Hides[HideNext].Time<=Hit+S;++HideNext){
  const auto& Item10=Hides[HideNext];
  auto* C=Item10.Batch.Get();
  if(!C||!Walls.ContainsByPredicate([&](const FWall& W){return W.Frame.Get()==C->GetOwner();}))continue;
  if(Item10.Item==INDEX_NONE)C->SetVisibility(false);
  else C->UpdateInstanceTransform(Item10.Item,Away,false,false,true);
 }
}
void FReplay10::Tick(AZeroRunner& G,float Real)
{
 using namespace Replay10;
 if(Victim!=INDEX_NONE&&Sealed&&!Ready&&!Done){Prepare(G);return;}
 if(!Playing)return;
 const double Begin=FPlatformTime::Seconds();
 Run+=Real;S+=Pace(S)*Real;
 if(S>=S1){Stop(G);return;}
 if(!Second&&S>=Splice){
  // The cut. Whatever was taken out of the way of the first lens is back.
  Second=true;
  for(auto& T:Tracks)T.Out=false;
  for(const auto& Wall:Walls)if(auto* A=Wall.Frame.Get())A->SetActorHiddenInGame(false);
  if(G.PC&&G.PC->PlayerCameraManager)G.PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 }
 // The street of today steps aside. Its rubble goes on settling unseen.
 auto Blank=[&](AActor* A){
  if(A&&!A->IsHidden()&&FVector::DistSquared2D(A->GetActorLocation(),Blow)<FMath::Square(Near+900.)){A->SetActorHiddenInGame(true);Blanked.Add(A);}
 };
 for(const auto& F:G.Masonry)Blank(F.Model.Get());
 for(const auto& F:G.Runout)Blank(F.Model.Get());
 if(G.Topples10)if(auto* A=G.Topples10->Scatter.Home.Get();A&&!A->IsHidden()){A->SetActorHiddenInGame(true);Blanked.Add(A);}
 Absorb(G);Lay(MAX_int32);
 for(const auto& C:Batches)if(C.IsValid()&&!C->bHiddenInGame)C->SetHiddenInGame(true);
 float Roll=0.f;
 FVector To;
 Look(Best[Second?1:0],FMath::Clamp(Second?(Run-First)/FMath::Max(.1,double(Total-First)):Run/FMath::Max(.1,double(First)),0.,1.),S,Lens,To,Fov,Roll);
 Focus=AimAt(S);
 Lens.Z=FMath::Max(Lens.Z,G.PavingZ(Lens)+30.);
 FCollisionQueryParams Skip(NAME_None,false);
 Ignore(G,Skip);
 for(const auto& A:Blanked)if(A.IsValid())Skip.AddIgnoredActor(A.Get());
 for(const auto& C:Batches)if(C.IsValid())Skip.AddIgnoredComponent(C.Get());
 FHitResult Wall;
 if(G.GetWorld()->SweepSingleByObjectType(Wall,Focus+FVector(0,0,30),Lens,FQuat::Identity,Solid(),FCollisionShape::MakeSphere(10.f),Skip)&&!Wall.bStartPenetrating&&Wall.Distance>130.)
  Lens=Wall.Location;
 Turn=(To-Lens).Rotation();
 Turn.Roll=Roll;
 const double Jolt=S>=0.?1.3*FMath::Exp(-14.*S):0.;
 Turn+=FRotator(Jolt*FMath::Sin(Run*67.),.7*Jolt*FMath::Cos(Run*53.),.8*Jolt*FMath::Sin(Run*41.));
 Draw(G);
 if(Behind)Masked[Second?1:0]+=Real;
 if(!Struck&&S>=-.012){
  Struck=true;
  G.Cue42("Concrete_Hit","body_contact",Blow,.9f);
  G.Cue42("Hard_Land","body_contact",Blow,.8f);
  G.Cue42("Knockout","knockout",{},.6f,4);
  if(G.Layers5.Ready()&&!(G.Duel8&&G.Duel8->Felled!=INDEX_NONE))G.Layers5.Fracture(G,Blow,.8f,"Concrete_Hit");
 }
 WorstPlay=FMath::Max(WorstPlay,(FPlatformTime::Seconds()-Begin)*1000.);
}
void FReplay10::Stop(AZeroRunner& G)
{
 if(!Playing)return;
 Playing=false;Done=true;
 for(const auto& A:Blanked)if(A.IsValid())A->SetActorHiddenInGame(false);
 Blanked.Reset();
 for(const auto& C:Batches)if(C.IsValid())C->SetHiddenInGame(false);
 Batches.Reset();
 for(const auto& Wall:Walls)if(auto* A=Wall.Frame.Get())A->SetActorHiddenInGame(true);
 for(const auto& Pool:Ghost.Pools)if(auto* C=Pool.Comp.Get())C->ClearInstances();
 for(auto& T:Tracks)for(auto& Part:T.Parts)Part.Slot=INDEX_NONE;
 for(int32 K=0;K<UE_ARRAY_COUNT(Replay10::Slots);++K)if(auto* Thing=Item(G,Victim,K))Thing->SetActorHiddenInGame(true);
 G.Cue42("Focus_Out","focus",{},.8f,4);
 UE_LOG(LogTemp,Display,TEXT("Replay10 shown %.2f of %.2f s, worst step %.2f ms, hidden %.2f and %.2f s"),Run,Total,WorstPlay,Masked[0],Masked[1]);
}
void FReplay10::Clear(AZeroRunner& G)
{
 if(Playing)Stop(G);
 for(const auto& Wall:Walls)if(auto* A=Wall.Frame.Get())A->Destroy();
 for(const auto& Pool:Ghost.Pools)if(auto* C=Pool.Comp.Get())if(C->GetInstanceCount())C->ClearInstances();
 for(const auto& C:Batches)if(C.IsValid())C->SetHiddenInGame(false);
 Batches.Reset();Stamps.Reset();Stills.Reset();Loose.Reset();StampNext=0;
 Walls.Reset();Hides.Reset();Tracks.Reset();Known.Reset();Order.Reset();Aim.Reset();Crown.Reset();Times.Reset();Paths.Reset();Blanked.Reset();Pair.Reset();
 Next=Filled=Tried=Built=HideNext=0;Now=0.;Last=-1.;
 Victim=INDEX_NONE;Sealed=Ready=Playing=Done=Struck=Second=false;First=0.f;LitShot=INDEX_NONE;
 Best[0]=Best[1]=FPath();WorstTape=WorstPlay=WorstPlan=0.;Masked[0]=Masked[1]=0.f;Behind=false;
}
// The rubble of the tape has no body, so the lamps of the live burial would stand in the wrong places.
void FReplay10::Light(AZeroRunner& G,float Real)
{
 using namespace Replay10;
 auto* Fill10=G.Lamps8[0].Get();auto* Rim=G.Lamps8[1].Get();auto* Key=G.Lamps8[2].Get();
 if(!Fill10||!Rim||!Key||!Order.Num())return;
 const FVector Way=(Focus-Lens).GetSafeNormal2D(),Off=FVector::CrossProduct(FVector::UpVector,Way);
 const FVector Spots[]={Focus-Way*170.+Off*230.+FVector(0,0,250),Focus-Way*170.-Off*230.+FVector(0,0,250),Focus-Way*40.+Off*280.+FVector(0,0,210),
  Focus-Way*40.-Off*280.+FVector(0,0,210),Focus-Way*110.+FVector(0,0,330),Lens+Off*46.+FVector(0,0,52)};
 double Alpha=0.;
 const auto& Shot=Ring[Order[At(S,Alpha)]];
 const FVector Mark10=FMath::Lerp(Focus,Along(Crown,S),.6);
 auto Clear=[&](int32 I){
  const double Line=FVector::Dist(Spots[I],Mark10);
  bool Free=true;
  Each(*this,Shot,S,[&](const FTrack& T,const FVector& At10,const FQuat& Q){
   if(!Free||T.Out||T.Half.Size()<34.)return;
   const FVector C=At10+Q.RotateVector(T.Mid);
   if(FMath::PointDistToSegment(C,Spots[I],Mark10)>T.Half.Size())return;
   if(const double Cross=Meets(Spots[I],Mark10,C,Q,T.Half);Cross>=0.&&(1.-Cross)*Line>35.)Free=false;
  });
  if(!Free)return false;
  for(const auto& Wall:Shot.Walls)if(const double Cross=Screens(G,Wall,Spots[I],Mark10);Cross>=0.&&(1.-Cross)*Line>45.)return false;
  return true;
 };
 const bool Cut=LitShot!=int32(Second);
 if(Cut||!Clear(LitSpot)){
  LitSpot=UE_ARRAY_COUNT(Spots)-1;
  for(int32 I=0;I<UE_ARRAY_COUNT(Spots);++I)if(Clear(I)){LitSpot=I;break;}
  LitShot=Second;
 }
 const FVector P=Cut?Spots[LitSpot]:FMath::VInterpTo(Key->GetComponentLocation(),Spots[LitSpot],Real,8.f);
 const float Want=58.f*float(FMath::Square(FMath::Clamp(FVector::Dist(P,Mark10),150.,900.)/470.));
 Key->SetLightColor(Victim==1?FLinearColor(1.f,.90f,.80f):FLinearColor(.80f,.91f,1.f));
 Key->SetWorldLocation(P);
 Key->SetIntensity(Cut?Want:FMath::FInterpTo(Key->Intensity,Want,Real,8.f));
 // Falls on the fighters alone and throws no shadow: whatever lies around them, the face reads.
 Rim->SetWorldLocation(Mark10-Way*150.+Off*(LitSpot%2?-80.:80.)+FVector(0,0,70));
 Rim->SetIntensity(12.f);
 Fill10->SetWorldLocation(Lens-Way*90.+FVector(0,0,170));
 Fill10->SetIntensity(FMath::FInterpTo(Fill10->Intensity,1.9f,Real,Cut?1000.f:10.f));
 if(auto* Low=G.Lamps8[3].Get()){
  const FVector At10=Focus+Way*70.;
  Low->SetWorldLocation(FVector(At10.X,At10.Y,G.PavingZ(At10)-45.)); // Under the asphalt, which faces away from it.
  Low->SetIntensity(1.35f);
 }
}
// Runs inside the body's own update, after physics. The next live frame simply writes over it.
void FReplay10::Publish(AZeroRunner& G,int32 Who)
{
 if(!Playing)return;
 auto* C=Skin(G,Who);
 if(!C)return;
 auto& Pose=const_cast<TArray<FTransform>&>(C->GetComponentSpaceTransforms());
 if(Pose.Num()!=Shown[Who].Num())return;
 const FTransform Shift=ShownRoot[Who].GetRelativeTransform(C->GetComponentTransform());
 for(int32 I=0;I<Pose.Num();++I)Pose[I]=Shown[Who][I]*Shift;
}
