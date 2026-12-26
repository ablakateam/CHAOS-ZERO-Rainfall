#include "RainHUD.h"
#include "Zero.h"
#include "Pages11.h"
#include "Paint11.h"
#include "RainTitle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#if !UE_BUILD_SHIPPING
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "NiagaraComponent.h"
#include "UnrealClient.h"
#include "HudPair5.inl"
#endif

bool AZeroRunner::ShowRainHUD() const
{
 if(Sheet11(Screen))return true;
 if(Crushed||DuelFrozen8()||(ReviewImpact&&(Capture||Demo)))return false;
 return (Screen==EScreen::Run&&!Wheel&&!Clean&&!Inspect&&!GripReview&&Chase<=.14f);
}

bool AZeroRunner::CaptureRainHUD() const
{
#if !UE_BUILD_SHIPPING
 // R11. These films show the street with everything the player has before the eyes, paint on the glass included.
 static const bool Plain12=FParse::Param(FCommandLine::Get(),TEXT("ZeroPlain12")); // The bare picture, for the films of the help.
 if(Plain12)return false;
 for(const TCHAR* Name:{TEXT("Kill10"),TEXT("Death10"),TEXT("Burial8"),TEXT("Duel8"),TEXT("Echo11"),TEXT("Fate11"),TEXT("Menu11"),TEXT("Help12"),TEXT("Settings13"),TEXT("Recall13")})if(Reel42==Name)return true;
#endif
 return ShowRainHUD()&&(Reel42=="Hud"||Reel42=="HudFirst"||FParse::Param(FCommandLine::Get(),TEXT("ZeroHudProof")));
}

namespace RainInk
{
 const FLinearColor Ink(.002f,.004f,.007f),Teal(.26f,.98f,.95f),Sodium(1.f,.43f,.085f);
 const FLinearColor Paper(.98f,.98f,.92f),Muted(.46f,.65f,.67f);
 constexpr ESlateDrawEffect Smooth=ESlateDrawEffect::NoPixelSnapping;
 // MakeLines consumes device pixels in UE 5.9. The keyline sits
 // inside an extra dark guard to keep its core off the AA fringe.
 constexpr float Guard5=1.15f;
 const FLinearColor Keyline5(0.f,0.f,0.f);

 // Slate may paint more than once during a screenshot. Sample the world only
 // once, after the camera update. Store viewport fractions to survive DPI scaling.
 struct FPath
 {
  TArray<FVector2f> Points;
  bool Landing=false;
  void Update(AZeroRunner& Game)
  {
   Points.Reset(34);
   Landing=false;
   if(!Game.ShowRainHUD()||!Game.Charging||!Game.PC)return;
   int32 W=0,H=0;
   Game.PC->GetViewportSize(W,H);
   if(W<=0||H<=0)return;
   FVector P=Game.Origin(),V=Game.VelocityFor(Game.Power);
   const FCollisionShape Probe=FCollisionShape::MakeSphere(Game.Tool==3?18.f:7.f);
   const FCollisionQueryParams Ignore(NAME_None,false,&Game);
   constexpr double Step=1./120.;
   const bool First=Game.InFirst();
   // Match the existing outbound preview up to the first contact.
   for(int32 J=0;J<=32;++J){
    if(J){
     FVector To=P;
     for(int32 K=0;K<4;++K){
      V.Z-=Game.Gravity(Game.Tool)*Step;
      if(Game.Tool==3)V+=FVector::CrossProduct(FVector::UpVector,V)*(.31*Step);
      To+=V*Step;
     }
     FHitResult Contact;
     Landing=Game.GetWorld()->SweepSingleByChannel(Contact,P,To,FQuat::Identity,ECC_Visibility,Probe,Ignore);
     P=Landing?Contact.Location:To;
    }
    FVector2D Screen;
    if(First&&J<=1&&!Landing)continue;
    if(!Game.PC->ProjectWorldLocationToScreen(P,Screen)){
     if(Landing){Landing=false;break;}
     continue;
    }
    const FVector2f Pt(float(Screen.X/W),float(Screen.Y/H));
    if(Pt.GetAbsMax()>=5.f){
     if(Landing){Landing=false;break;}
     continue;
    }
    if(Points.IsEmpty()||!Pt.Equals(Points.Last(),1.e-5f))Points.Add(Pt);
    if(Landing)break;
   }
  }
 };

