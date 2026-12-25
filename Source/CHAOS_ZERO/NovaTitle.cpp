#include "NovaTitle.h"
#include "NovaPlay.h"
#include "Zero.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "NovaStrands5.h"
#include "BoneControllers/AnimNode_LookAt.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NovaTread.h"

namespace
{
UAnimSequence* TitleClip(const FString& Name)
{
 return LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Zero/Motion/Title/")+Name+TEXT(".")+Name));
}

template<size_t N>
FVector SoleContact(USkeletalMeshComponent* Body,FName Name,const double (&Points)[N][3],FTransform& Skin)
{
 const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
 const int32 Index=Ref.FindBoneIndex(Name);
 Skin=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).Inverse()*Body->GetBoneTransform(Index);
 FVector Low(0,0,DBL_MAX);
 for(const auto& P:Points){
  const auto Sample=Skin.TransformPosition({P[0],P[1],P[2]});
  if(Sample.Z<Low.Z)Low=Sample;
 }
 return Low;
}
}

bool UNovaTitle::Select(AZeroRunner& G)
{
 if(!G.InShowcase())return false;
 // Keep the same CMC pose history across title, gameplay and retries.
 for(int32 I=0;I<G.Wear.Num();++I)
  if(auto* Piece=G.Wear[I].Get())Piece->SetActorHiddenInGame(I!=19);
 for(auto& Glow:G.GlowStrips)if(Glow.IsValid())Glow->SetActorHiddenInGame(true);
 G.ApplyNovaRig5(0.,G.Neutral37);
 return true;
}

void UNovaTitle::NativeInitializeAnimation()
{
 Super::NativeInitializeAnimation();
 if(!GetWorld()||!GetWorld()->IsGameWorld())return;
 const auto* Runner=Cast<AZeroRunner>(GetOwningActor());
 if(!Runner)return;
 Random.Initialize(Runner->Capture||Runner->Test?Runner->Seed:FMath::Rand());
 Breaks.Reset();
 Turns.Reset();
 for(int32 I=1;I<=6;++I)Breaks.Add(TitleClip(FString::Printf(TEXT("Nova_Break_%02d"),I)));
 for(auto* Name:{TEXT("Nova_Turn_L"),TEXT("Nova_Turn_R")})Turns.Add(TitleClip(Name));
 NextBreak=Random.FRandRange(7.f,14.f);
 NextTurn=Random.FRandRange(20.f,32.f);
 Age=NextLook=0;
 Facial.Reset(GetSkelMeshComponent(),Random.GetInitialSeed()^0x19f1);
 Previous=Focus=INDEX_NONE;
 Playing=TEXT("Nova_Breath");
 ReelIndex=0;
 if(Runner->Capture&&Runner->Reel42==TEXT("Nova"))NextBreak=6.f;
 auto* Body=GetSkelMeshComponent();
 if(Published.IsValid())Body->UnregisterOnBoneTransformsFinalizedDelegate(Published);
 Published=Body->RegisterOnBoneTransformsFinalizedDelegate(
  FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&UNovaTitle::ReadContacts));
}

void UNovaTitle::NativeUninitializeAnimation()
{
 if(Published.IsValid()&&GetSkelMeshComponent())GetSkelMeshComponent()->UnregisterOnBoneTransformsFinalizedDelegate(Published);
 Facial.Clear(GetSkelMeshComponent());
 Published.Reset();
 Super::NativeUninitializeAnimation();
}

