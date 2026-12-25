#include "Zero.h"
#include "Duel8.h"
#include "RainTitle.h"
#include "City37.h"
#include "Engine/Font.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/WidgetComponent.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace RainMenu
{
 constexpr float Width=1680.f, Height=404.f;
 constexpr float Left=36.f, Wide=1608.f, Split=266.f;
 // Two rows. The games are large, the pages are small.
 void Place(const AZeroRunner& G,int32 Stop,float& X,float& Y,float& W,float& H)
 {
  const int32 Lead=G.Rival8?0:2;
  if(Stop<=AZeroRunner::StopSolo){W=Wide/(3-Lead);X=Left+(Stop-Lead)*W;Y=88.f;H=170.f;}
  else{W=Wide/4.f;X=Left+(Stop-AZeroRunner::StopMap)*W;Y=278.f;H=104.f;}
 }
 // In centimetres relative to Nova. The station board sits at X -44.
 // The middle sheet sits behind the board, the low one crosses its feet.
 struct FMistSheet
 {
  FVector Offset;
  double WidthCm,HeightCm;
  FLinearColor Tint;
  float Density,Frequency;
 };
 const FMistSheet Sheets[]={
  {{134.,-104.,2.},626.,178.,{.16f,.31f,.39f},.26f,.83f},
  {{ -11.,-86.,-20.},484.,106.,{.28f,.49f,.54f},.32f,1.14f},
  {{-109.,-99.,-51.},404.,71.,{.31f,.47f,.52f},.15f,1.36f}
 };
 class SPlatform final:public SLeafWidget
 {
  TWeakObjectPtr<AZeroRunner> Game;
 public:
  SLATE_BEGIN_ARGS(SPlatform){}
  SLATE_END_ARGS()
  void Construct(const FArguments&,AZeroRunner* Runner){Game=Runner;}
  virtual FVector2D ComputeDesiredSize(float) const override{return {Width,Height};}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Elements,int32 Layer,const FWidgetStyle&,bool) const override
  {
   auto* R=Game.Get();
   if(!R||!R->TitleBook)return Layer;
   auto& D=R->TitleBook->Directions[0];
   const FLinearColor Blue=D.Accent,Amber(1,.31f,.04f),Dim(.55f,.69f,.69f);
   auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
    FSlateDrawElement::MakeBox(Elements,++Layer,Geo.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y))),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
   };
   auto Label=[&](float X,float Y,FString Value,int32 Size,FLinearColor Color){
    FSlateFontInfo Font(R->TitleBook->Type,Size,D.Menu);
    Font.LetterSpacing=58;
    FSlateDrawElement::MakeText(Elements,++Layer,Geo.ToPaintGeometry(FVector2f(Width,Height),FSlateLayoutTransform(FVector2f(X,Y))),Value,Font,ESlateDrawEffect::None,Color);
   };
   Box(0,0,Width,Height,{.003f,.007f,.011f,.99f});
   {
    Box(0,0,Width,5,Blue);Box(0,Height-6,Width,6,{.053f,.117f,.128f});
    Box(16,15,1648,2,{.14f,.34f,.36f});
    Label(66,31,TEXT("SHINONOME   /   EAST LINE"),27,Dim);
    Label(1360,31,TEXT("STN   03"),27,Amber);
    for(int J=0;J<9;++J)Box(1180+J*14,41,6,28,J<3?Amber:Dim*.23f);
   }
   static const TCHAR* Names[]={TEXT("ECHO"),TEXT("DUEL"),TEXT("SOLO"),TEXT("MAP"),TEXT("HELP"),TEXT("SETTINGS"),TEXT("EXIT")};
   const int32 First=R->StopRow(0);
   for(int32 Stop=-First;Stop<AZeroRunner::Stops11;++Stop){
    float X,Y,Wide11,High;
    RainMenu::Place(*R,Stop,X,Y,Wide11,High);
    const bool Large=Stop<=AZeroRunner::StopSolo,Active=Stop+First==R->Row;
    const float T=R->RowAge36;
    const float Flicker=(T>.03f&&T<.065f)||(T>.10f&&T<.13f)?.72f:1.f;
    FLinearColor Tone=Active?Blue*Flicker:Dim;
    Tone.A=1;
    if(X>Left+1.f)Box(X,Y+8,3,High-16,{.068f,.14f,.16f});
    if(Active){
     Box(X+12,Y+4,Wide11-24,High-8,{Blue.R*.032f,Blue.G*.032f,Blue.B*.032f,1});
     for(int J=1;J<7;++J)Box(X+23,Y+High-4-J*4,Wide11-46,4,{Blue.R,Blue.G,Blue.B,.14f/J});
    }
    const FString Number=FString::Printf(TEXT("0%d"),Stop+First+1);
    if(Large){
     Label(X+30,Y+16,Number,27,Active?Amber:Dim);
     Label(X+104,Y+14,Stop==AZeroRunner::StopSolo&&!R->Rival8?TEXT("PLAY"):Names[Stop],58,Tone);
     // The opponent below the two stops against AXIOM, chosen with left and right.
     const FString Under=Stop==AZeroRunner::StopSolo?FString(TEXT("FOR THE SCORE")):
      FString(Active?TEXT("< "):TEXT(""))+FDuel8::LevelName(R->RivalLevel8)+(Active?TEXT(" >"):TEXT(""));
     Label(X+106,Y+108,Under,28,Active?Amber:Dim);
     if(Stop==AZeroRunner::StopEcho){
      // Three turns of time, one inside the other.
      for(int32 J=0;J<3;++J){
       const float R11=17.f+13.f*J,Cx=X+Wide11-76,Cy=Y+66,Start=float(R->MenuSeconds)*(1.1f-.35f*J)+J*2.1f;
       TArray<FVector2f> Ring;
       for(int32 K=0;K<=26;++K){const float A=Start+K*.2f;Ring.Add({Cx+R11*FMath::Cos(A),Cy+R11*FMath::Sin(A)});}
       FSlateDrawElement::MakeLines(Elements,++Layer,Geo.ToPaintGeometry(),MoveTemp(Ring),ESlateDrawEffect::None,(J==0?Amber:Tone).CopyWithNewOpacity(1.f-.22f*J),true,4.f);
      }
     }
    }else{
     Label(X+24,Y+22,Number,23,Active?Amber:Dim);
     Label(X+82,Y+8,Names[Stop],42,Tone);
    }
    if(Active)Box(X+24,Y+High-7,(Wide11-48)*(.24f+.76f*FMath::SmoothStep(0.f,.44f,T)),7,Tone);
   }
   Box(Left,RainMenu::Split,RainMenu::Wide,3,{.068f,.14f,.16f});
   return Layer;
  }
 };
}