 struct FBrush
 {
  const FGeometry& Geo;
  FSlateWindowElementList& Out;
  int32 Layer;
  float Unit;
  float Pixel;
  void Stroke(TArray<FVector2f> P,FLinearColor Color,float Width,float Border,bool Caps7=true)
  {
   if(P.Num()<2||Color.A<.001f)return;
   // Draw a single joined strip. The stroke and surround share a boundary,
   // so two independently antialiased Slate lines cannot wash out the keyline.
   // Widths are local. Only the 0.65-pixel feather uses device space.
   const float Radius5=.5f*Width;
   const float Feather5=FMath::Min(.325f*Pixel,Radius5*.45f);
   const float Rim5=Radius5+Border;
   const float Shadow5=Rim5+Guard5*Pixel;
   const float Offsets5[]={-Shadow5,-Rim5,-Radius5-Feather5,-Radius5+Feather5,
                             Radius5-Feather5, Radius5+Feather5,Rim5,Shadow5};
   constexpr int32 Count5=UE_ARRAY_COUNT(Offsets5);
   const FColor In5=Color.ToFColorSRGB();
   const FColor Edge5=Keyline5.CopyWithNewOpacity(FMath::Min(1.f,Color.A*1.6f)).ToFColorSRGB();
   const FColor Clear5(0,0,0,0);
   const FColor Band5[]={Clear5,Edge5,Edge5,In5,In5,Edge5,Edge5,Clear5};
   const bool Closed5=P.Num()>3&&P.Last().Equals(P[0],.01f);
   TArray<FSlateVertex> V;
   TArray<SlateIndex> Tri;
   V.Reserve((P.Num()+6)*Count5);
   Tri.Reserve((P.Num()+5)*(Count5-1)*6);
   const auto& Xform5=Geo.GetAccumulatedRenderTransform();
   for(int32 I=0;I<P.Num();++I){
    const int32 Prev5=I?I-1:(Closed5?P.Num()-2:0);
    const int32 Next5=I+1<P.Num()?I+1:(Closed5?1:I);
    FVector2f A5=(P[I]-P[Prev5]).GetSafeNormal();
    FVector2f B5=(P[Next5]-P[I]).GetSafeNormal();
    if(Prev5==I)A5=B5;
    if(Next5==I)B5=A5;
    const FVector2f Dir5=(A5+B5).GetSafeNormal();
    const FVector2f N5=FVector2f(-Dir5.Y,Dir5.X)/FMath::Max(.65f,FVector2f::DotProduct(Dir5,A5));
    for(int32 J=0;J<Count5;++J){
     const int32 K=V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
         Xform5,P[I]+N5*Offsets5[J],FVector2f(.5f,.5f),Band5[J]));
     if(I&&J){
      const int32 Prev=K-Count5;
      Tri.Add(Prev-1);Tri.Add(Prev);Tri.Add(K);
      Tri.Add(Prev-1);Tri.Add(K);Tri.Add(K-1);
     }
    }
   }
   // A side-only surround leaves the two free tips of an arc or a
   // chevron directly on the world. Carry the guard across both ends.
   // Avoid closing the remaining angular gap on a nearly charged ring.
   if(Caps7&&!Closed5){
    for(const int32 End7:{0,P.Num()-1}){
     const FVector2f D7=(P[End7]-P[End7?End7-1:1]).GetSafeNormal();
     const FVector2f N7=FVector2f(-D7.Y,D7.X)*(End7?1.f:-1.f);
     const int32 Start7=V.Num();
     for(int32 I7=0;I7<3;++I7)for(int32 J7=0;J7<Count5;++J7){
      const bool Fade7=J7==0||J7==Count5-1||I7==2;
      const float Distance7=I7==0?0.f:I7==1?Border:Border+Guard5*Pixel;
      const FVector2f Point7=P[End7]+N7*Offsets5[J7]+D7*Distance7;
      const int32 K7=V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
       Xform5,Point7,FVector2f(.5f,.5f),Fade7?Clear5:Edge5));
      if(K7>=Start7+Count5&&J7){
       const int32 Prev7=K7-Count5;
       Tri.Add(Prev7-1);Tri.Add(Prev7);Tri.Add(K7);
       Tri.Add(Prev7-1);Tri.Add(K7);Tri.Add(K7-1);
      }
     }
    }
   }
   auto Renderer5=FSlateApplication::Get().GetRenderer();
   const auto Handle5=Renderer5->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"),FVector2f(1.f,1.f),1.f);
   FSlateDrawElement::MakeCustomVerts(Out,++Layer,Handle5,V,Tri,nullptr,0,0,Smooth);
  }
  void Arc(FVector2f C,float R,float Start,float Sweep,FLinearColor Color,float Width,float Border)
  {
   TArray<FVector2f> P;
   const int32 Steps=FMath::Max(4,FMath::CeilToInt(Sweep/6.f));
   P.Reserve(Steps+1);
   for(int32 I=0;I<=Steps;++I){
    const float A=FMath::DegreesToRadians(Start+Sweep*I/Steps);
    P.Add(C+FVector2f(FMath::Cos(A),FMath::Sin(A))*R);
   }
   Stroke(MoveTemp(P),Color,Width,Border,Sweep<90.f?FMath::DegreesToRadians(90.f-Sweep)*R>2.f*(Border+Pixel):true);
  }
  void Reticle(FVector2f Centre,int Tool,float Scale,float Opacity,float Charge,float HitAge)
  {
   const float U=Scale*Unit,Line=FMath::Max(2.65f*Pixel,2.4f*U),Border=FMath::Max(1.95f*Pixel,1.78f*U);
   const FLinearColor Ring=FMath::Lerp(FLinearColor::White,Teal,.29f*Charge).CopyWithNewOpacity(Opacity);
   const FLinearColor Accent=FMath::Lerp(FLinearColor::White,Charge>=.99f?FLinearColor(1.f,.76f,.39f):Teal,.56f).CopyWithNewOpacity(Opacity);
   const float Gap=34.f*(1.f-Charge);
   const float R=(16.f-3.f*Charge)*U;
   if(Gap<.6f)Arc(Centre,R,0,360,Ring,Line,Border);
   else for(int32 I=0;I<4;++I)Arc(Centre,R,I*90.f+Gap*.5f,90.f-Gap,Ring,Line,Border);
   for(float Sign:{-1.f,1.f}){
    if(Tool==1)Stroke({Centre+FVector2f(0,Sign*(R+2.5f*U)),Centre+FVector2f(0,Sign*(R+11*U))},Accent,Line,Border);
    if(Tool==2){
     const auto Tip=Centre+FVector2f(Sign*(R+4*U),0);
     Stroke({Tip+FVector2f(Sign*6*U,-5*U),Tip,Tip+FVector2f(Sign*6*U,5*U)},Accent,Line,Border);
    }
   }
   if(Tool==3)Arc(Centre,R+6*U,210,93,Accent,Line,Border);
   if(HitAge>=0&&HitAge<.22f){
    const float T=HitAge/.22f;
    for(int32 I=0;I<4;++I){
     const float A=FMath::DegreesToRadians(I*90.f+45.f);
     const FVector2f D(FMath::Cos(A),FMath::Sin(A));
     Stroke({Centre+D*(R+(5+T*3)*U),Centre+D*(R+(15+T*3)*U)},
        Sodium.CopyWithNewOpacity(1.f-FMath::SmoothStep(.28f,1.f,T)),Line*1.4f,Border);
    }
   }
   static const FSlateRoundedBoxBrush Dot(FLinearColor::White); // Half-height radius at every DPI.
   const float Radius=FMath::Max(1.85f*U,1.65f*Pixel);
   for(int32 I=0;I<2;++I){
    const float Size=Radius+(I?0:Border+Guard5*Pixel);
    FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(Size*2,Size*2),
       FSlateLayoutTransform(Centre-FVector2f(Size,Size))),&Dot,Smooth,(I?Paper:Keyline5).CopyWithNewOpacity(I?Opacity:FMath::Min(Opacity*1.6f,1.f)));
   }
  }
  void Trajectory(const FPath& Path,float Opacity)
  {
   if(Path.Points.IsEmpty())return;
   const FVector2f Size(Geo.GetLocalSize());
   const auto& Points=Path.Points;
   if(Points.Num()>1){
    TArray<FVector2f> Samples;
    TArray<FLinearColor> Shades,Lights;
    const int32 Last=Points.Num()-1;
    // Projected Hermite spline. Screen-space dashes stay fixed to the first
    // sample, with no ticking dash offset or colour cycling.
    for(int32 J=0;J<Last;++J){
     const auto A=Points[J],B=Points[J+1];
     const auto In=(B-Points[FMath::Max(0,J-1)])*.5f;
     const auto End=(Points[FMath::Min(Last,J+2)]-A)*.5f;
     for(int32 K=0;K<(J==Last-1?4:3);++K){
      Samples.Add(FMath::CubicInterp(A,In,B,End,K/3.f)*Size);
     }
    }
    // Point spacing changes sharply with the camera. Fade by projected
    // length so a long first segment cannot hide most of the preview.
    const int32 Count5=Samples.Num();
    float Length5=0.f;
    for(int32 J=1;J<Count5;++J)Length5+=(Samples[J]-Samples[J-1]).Size();
    float Along5=0.f;
    Lights.Reserve(Count5);
    Shades.Reserve(Count5);
    for(int32 J=0;J<Count5;++J){
     if(J)Along5+=(Samples[J]-Samples[J-1]).Size();
     const float T=Along5/FMath::Max(Length5,Pixel);
     const float Lead5=FMath::SmoothStep(0.f,FMath::Min(18.f*Unit,Length5*.25f)+Pixel,Along5);
     const float Alpha=Opacity*Lead5*(.98f-.49f*T);
     Lights.Add(Teal.CopyWithNewOpacity(Alpha));
     Shades.Add(Keyline5.CopyWithNewOpacity(FMath::Min(1.f,Alpha*1.6f)));
    }
    const float Width=FMath::Max(2.f*Unit,1.95f*Pixel);
    const float Dash=6.5f*Unit/Pixel;
    FSlateDrawElement::MakeDashedLines(Out,++Layer,Geo.ToPaintGeometry(),TArray<FVector2f>(Samples),MoveTemp(Shades),Smooth,FLinearColor::White,Width/Pixel+2.6f,Dash);
    FSlateDrawElement::MakeDashedLines(Out,++Layer,Geo.ToPaintGeometry(),MoveTemp(Samples),MoveTemp(Lights),Smooth,FLinearColor::White,Width/Pixel,Dash);
   }
   if(Path.Landing)Arc(Points.Last()*Size,8.5f*Unit,0,360,Sodium.CopyWithNewOpacity(Opacity*.96f),FMath::Max(2.15f*Unit,2.25f*Pixel),Pixel);
  }
  void Settings(const AZeroRunner& Game);
 };
}