void UNovaTitle::NativeUpdateAnimation(float D)
{
 Super::NativeUpdateAnimation(D);
 auto* G=Cast<AZeroRunner>(GetOwningActor());
 auto* Body=GetSkelMeshComponent();
 if(!G||!Body||Breaks.Num()!=6||!G->InShowcase())return;
 Age+=D;
 const bool Survey=G->Capture&&G->Reel42==TEXT("Nova");
 if(!IsAnyMontagePlaying())Playing=TEXT("Nova_Breath");
 if(!IsAnyMontagePlaying()&&Age>=(Survey?NextBreak:FMath::Min(NextBreak,NextTurn))){
  UAnimSequence* Clip;
  const bool Turn=Age>=NextTurn;
  if(Survey){
   // Survey only changes scheduling. Playback, slots and blends stay at 1x.
   Clip=ReelIndex<6?Breaks[ReelIndex]:Turns[ReelIndex-6];
   ReelIndex=(ReelIndex+1)%8;
   NextBreak=Age+9.5f;
  }else if(Turn){
   Clip=Turns[Random.RandRange(0,1)];
   // The longest active break can defer a turn for another 7.8 seconds.
   NextTurn=Age+Random.FRandRange(20.f,32.f);
  }else{
   const int32 Choice=Random.RandRange(0,Previous==INDEX_NONE?5:4);
   Previous=Previous!=INDEX_NONE&&Choice>=Previous?Choice+1:Choice;
   Clip=Breaks[Previous];
   NextBreak=Age+Random.FRandRange(7.f,14.f);
  }
  if(Clip){
   PlaySlotAnimationAsDynamicMontage(Clip,TEXT("DefaultSlot"),.24f,.32f);
   Playing=Clip->GetName();
   UE_LOG(LogTemp,Display,TEXT("Nova title %.3f %s"),Age,*Clip->GetName());
  }
 }
 if(Focus!=G->Row){
  Focus=G->Row;
  // Read the actual sign cell in world space for all three art directions.
  const FVector Eyes=G->GetActorLocation()+FVector(0,0,68);
  const double Column=G->Screen==EScreen::Title?536.*(1-Focus):0.;
  const FVector Cell=G->TitlePanel?G->TitlePanel->GetComponentTransform().TransformPosition(FVector(0,Column,0)):
    G->GetActorLocation()+FVector(-44,-151,43);
  const auto Offset=G->GetActorQuat().UnrotateVector(Cell-Eyes).Rotation();
  Goal={FMath::Clamp(Offset.Yaw,-40.,40.),FMath::Clamp(Offset.Pitch,-19.,20.)};
  NextLook=Age+.92f;
 }else if(Age>=NextLook){
  static const FVector2D POI[]={{-13.,3.},{7.,16.},{18.,-4.},{1.,-1.}};
  Goal=POI[Random.RandRange(0,3)];
  NextLook=Age+Random.FRandRange(2.1f,4.7f);
 }
 // Analytic critically damped spring, stable even over a long loading frame.
 const double W=8.,Decay=FMath::Exp(-W*D);
 const FVector2D X=Angles-Goal,V=Velocity+W*X;
 Angles=Goal+(X+V*D)*Decay;
 Velocity=(Velocity-W*D*V)*Decay;
 const auto Direction=G->GetActorQuat().RotateVector(FRotator(Angles.Y,Angles.X,0.).Vector());
 const auto Point=G->GetActorLocation()+FVector(0,0,68)+Direction*500.;
 // Retain the head/hand relationship baked into the scratch. A competing
 // point of interest during contact would make the fingers slide through hair.
 GazeWeight=FMath::FInterpTo(GazeWeight,Playing==TEXT("Nova_Break_05")?0.f:1.f,D,10.f);
 if(const auto* Class=IAnimClassInterface::GetFromClass(GetClass()))
  for(auto* Prop:Class->GetAnimNodeProperties())if(Prop->Struct==FAnimNode_LookAt::StaticStruct()){
   auto* HeadNode=Prop->ContainerPtrToValuePtr<FAnimNode_LookAt>(this);
   HeadNode->LookAtLocation=Point;
   HeadNode->Alpha=GazeWeight;
  }
 const FVector2D EyeTarget=(Goal-Angles)*.046+Angles*.011;
 Closure=Facial.Update(Body,D,EyeTarget*GazeWeight,true);
 if(!Facial.IsEnabled())if(auto* Face=Cast<UMaterialInstanceDynamic>(Body->GetMaterial(0)))
  Face->SetVectorParameterValue(TEXT("Expression35"),FLinearColor(Closure,float(Angles.X*.008),float(Angles.Y*.006),1.f));
}