void AZeroRunner::InitSign()
{
 TitleBook=LoadObject<URainTitle>(nullptr,TEXT("/Game/Zero/UI/DA_Rainfall.DA_Rainfall"));
 if(!TitleBook||!TitleBook->Type||TitleBook->Directions.Num()!=1||TitleBook->Directions[0].Layout!=TEXT("Sign")){
  UE_LOG(LogTemp,Error,TEXT("DA_Rainfall or title font absent"));
  TitleBook=nullptr;return;
 }
 TitlePanel=NewObject<UWidgetComponent>(this,TEXT("RainfallStation"));
 TitlePanel->SetWidgetSpace(EWidgetSpace::World);
 TitlePanel->SetDrawSize({RainMenu::Width,RainMenu::Height});
 TitlePanel->SetBlendMode(EWidgetBlendMode::Masked);
 TitlePanel->SetTwoSided(false);
 TitlePanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 TitlePanel->SetCanEverAffectNavigation(false);
 TitlePanel->SetCastShadow(false);
 TitlePanel->SetTickWhenOffscreen(false);
 const FVector Origin=Home+FVector(0,-110,-2);
 TitlePanel->SetWorldLocationAndRotation(Origin+FVector(-44,-151,46.9),FRotator(0,163,0));
 TitlePanel->SetWorldScale3D(FVector(.099));
 TitlePanel->SetVisibility(false);
 TitlePanel->RegisterComponent();
 TitlePanel->SetSlateWidget(SNew(RainMenu::SPlatform,this));
 {
  const FRotator PanelAngle=TitlePanel->GetComponentRotation();
  auto Mount=[&](FVector Offset,FVector Size,const TCHAR* Finish=TEXT("Kit")){
   auto* Actor=Part("Cube",Finish,TitlePanel->GetComponentLocation()+PanelAngle.RotateVector(Offset),Size,PanelAngle,false);
   Actor->SetActorHiddenInGame(true);
   StationParts.Add(Actor);
  };
  Mount({-3,0,0},{5,170,43});
  for(double Side:{-1.,1.}){
   Mount({-3,Side*75,-73},{5,5,135});
   Mount({-3,Side*75,-135.9},{15,17,8});
   Mount({-3,Side*75,-34},{5.4,5.4,3},TEXT("Gold"));
   Mount({-3,Side*75,-40},{5.4,5.4,1},TEXT("Gold"));
   Mount({-2,Side*84,0},{6,1.8,44});
   Mount({-2,0,Side*21},{6,168,1.15});
  }
  StationGlow=NewObject<UPointLightComponent>(this);
  StationGlow->SetWorldLocation(TitlePanel->GetComponentLocation()+FVector(-18,0,-36));
  StationGlow->SetLightColor({.04f,.69f,.74f});
  StationGlow->SetCastShadows(false);
  StationGlow->SetAttenuationRadius(218.f);
  StationGlow->SetSourceRadius(21.f);
  StationGlow->SetIntensity(2150.f);
  StationGlow->SetVisibility(false);
  StationGlow->RegisterComponent();
 }
 for(int i=0;i<3;i++){
  auto* Bank=NewObject<ULocalFogVolumeComponent>(this);
  Bank->SetMobility(EComponentMobility::Movable);
  Bank->SetRelativeScale3D(FVector((i==2?89.:260.)/ULocalFogVolumeComponent::GetBaseVolumeSize()));
  Bank->SetHeightFogExtinction(.01f);
  Bank->SetFogStartDistance(100.f);
  Bank->SetFogAlbedo({.54f,.75f,.84f});
  Bank->SetVisibility(false);
  Bank->RegisterComponent();
  StationFog.Add(Bank);
 }
 const FRotator Facing=FRotationMatrix::MakeFromXZ(FVector::RightVector,-FVector::ForwardVector).Rotator();
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(RainMenu::Sheets));++I){
  const auto& Layer=RainMenu::Sheets[I];
  auto* Actor=Part("Plane","TitleMist43",Origin+Layer.Offset,{Layer.WidthCm,Layer.HeightCm,1.},Facing);
  Actor->SetActorHiddenInGame(true);
  StationParts.Add(Actor);
  auto* Card=CastChecked<UStaticMeshComponent>(Actor->GetRootComponent());
  Card->SetCastShadow(false);
  Card->SetTranslucentSortPriority(-4+I);
  auto* Ink=Card->CreateDynamicMaterialInstance(0);
  if(Ink)Ink->SetVectorParameterValue("Tint43",Layer.Tint);
  StationMist.Add(Ink);
 }
}
void AZeroRunner::TickSign()
{
 if(!TitlePanel)return;
 const bool Show=Screen==EScreen::Title&&!Opening36()&&MenuIn36>.57f;
 if(Show!=TitlePanel->IsVisible()){
  TitlePanel->SetVisibility(Show);
  for(auto& PartActor:StationParts)PartActor->SetActorHiddenInGame(!Show);
  if(StationGlow)StationGlow->SetVisibility(Show);
 }
 if(StationGlow&&Show)StationGlow->SetIntensity((RowAge36<.14f?1350:2150)+180*FMath::Sin(MenuSeconds*1.5));
 static const bool PeakMist=FParse::Param(FCommandLine::Get(),TEXT("ZeroMaxFog"));
 const bool FogProof=PeakMist&&Capture;
 const float SignAlpha=FMath::SmoothStep(.57f,.91f,MenuIn36);
 if(Show&&Life37){
  // Use the existing street velocity integral, including gusts, calm and
  // reverse wind. Never advance the weather clock again from the title.
  const auto Drift=Life37->Draft38*.2;
  for(int32 I=0;I<StationMist.Num();++I)if(auto* Ink=StationMist[I].Get()){
   const auto& Layer=RainMenu::Sheets[I];
   const float Breath=FogProof?1.18f:1.f+.18f*FMath::Sin(float(MenuSeconds*.54+I*1.81));
   Ink->SetVectorParameterValue("Wind43",FLinearColor(float(Drift.X),float(Drift.Y),float(MenuSeconds)));
   Ink->SetVectorParameterValue("Mist43",FLinearColor(Layer.Density*Breath*SignAlpha,float(I+1),Layer.Frequency));
  }
 }
 for(int i=0;i<StationFog.Num();i++){
  auto* Mist=StationFog[i].Get();
  const bool Active=InShowcase()&&!Opening36()&&Quality>0;
  if(Mist->IsVisible()!=Active)Mist->SetVisibility(Active);
  if(!Active)continue;
  const bool NearVeil=i==2;
  const double Lane=FogProof?0.:FMath::Fmod(28.*MenuSeconds+435.*i,960.)-480.;
  const double Density=NearVeil?.024:.098*(1.-FMath::SmoothStep(255.,475.,FMath::Abs(Lane)));
  const FVector Offset=NearVeil?FVector(-136,56+12.*sin(MenuSeconds*.4),-51):
     FVector(373.+255.*i,Lane,-49.+15.*sin(.47*MenuSeconds+i));
  Mist->SetWorldLocation(GetActorLocation()+Offset);
  Mist->SetRadialFogExtinction(Density*(FogProof?1.18:1.+.18*sin(MenuSeconds*.6+i)));
 }
 if(Show)TitlePanel->SetTintColorAndOpacity({1,1,1,SignAlpha});
}
int32 AZeroRunner::HitTitle(float ScreenX,float ScreenY) const
{
 if(!TitlePanel||!TitlePanel->IsVisible())return -1;
 FVector StartRay,Direction;
 if(!PC->DeprojectScreenPositionToWorld(ScreenX,ScreenY,StartRay,Direction))return -1;
 const FVector Normal=TitlePanel->GetForwardVector();
 const double Dot=Direction|Normal;
 if(Dot>=-1.e-5)return -1;
 const double Distance=((TitlePanel->GetComponentLocation()-StartRay)|Normal)/Dot;
 if(Distance<=0)return -1;
 FVector2D UV;
 TitlePanel->GetLocalHitLocation(StartRay+Direction*Distance,UV);
 for(int32 Row11=0;Row11<Rows();++Row11){
  float X,Y,W,H;
  RainMenu::Place(*this,Row11-StopRow(0),X,Y,W,H);
  if(UV.X>=X&&UV.X<X+W&&UV.Y>=Y&&UV.Y<Y+H)return Row11;
 }
 return -1;
}
FVector2D AZeroRunner::TitleCell(int32 Index) const
{
 float X,Y,W,H;
 RainMenu::Place(*this,Index-StopRow(0),X,Y,W,H);
 return {X+W*.5,Y+H*.5};
}
