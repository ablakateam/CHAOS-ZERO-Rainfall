#include "NovaFace.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace
{
const FName Poses43[]={TEXT("B1_blink25"),TEXT("B1_blink50"),TEXT("B1_blink75"),TEXT("B1_blink"),
                       TEXT("B1_lookLeft"),TEXT("B1_lookRight"),TEXT("B1_lookUp"),TEXT("B1_lookDown")};
const FName DetailShapes5[]={TEXT("B1_browL"),TEXT("B1_browR"),TEXT("B1_smile"),TEXT("B1_lipSet")};
}

bool FNovaFace::Supports(const USkeletalMesh* Mesh)
{
 if(!Mesh)return false;
 for(const auto& Name:Poses43)if(!Mesh->FindMorphTarget(Name))return false;
 return true;
}

void FNovaFace::Reset(USkeletalMeshComponent* Body,int32 Seed)
{
 Enabled=Body&&Supports(Body->GetSkeletalMeshAsset());
 Detail5=Enabled;
 if(Detail5)for(const auto& Name:DetailShapes5)
  if(!Body->GetSkeletalMeshAsset()->FindMorphTarget(Name))Detail5=false;
 Random.Initialize(Seed);
 Age=NextShift=0;
 NextBlink=2.f;
 Offset=Gaze=FVector2D::ZeroVector;
 Clear(Body);
}

void FNovaFace::Clear(USkeletalMeshComponent* Body)
{
 if(Enabled&&Body)for(const auto& Name:Poses43)Body->SetMorphTarget(Name,0.f);
 if(Detail5&&Body)for(const auto& Name:DetailShapes5)Body->SetMorphTarget(Name,0.f);
}

float FNovaFace::Update(USkeletalMeshComponent* Body,float Dt,FVector2D Target,bool Portrait)
{
 Age+=Dt;
 const float T=Age-NextBlink;
 const float Blink=T<.075f?FMath::SmoothStep(0.f,.075f,T):1.f-FMath::SmoothStep(.12f,.263f,T);
 if(T>.263f)NextBlink=Age+Random.FRandRange(2.04f,5.55f);
 if(!Enabled||!Body)return Blink;
 if(Age>=NextShift){
  Offset={Random.FRandRange(-.09f,.09f),Random.FRandRange(-.046f,.046f)};
  NextShift=Age+Random.FRandRange(.46f,1.55f);
 }
 // Lead the slower neck spring. Stay in the sampled eye range even during
 // menu navigation and fade eyelid follow out as the lids meet.
 Gaze+=((Target+Offset).GetClampedToMaxSize(1.)-Gaze)*(1.-FMath::Exp(-39.*Dt));
 for(int32 I=0;I<4;++I)
  Body->SetMorphTarget(Poses43[I],FMath::Max(0.f,1.f-FMath::Abs(Blink*4.f-(I+1))));
 const float Open=1.f-Blink;
 const float Eye[]={-float(Gaze.X),float(Gaze.X),float(Gaze.Y),-float(Gaze.Y)};
 for(int32 I=0;I<4;++I)Body->SetMorphTarget(Poses43[I+4],Open*FMath::Max(0.f,Eye[I]));
 if(Detail5){
  // Asymmetrical lift leads the small corner pull. Keep closed lips and
  // suppress the smile during play. No extra draws from the gaze RNG.
  const float Cycle=FMath::Fmod(Age,8.67f);
  auto Pulse=[Cycle](float Lead,float Apex,float End){
   return FMath::SmoothStep(Lead,Apex,Cycle)*(1.f-FMath::SmoothStep(Apex,End,Cycle));
  };
  const float Shift=FMath::Clamp(float(Gaze.X),-1.f,1.f);
  const float Up=FMath::Max(float(Gaze.Y),0.f);
  const float Lift=Portrait?.43f*Pulse(.35f,1.12f,2.31f)+.31f*Pulse(4.01f,4.33f,5.21f):0.f;
  const float Smile=Portrait?.57f*Pulse(.84f,1.68f,2.74f)+.37f*Pulse(5.46f,6.37f,7.71f):0.f;
  const float Set=Portrait?.36f*Pulse(2.67f,3.23f,4.21f)+.22f*Pulse(4.71f,5.23f,5.74f):0.f;
  Body->SetMorphTarget(DetailShapes5[0],(.97f*Lift+.26f*Up+.19f*FMath::Max(-Shift,0.f))*(1.f-.29f*Blink));
  Body->SetMorphTarget(DetailShapes5[1],(.71f*Lift+.23f*Up+.21f*FMath::Max(Shift,0.f))*(1.f-.27f*Blink));
  Body->SetMorphTarget(DetailShapes5[2],Smile);
  Body->SetMorphTarget(DetailShapes5[3],Set);
 }
 return Blink;
}