void UNovaTitle::ReadContacts()
{
 // SetAnimInstanceClass publishes a zero-delta initialization pose. Only
 // the subsequent evaluated pose for the same frame reaches the renderer.
 if(Age<=0.f)return;
 auto* G=Cast<AZeroRunner>(GetOwningActor());
 auto* Body=GetSkelMeshComponent();
 if(!G||!Body||!G->InShowcase()||!G->NativeBody)return;
 FTransform Skin[2];
 const FVector Feet[2]={SoleContact(Body,TEXT("ankle_l"),NovaTread::L,Skin[0]),SoleContact(Body,TEXT("ankle_r"),NovaTread::R,Skin[1])};
 bool Wet[2]={};
 for(int32 I=0;I<2;++I){
  if(Age>.12f&&Feet[I].Z>1.6)Raised[I]=true;
  if(Raised[I]&&Feet[I].Z<.8){
   Raised[I]=false;
   Wet[I]=G->Cue42(TEXT("Wet"),I?TEXT("foot_plant_r"):TEXT("foot_plant_l"),Feet[I],.34f)!=nullptr;
  }
 }
 if(G->Capture&&G->PC&&(G->Phase==1||G->Reel42==TEXT("FaceB1")||G->Reel42==TEXT("Nova")||G->Reel42==TEXT("Title"))){
  FVector2D L(0,0),R(0,0);
  int32 SX=0,SY=0;
  G->PC->GetViewportSize(SX,SY);
  const bool Both=G->PC->ProjectWorldLocationToScreen(Feet[0],L)&&G->PC->ProjectWorldLocationToScreen(Feet[1],R);
  const auto Inside=[&](FVector2D UV){return UV.X>0&&UV.X<SX&&UV.Y>0&&UV.Y<SY;};
  if(!Both||!Inside(L)||!Inside(R)||!Body->IsVisible())++G->MissedBoots;
  const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
  auto SkinSpace=[&](FName Bone){
   const int32 Index=Ref.FindBoneIndex(Bone);
   return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).Inverse()*Body->GetBoneTransform(Index);
  };
  const FRotator Head=SkinSpace(TEXT("hood31")).TransformVectorNoScale(FVector::ForwardVector).Rotation();
  const FRotator Chest=SkinSpace(TEXT("chest31")).TransformVectorNoScale(FVector::ForwardVector).Rotation();
  const auto ActorYaw=G->GetActorRotation().Yaw;
  if(G->TurnSamples++==0)G->TurnTrace=TEXT("seconds,yaw,head_yaw,left_x,left_y,right_x,right_y,left_cm,right_cm,blink,gaze_cm,smile,frame,engine,clip,lx,ly,lz,lqx,lqy,lqz,lqw,ls,rx,ry,rz,rqx,rqy,rqz,rqw,rs,row,focus,paused_driver,opening,head_pitch,chest_yaw,chest_pitch,goal_yaw,abp,ready,wet_l,wet_r,b1_lid,b1_horizontal,b1_vertical,lod,b1_brow_l,b1_brow_r,b1_lip\n");
  G->TurnTrace+=FString::Printf(TEXT("%.4f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.5f,%.5f,%.4f,%.4f,%.4f"),
   G->MenuSeconds,ActorYaw,FRotator::NormalizeAxis(Head.Yaw-ActorYaw),L.X,L.Y,R.X,R.Y,Feet[0].Z,Feet[1].Z,Closure,Angles.X*.008,
   Body->GetMorphTarget(TEXT("B1_smile")));
  G->TurnTrace+=FString::Printf(TEXT(",%d,%llu,%s"),G->Frame-1,(unsigned long long)GFrameCounter,*Playing);
  for(const auto& Matrix:Skin){
   const auto T=Matrix.GetTranslation();
   const auto Q=Matrix.GetRotation();
   G->TurnTrace+=FString::Printf(TEXT(",%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f,%.7f"),T.X,T.Y,T.Z,Q.X,Q.Y,Q.Z,Q.W,Matrix.GetScale3D().X);
  }
  const bool Ready=G->NativeBody.Get()==Body&&Body->IsVisible()&&!G->BodyPose->IsVisible()&&G->MenuActive;
  G->TurnTrace+=FString::Printf(TEXT(",%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%s,%d,%d,%d"),
   G->Row,Focus,int(!G->GetMesh()->GetSkinnedAsset()),int(G->Opening36()),Head.Pitch,FRotator::NormalizeAxis(Chest.Yaw-ActorYaw),
   Chest.Pitch,Angles.X,*GetClass()->GetName(),int(Ready),int(Wet[0]),int(Wet[1]));
  const float Lid=.25f*Body->GetMorphTarget(TEXT("B1_blink25"))+.50f*Body->GetMorphTarget(TEXT("B1_blink50"))+
                  .75f*Body->GetMorphTarget(TEXT("B1_blink75"))+Body->GetMorphTarget(TEXT("B1_blink"));
  G->TurnTrace+=FString::Printf(TEXT(",%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f\n"),Lid,
      Body->GetMorphTarget(TEXT("B1_lookRight"))-Body->GetMorphTarget(TEXT("B1_lookLeft")),
      Body->GetMorphTarget(TEXT("B1_lookUp"))-Body->GetMorphTarget(TEXT("B1_lookDown")),Body->GetPredictedLODLevel(),
      Body->GetMorphTarget(TEXT("B1_browL")),Body->GetMorphTarget(TEXT("B1_browR")),Body->GetMorphTarget(TEXT("B1_lipSet")));
 }
}