void RainInk::FBrush::Settings(const AZeroRunner& Game)
{
 using namespace RainSettings;
 const FVector2f Size(Geo.GetLocalSize());
 const FVector2f Origin=(Size-FVector2f(1920,1080)*Unit)*.5f;
 const auto At=[&](float X,float Y){return Origin+FVector2f(X,Y)*Unit;};
 auto Rect=[&](float X,float Y,float W,float H,FLinearColor Color){
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(W,H)*Unit,FSlateLayoutTransform(At(X,Y))),
    FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
 };
 auto Dim=[&](float Alpha){
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),
    ESlateDrawEffect::None,Ink.CopyWithNewOpacity(Alpha));
 };
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Label=[&](float X,float Y,FString Text,float Height,FLinearColor Tint,bool Centre=false,FName Face=TEXT("Metro"),float Limit5=0.f){
  const float FontSize=FMath::Max(1.f,Height*Unit*.75f);
  const FSlateFontInfo Font=Game.TitleBook?FSlateFontInfo(Game.TitleBook->Type,FontSize,Face):
    FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(FontSize));
  FVector2f Start=At(X,Y);
  const auto Extent=Measure->Measure(Text,Font);
  const float Fit5=Limit5>0.f?FMath::Min(1.f,Limit5*Unit/FMath::Max(1.f,float(Extent.X))):1.f;
  if(Centre)Start.X-=float(Extent.X)*Fit5*.5f;
  Start.Y-=float(Extent.Y)*Fit5*.5f;
  FSlateDrawElement::MakeText(Out,++Layer,Geo.ToPaintGeometry(Size,FSlateLayoutTransform(Fit5,Start)),Text,Font,ESlateDrawEffect::None,Tint);
 };
 const FLinearColor Panel(.0025f,.009f,.014f,.985f),Hairline(.042f,.102f,.114f);
 const FLinearColor Rail5(.017f,.046f,.053f),Pool5(.0055f,.022f,.027f);
 Dim(.35f);
 Rect(68,48,956,976,Panel);
 Rect(68,48,956,4,Teal);
 Rect(78,60,936,1,Hairline);
 Rect(Left,80,4,73,Sodium);
 Label(138,116,"SETTINGS",69,Paper,false,TEXT("Stencil"));
 Label(540,100,"SHINONOME   /   EAST LINE",20,Teal);
 Label(540,138,FString(TEXT("Rainfall  "))+ANSI_TO_TCHAR(UE_STRINGIZE(RAIN_VERSION)),32,Paper,false,TEXT("Serif"));
 // Station position and route ticks share the sign's sodium accent.
 Label(928,101,FString::Printf(TEXT("%02d / %02d"),int(Game.Row)+1,BackRow+1),18,Paper,true);
 for(int32 J=0;J<=BackRow;++J)Rect(875+J*7,130,4,J==Game.Row?20.f:11.f,J==Game.Row?Sodium:Hairline);
 static const TCHAR* Names[]={TEXT("GRAPHICS"),TEXT("ATTEMPTS NEXT ROUND"),TEXT("MASTER"),TEXT("MUSIC"),
   TEXT("EFFECTS"),TEXT("AMBIENCE"),TEXT("INTERFACE AUDIO"),TEXT("RENDER RESOLUTION"),TEXT("FIRST PERSON FOV"),
   TEXT("SWITCH VIEW"),TEXT("MUSIC TRACK"),TEXT("RETICLE SIZE"),TEXT("RETICLE OPACITY"),TEXT("BACK")};
 static_assert(UE_ARRAY_COUNT(Names)==BackRow+1);
 static const TCHAR* Quality[]={TEXT("LOW"),TEXT("MEDIUM"),TEXT("HIGH"),TEXT("ULTRA")};
 static const TCHAR* Notes5[]={
  TEXT("Rendering quality for the district and its effects."),
  TEXT("Sets the number of throws in the next round."),
  TEXT("Overall level for music, the city and all effects."),
  TEXT("Score in the menu and on the street."),
  TEXT("Impacts, fractures and physical movement."),
  TEXT("Rain, wind and the sound of the district."),
  TEXT("Navigation and selection sounds."),
  TEXT("Changes 3D detail. Output and interface stay at native resolution."),
  TEXT("Horizontal field of view in first person."),
  TEXT("Choose the key that changes the camera view."),
  TEXT("Eight tracks for the menu and the street. ALL plays them in turn. M skips to the next."),
  TEXT("Scales all four reticles around the same aim point."),
  TEXT("Changes the brightness of the aiming marks."),
  TEXT("Return to the previous screen.")};
 static_assert(UE_ARRAY_COUNT(Notes5)==BackRow+1);
 Rect(Left,Top,Right-Left,Step*(BackRow+1),Pool5);
 Rect(693,Top,Right-693,Step*(BackRow+1),Rail5);
 for(int32 I=0;I<=BackRow;++I){
  const bool Selected=Game.Row==I;
  const float Y=Top+I*Step,Mid=Y+Step*.5f;
  const bool Section5=I==0||I==2||I==7||I==11||I==BackRow;
  Rect(Left,Y,Right-Left,Section5?2.f:1.f,Section5?Hairline:Rail5);
  if(Section5)Rect(Left-12,Y,6,2,Teal);
  if(Selected){
   Rect(Left,Y+1,Right-Left,Step-1,{.009f,.068f,.074f});
   Rect(Left,Y,4,Step,Teal);
   Rect(Right-4,Y,4,Step,Sodium);
  }
  Label(Left+20,Mid,FString::Printf(TEXT("%02d"),I+1),18,Selected?Sodium:Muted);
  Label(Left+83,Mid,Names[I],23,Selected?Teal:Paper);
  if(I==BackRow){Label(ValueX,Mid,"ESC",20,Muted,true);continue;}
  FString Value;
  float Level=-1;
  if(I==0)Value=Quality[Game.Quality];
  else if(I==1)Value=FString::FromInt(Game.Budget);
  else if(I<7){
   Value=FString::Printf(TEXT("%d%%"),Game.Vol[I-2]);
   Level=FMath::Clamp(Game.Vol[I-2]*.01f,0.f,1.f);
  }else if(I==7){
   Value=Game.DisplayLabel();
   Label(478,Mid,Game.OutputLabel7(),16,Selected?Teal:Muted,false,TEXT("Metro"),205);
  }
  else if(I==8)Value=FString::Printf(TEXT("%d DEG"),int(Game.FirstFov));
  else if(I==9)Value=Game.PerspectiveKey().ToString();
  else if(I==10)Value=Game.MusicPick10?Game.TrackTitle10():FString(TEXT("ALL TRACKS"));
  else if(I==SizeRow){
   Value=FString::Printf(TEXT("%d%%"),Game.ReticleSize);
   Level=float(Game.ReticleSize-MinSize)/(MaxSize-MinSize);
  }else{
   Value=FString::Printf(TEXT("%d%%"),Game.ReticleOpacity);
   Level=float(Game.ReticleOpacity-MinOpacity)/(MaxOpacity-MinOpacity);
  }
  if(Level>=0){
   Rect(510,Mid-2,155,4,Hairline);
   if(Level>0)Rect(510,Mid-2,155*Level,4,Selected?Teal:Muted);
   if(Selected)for(int32 J=0;J<=4;++J)Rect(509+38.75f*J,Mid+8,2,3,Muted);
   Rect(508+155*Level,Mid-7,4,14,Selected?Sodium:Paper);
  }
  Label(ValueX-110,Mid,"<",24,Selected?Sodium:Muted,true);
  Label(ValueX,Mid,Value,23,Selected?Sodium:Paper,true,TEXT("Metro"),196);
  Label(ValueX+110,Mid,">",24,Selected?Sodium:Muted,true);
 }
 Rect(Left,Top+(BackRow+1)*Step,Right-Left,1,Hairline);
 if(Game.Row==7&&!Game.DisplayNotice.IsEmpty())Label(Left,930,Game.DisplayNotice,18,Sodium,false,TEXT("Metro"),Right-Left-12);
 else Label(Left,930,Notes5[FMath::Clamp(int(Game.Row),0,BackRow)],19,Paper);
 Rect(Left,951,Right-Left,1,Hairline);
 Label(Left,973,Game.Row==7?"LEFT / RIGHT   CHOOSE     IT APPLIES BY ITSELF     ESC   BACK":
   "W / S   SELECT     LEFT / RIGHT   ADJUST     ESC   BACK",20,Muted);

 // The preview shares the exact gameplay geometry and scaling.
 Rect(1130,817,708,207,Panel);
 Rect(1130,817,708,3,Teal);
 Label(1160,856,"RETICLE PREVIEW",20,Teal);
 Label(1512,856,FString::Printf(TEXT("SIZE %d%%   /   OPACITY %d%%"),int(Game.ReticleSize),int(Game.ReticleOpacity)),17,Muted);
 Rect(1150,877,666,1,Hairline);
 for(int32 I=1;I<4;++I)Rect(1137+I*173,890,1,110,Hairline);
 static const TCHAR* Tools[]={TEXT("STONE"),TEXT("ARC BOW"),TEXT("SLINGSHOT"),TEXT("BOOMERANG")};
 for(int32 I=0;I<4;++I){
  const float X=1224+I*173;
  Reticle(At(X,933),I,Game.ReticleSize*.01f,Game.ReticleOpacity*.01f,0,1);
  Label(X,994,Tools[I],18,Paper,true);
 }
 if(const int32 Seconds=Game.DisplaySeconds()){
  Dim(.78f);
  Rect(492,375,936,330,Panel);
  Rect(492,375,936,4,Sodium);
  Label(960,459,"KEEP RENDER RESOLUTION?",41,Paper,true);
  Label(960,544,FString::Printf(TEXT("PREVIEW   /   %s   /   REVERTING IN %d S"),*Game.DisplayLabel(),Seconds),28,Teal,true);
  Label(960,635,"ENTER   OR   CLICK   TO KEEP       ESC   REVERT",23,Paper,true);
 }
}

