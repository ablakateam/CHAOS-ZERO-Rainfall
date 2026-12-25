// WO7-7. Choose one of the four local GAS recoveries using the actual
// settled physics pose. No component-space joint overrides. Matching is once
// per fall and only the non-simulating character capsules are re-anchored.
namespace NovaRise7
{
struct FEntry
{
 int32 Slot;
 float First,Last;
 FVector Points[8];
};
// Bootstrap an editor before the local GAS assets have been probed. A
// packaged build must always compile the matching registration table.
#if WITH_EDITOR && !__has_include("RiseEntries7.inl")
static const TArray<FEntry> Entries;
#else
#include "RiseEntries7.inl"
#endif

bool Select(AZeroRunner& G,FFinale5& Stage)
{
 if(!G.Source5||!G.NovaBody6||G.NovaBody6!=G.NativeBody)return false;
 auto& Body=*G.NovaBody6;
 const FName Joints[]={TEXT("pelvis"),TEXT("spine_04"),TEXT("head"),TEXT("upperarm_l"),
                      TEXT("upperarm_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l")};
 constexpr int Count=UE_ARRAY_COUNT(Joints);
 const double Weight[Count]={0.,1.4,1.5,1.,1.,.57,.57,.2};
 FVector World[Count];
 for(int Index=0;Index<Count;++Index)World[Index]=Body.GetBoneLocation(Joints[Index]);
 const auto MeshFacing=Body.GetRelativeRotation();
 const auto Primary=G.GetCapsuleComponent();
 const auto Moving=G.Source5->GetCapsuleComponent();
 const double H=Primary->GetScaledCapsuleHalfHeight();
 const double SourceH=Moving->GetScaledCapsuleHalfHeight();
 FCollisionQueryParams Skip(NAME_None,false,&G);
 Skip.AddIgnoredActor(G.Source5.Get());
 const auto Capsule=FCollisionShape::MakeCapsule(FMath::Max(Primary->GetScaledCapsuleRadius(),Moving->GetScaledCapsuleRadius()),
    FMath::Max(H,SourceH)-1.f);
 // R13. The place to stand must be on the same side of a wall as the body that lies there, and whoever has fallen
 // against a wall may crawl further away from it than the 72 cm that were enough in the open.
 const bool Old13=FEdge13::Old();
 const FVector Lie13(FMath::Clamp(World[0].X,-FEdge13::X+3.,FEdge13::X-3.),FMath::Clamp(World[0].Y,-FEdge13::Y+3.,FEdge13::Y-3.),G.PavingZ(World[0])+FMath::Max(H,SourceH));
 auto Walled13=[&](const FVector& To){
  FHitResult Between;
  return !Old13&&(FEdge13::Beyond(To)>-20.||
   (G.GetWorld()->LineTraceSingleByChannel(Between,Lie13,To,ECC_Pawn,Skip)&&!Between.bStartPenetrating));
 };
 double Best=DBL_MAX;
 const FEntry* Chosen=nullptr;
 FVector Center=FVector::ZeroVector,Origin7=FVector::ZeroVector;
 FRotator Turn=FRotator::ZeroRotator;
 for(const auto& Sample:Entries){
  double Cos=0.,Sin=0.;
  for(int Index=1;Index<Count;++Index){
   const auto A=Sample.Points[Index]-Sample.Points[0];
   const auto B=World[Index]-World[0];
   Cos+=Weight[Index]*(A.X*B.X+A.Y*B.Y);
   Sin+=Weight[Index]*(A.X*B.Y-A.Y*B.X);
  }
  const FRotator Mesh(0.,FMath::RadiansToDegrees(FMath::Atan2(Sin,Cos)),0.);
  const auto Heading=(Mesh-MeshFacing).GetNormalized();
  const FVector XY=World[0]-Mesh.RotateVector(Sample.Points[0]);
  const double Paving=G.PavingZ(XY);
  const FVector At(XY.X,XY.Y,Paving);
  if(FMath::Abs(Paving-G.PavingZ(World[0]))>16.||FVector::DistSquared2D(At,World[0])>FMath::Square(190.))continue;
  double Score=0.;
  for(int Index=1;Index<Count;++Index){
   const auto Position=At+Mesh.RotateVector(Sample.Points[Index]);
   Score+=Weight[Index]*FVector::DistSquared(Position,World[Index]);
  }
  if(Score>=Best)continue;
  // A light panel may occupy the old standing capsule or lie across the
  // hips. Prefer a clear stance at the root. If necessary, scoot to the
  // closest unobstructed stance as the upper body rolls onto its side.
  for(int32 Test7=0;Test7<=(Old13?36:84);++Test7){
   const int32 Ring7=(Test7+11)/12;
   const FVector Slide7=FRotator(0.,30.*Test7,0.).Vector()*(24.*Ring7);
   const double Cost7=Score+Slide7.SizeSquared()*1.5;
   if(Cost7>=Best)break;
   FVector Landing7=At+Slide7;
   Landing7.Z=G.PavingZ(Landing7)+1.;
   if(FMath::Abs(Landing7.Z-Paving)>10.)continue;
   const FVector Center7=Landing7+FVector::UpVector*FMath::Max(H,SourceH);
   if(G.GetWorld()->OverlapBlockingTestByChannel(Center7,FQuat::Identity,ECC_Pawn,Capsule,Skip))continue;
   if(Walled13(Center7))continue;
   if(Ring7){
    FHitResult Wall7;
    const FVector Level7(0.,0.,FMath::Max(H,SourceH));
    if(G.GetWorld()->SweepSingleByChannel(Wall7,At+Level7,Center7,FQuat::Identity,ECC_Pawn,
       FCollisionShape::MakeSphere(20.f),Skip)&&(Old13||!Wall7.bStartPenetrating))continue;
   }
   Best=Cost7;
   Origin7=At+FVector::UpVector;
   Center=Landing7;
   Turn=FRotator(0.,Heading.Yaw,0.);
   Chosen=&Sample;
   break;
  }
 }
 if(!Chosen)return false;
 // During the transition the simulated skeleton stays in world space.
 // Never teleport a physics body. CMC resumes only after the clip ends.
 Stage.RiseStart7=Origin7;
 Stage.RiseEnd7=Center;
 G.Source5->SetActorLocationAndRotation(Origin7+FVector::UpVector*SourceH,Turn,false,nullptr,ETeleportType::None);
 G.SetActorLocationAndRotation(Origin7+FVector::UpVector*H,Turn,false,nullptr,ETeleportType::None);
 Stage.RiseSlot7=Chosen->Slot;
 Stage.RiseBegin7=Stage.RiseTime7=Chosen->First;
 Stage.RiseLength7=Chosen->Last-Chosen->First;
 UE_LOG(LogTemp,Display,TEXT("WO7 rise slot %d time %.4f to %.4f score %.3f facing %.2f"),
        Stage.RiseSlot7,double(Chosen->First),double(Chosen->Last),Best,Turn.Yaw);
 return true;
}
}
