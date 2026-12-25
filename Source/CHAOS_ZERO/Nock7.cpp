#include "Zero.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace Nock7
{
// Fit01 glove LOD0 vertex 82133, expressed in the seven influencing
// joint frames. GripNock7.py reconstructs this from the cold skin buffers.
struct FInfluence { FName Bone; double Weight; FVector Local; };
static const FInfluence Pad[]={
 {TEXT("hand_r"),129.,{.463566484,2.011273617,2.715292197}},
 {TEXT("thumb_01_r"),26.,{1.478902794,-1.218635710,1.781774010}},
 {TEXT("thumb_01_side_out_r"),4.,{2.236784058,.179784337,-.460677842}},
 {TEXT("wrist_inner_r"),43.,{-.288970387,2.309641092,.211123242}},
 {TEXT("wrist_outer_r"),22.,{.310087660,-2.202730413,3.440228704}},
 {TEXT("lowerarm_twist_02_r"),4.,{-16.768699837,-2.715185244,2.011313159}},
 {TEXT("lowerarm_twist_01_r"),27.,{-8.023964119,-2.715242334,2.011301099}}
};
static const FVector Cap(-43.50,1.2619,-.0087);
static const FVector Knot=Cap-FVector(1.07,0.,0.);
static const FVector Plane=FVector(.305,0.,1.).GetSafeNormal();

FVector Support(const USkeletalMeshComponent& Body,const FTransform& Shaft)
{
 FVector Skin=FVector::ZeroVector;
 for(const auto& V:Pad){
  Skin+=Body.GetBoneTransform(Body.GetBoneIndex(V.Bone)).TransformPosition(V.Local)*(V.Weight/255.);
 }
 // Tangent to the moving glove at the loaded side of the release loop.
 // The forearm twists independently of the fixed arrow mount.
 const FVector P=Shaft.InverseTransformPositionNoScale(Skin)-Knot;
 const double Across=P.X*Plane.Z-P.Z*Plane.X;
 const double Along=P|Plane;
 const double Radius=FMath::Sqrt(FMath::Max(0.,.229*.229-Across*Across));
 const double Reach=FMath::Max(.25,FMath::Sqrt(Along*Along+P.Y*P.Y));
 const double Angle=FMath::Clamp(FMath::Atan2(P.Y,Along)-FMath::Asin(Radius/Reach),.35,.86);
 return Knot+6.77*(Plane*FMath::Cos(Angle)+FVector(0.,FMath::Sin(Angle),0.));
}

void Line(UStaticMeshComponent& Mesh,const FVector& Scale,const FVector& From,const FVector& To,double Radius)
{
 const FVector Axis=To-From;
 const FQuat Rotation=FRotationMatrix::MakeFromZ(Axis).ToQuat();
 Mesh.SetRelativeTransform(FTransform(Rotation,((From+To)*.5)/Scale,
   FVector(Radius*.02,Radius*.02,Axis.Size()*.01)/Scale));
}
}

bool AZeroRunner::BindNock7()
{
 auto* Shaft=Wear.IsValidIndex(17)?Wear[17].Get():nullptr;
 if(!Shaft||!Shaft->GetRootComponent()||!NovaBody6)return false;
 for(const auto& V:Nock7::Pad)if(NovaBody6->GetBoneIndex(V.Bone)==INDEX_NONE)return false;
 // The held prop hides on release. Its children never get attached to
 // a projectile, including when the bow is stowed before the next draw.
 // Only the held Comet carries the loop. With a wide first-person
 // lens its short sections can fall beyond the world-view frustum even
 // while their rendered pixels are inside the viewport. Use a common
 // bound covering the whole assembly, including the moving glove hook.
 // Half extents in cm are 43.5,4.5,4.5. Max transverse reach is 6.59 cm
 // including the cord radius at the full analytic .86 radian limit.
 auto* Held=Cast<UStaticMeshComponent>(Shaft->GetRootComponent());
 if(!Held)return false;
 Held->SetBoundsScale(FMath::Max(1.5f,Held->BoundsScale));
 for(int32 I=0;I<3;++I){
  if(auto* Existing=NockLines7[I].Get()){
   if(Existing->GetOwner()==Shaft)continue;
   Existing->DestroyComponent();
  }
  auto* Line=NewObject<UStaticMeshComponent>(Shaft);
  Line->SetMobility(EComponentMobility::Movable);
  Line->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Line->SetGenerateOverlapEvents(false);
  Line->SetCanEverAffectNavigation(false);
  Line->SetCastShadow(false);
  Paint(Line,"Cylinder",I==2?"Carry43_Slate":"Carry43_Gold");
  Line->SetupAttachment(Held);
  Line->bUseAttachParentBound=true;
  Line->SetRelativeScale3D(FVector(.001));
  Line->RegisterComponent();
  NockLines7[I]=Line;
 }
 return true;
}

void AZeroRunner::DrawNock7(const FTransform& Shaft,FVector& Lower,FVector& Upper)
{
 using namespace Nock7;
 if(!NovaBody6||!NockLines7[0].IsValid()||!NockLines7[1].IsValid()||!NockLines7[2].IsValid())return;
 const FVector Scale=Shaft.GetScale3D();
 if(Scale.GetMin()<=KINDA_SMALL_NUMBER)return;
 const FVector Hook=Support(*NovaBody6,Shaft);
 Line(*NockLines7[0].Get(),Scale,Cap,Knot,.19);
 Line(*NockLines7[1].Get(),Scale,Knot,Hook,.19);
 Line(*NockLines7[2].Get(),Scale,FMath::Lerp(Knot,Cap,.70),Hook,.12);
 Lower=Shaft.TransformPositionNoScale(Knot);
 Upper=Shaft.TransformPositionNoScale(Hook);
}