class SRainOverlay final : public SLeafWidget
{
 TWeakObjectPtr<AZeroRunner> Runner;
 RainInk::FPath Path;
public:
 SLATE_BEGIN_ARGS(SRainOverlay){}
 SLATE_END_ARGS()
 void Construct(const FArguments&){
  SetVisibility(EVisibility::HitTestInvisible);
  ForceVolatile(true);
 }
 void Update(AZeroRunner* Game){
  Runner=Game;
  if(Game)Path.Update(*Game);
 }
 virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Elements,
                       int32 Layer,const FWidgetStyle&,bool) const override
 {
  const auto* G=Runner.Get();
  if(!G)return Layer;
  // Paint on the glass lies under every line of the interface.
  if(G->Paint11)G->Paint11->Paint(Geo,Elements,Layer);
  if(!G->ShowRainHUD())return Layer;
  const FVector2f Size(Geo.GetLocalSize());
  const float Unit=FMath::Min(Size.X/1920.f,Size.Y/1080.f);
  if(Unit<=0)return Layer;
  RainInk::FBrush Brush{Geo,Elements,Layer,Unit,1.f/Geo.GetAccumulatedLayoutTransform().GetScale()};
#if !UE_BUILD_SHIPPING
  if(G->PairInk5&&G->PairInk5->Request==G->Frame-1){
   auto& P5=*G->PairInk5;
   P5.Paint=G->Frame-1;
   P5.PaintEngine=GFrameCounter;
   P5.Dpi=Geo.GetAccumulatedLayoutTransform().GetScale();
   P5.Unit=Unit;
   P5.Local=Size;
  }
#endif
  if(G->Screen==EScreen::Options)Brush.Settings(*G);
  else if(G->Sheet11(G->Screen)){if(G->Pages11)G->Pages11->Paint(*G,Geo,Elements,Brush.Layer);}
  else{
   const float Opacity=G->ReticleOpacity*.01f;
   if(G->Charging)Brush.Trajectory(Path,Opacity);
   Brush.Reticle(Size*.5f,G->Tool,G->ReticleSize*.01f,Opacity,G->Charging?G->Power:0,G->Clock-G->LastReticleHit);
  }
  return Brush.Layer;
 }
};

void AZeroHud::AttachRainHUD()
{
 if(!RainOverlay){
  auto* Viewport=GetWorld()->GetGameViewport();
  if(!Viewport)return;
  RainViewport=Viewport;
  RainOverlay=SNew(SRainOverlay);
  Viewport->AddViewportWidgetContent(RainOverlay.ToSharedRef(),5);
 }
 RainOverlay->Update(Cast<AZeroRunner>(GetOwningPawn()));
}

void AZeroHud::EndPlay(const EEndPlayReason::Type Reason)
{
 if(RainViewport.IsValid()&&RainOverlay)RainViewport->RemoveViewportWidgetContent(RainOverlay.ToSharedRef());
 RainOverlay.Reset();
 RainViewport.Reset();
 Super::EndPlay(Reason);
}
