#include "Zero.h"
#include "Replay10.h"
#include "Duel8.h"
#include "Echo11.h"
#include "BlackBox13.h"
#include "Recall13.h"
#include "RainTitle.h"
#include "MediaTexture.h"
#include "Components/WidgetComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

// The station is still the only menu. Reuse its live Slate render target on
// top of the movie, projected by the same view as HitTitle's world plane.
// Canvas interpolates UVs affinely, so split the perspective quad into strips.
static void DrawTitleBackdrop6(AZeroHud& HUD,UCanvas& Surface,AZeroRunner& Game,float X,float Y,float Scale)
{
 auto* Panel=Game.TitlePanel.Get();
 auto* Sign=Panel&&Panel->IsVisible()?Panel->GetRenderTarget():nullptr;
 if(!Sign||!Sign->GetResource())return; // Leave the live menu intact.
 const FVector2D Size=Panel->GetCurrentDrawSize(),Pivot=Panel->GetPivot();
 if(Size.X<=0.||Size.Y<=0.)return;
 auto Project=[&](double U,double V){
  const FVector Local(0.,(Pivot.X-U)*Size.X,(Pivot.Y-V)*Size.Y);
  return FVector2D(Surface.Project(Panel->GetComponentTransform().TransformPosition(Local)));
 };
 constexpr int32 Steps=16;
 TArray<FCanvasUVTri> Triangles;
 Triangles.Reserve(2*Steps);
 auto Face=[&](FVector2D A,FVector2D B,FVector2D C,FVector2D UVa,FVector2D UVb,FVector2D UVc){
  FCanvasUVTri& T=Triangles.AddDefaulted_GetRef();
  T.V0_Pos=A;T.V1_Pos=B;T.V2_Pos=C;
  T.V0_UV=UVa;T.V1_UV=UVb;T.V2_UV=UVc;
 };
 FVector2D Top=Project(0,0),Bottom=Project(0,1);
 FBox2D Bounds(ForceInit);
 Bounds+=Top;Bounds+=Bottom;
 for(int32 I=1;I<=Steps;++I){
  const double L=double(I-1)/Steps,R=double(I)/Steps;
  const FVector2D NextTop=Project(R,0),NextBottom=Project(R,1);
  Face(Top,NextTop,Bottom,{L,0},{R,0},{L,1});
  Face(Bottom,NextTop,NextBottom,{L,1},{R,0},{R,1});
  Top=NextTop;Bottom=NextBottom;
  Bounds+=Top;Bounds+=Bottom;
 }
 const float Fade=Game.ClipAlpha5;
 const float W=Surface.SizeX,H=Surface.SizeY;
 const FLinearColor Bars(0,0,0,Fade);
 if(X>0.f){HUD.DrawRect(Bars,0,0,X,H);HUD.DrawRect(Bars,W-X,0,X,H);}
 if(Y>0.f){HUD.DrawRect(Bars,0,0,W,Y);HUD.DrawRect(Bars,0,H-Y,W,Y);}
 HUD.DrawTexture(Game.ClipTexture5.Get(),X,Y,1920*Scale,1080*Scale,0,0,1,1,{1,1,1,Fade},BLEND_Translucent);
 // The gradient extends past the opaque menu plate into bright movie frames.
 for(int32 I=1;I<=12;++I){
  const double Pad=I*2.5*Scale;
  HUD.DrawRect({.001f,.004f,.008f,.052f*Fade},Bounds.Min.X-Pad,Bounds.Min.Y-Pad,
               Bounds.GetSize().X+2.*Pad,Bounds.GetSize().Y+2.*Pad);
 }
 FCanvasTriangleItem Twin(Triangles,Sign->GetResource());
 Twin.BlendMode=SE_BLEND_Translucent;
 Twin.SetColor({1,1,1,FMath::Min(1.f,Fade*6.f)});
 Surface.DrawItem(Twin);
 Game.ClipDrawn5=true;
}

void AZeroHud::DrawHUD()
{
 Super::DrawHUD();
 auto* G=Cast<AZeroRunner>(GetOwningPawn());
 if(!G||!Canvas)return;
 AttachRainHUD();
 const float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1920.f,H/1080.f),X=W*.5f-960*S,Y=H*.5f-540*S;
 FLinearColor A(1,.176f,.039f),F(.89f,.934f,.91f),C(.145f,.89f,1),M(.48f,.61f,.65f),K(.006f,.012f,.016f,.91f);
 auto Rect=[&](float x,float y,float w,float h,FLinearColor Col){DrawRect(Col,X+x*S,Y+y*S,w*S,h*S);};
 auto Line=[&](float x,float y,float a,float b,FLinearColor Col,float Size=2){DrawLine(X+x*S,Y+y*S,X+a*S,Y+b*S,Col,FMath::Max(1.f,Size*S));};
 const FString Version=ANSI_TO_TCHAR(UE_STRINGIZE(RAIN_VERSION));
 auto PrintTitle=[&](FName Face,FString T,float x,float y,float Size,FLinearColor Col,int Align=0,float Turn=0.f,float Span=0.f,float Limit5=0.f){
  if(!G->TitleBook||Col.A<.001f)return;
  FSlateFontInfo Info(G->TitleBook->Type,FMath::Max(1,FMath::RoundToInt(Size*S*.75f)),Face);
  const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
  const FVector2D Extent=Measure->Measure(T,Info);
  // Span sets an exact title width. A label limit only reduces oversize
  // lines after the live font has been rounded at the display resolution.
  const float Natural5=FMath::Max(1.f,float(Extent.X));
  const float Stretch=Span>0.f?Span*S/Natural5:Limit5>0.f?FMath::Min(1.f,Limit5*S/Natural5):1.f;
  FCanvasTextItem Item(FVector2D(-.5*Align*Extent.X*Stretch,0),FText::FromString(T),Info,Col);
  Item.Scale=FVector2D(Stretch,1.);
  Item.EnableShadow(FLinearColor(0,0,0,.64f*Col.A),FVector2D(0,2*S));
  Canvas->Canvas->PushRelativeTransform(FRotationTranslationMatrix(FRotator(0,Turn,0),FVector(X+x*S,Y+y*S,0)));
  Canvas->DrawItem(Item);
  Canvas->Canvas->PopTransform();
 };
 auto Text=[&](FString T,float x,float y,float Size,FLinearColor Col,int Align=0,float Limit5=0.f){
  if(G->TitleBook){
   const FName Face=G->Screen==EScreen::Run?FName(TEXT("Metro")):G->TitleBook->Directions[0].Menu;
   PrintTitle(Face,T,x,y-3,Size*.92f,Col,Align,0,0,Limit5);return;
  }
  if(!G->Glyphs)return;
  #include "Metrics36.inl"
  float Unit=Size*S/111.f;
  float Width=0;
  for(TCHAR Ch:T)Width+=(Advances[FMath::Clamp(int(Ch)-32,0,95)]+2)*Unit;
  if(Limit5>0.f&&Width>Limit5*S){
   Unit*=Limit5*S/Width;
   Width=Limit5*S;
  }
  float Left=X+x*S-Width*Align*.5f,Top=Y+y*S;
  for(TCHAR Ch:T){
   int N=FMath::Clamp(int(Ch)-32,0,95);
   if(N!=0)DrawTexture(G->Glyphs,Left-6*Unit,Top,128*Unit,128*Unit,(N%16)/16.f,(N/16)/8.f,1/16.f,1/8.f,Col);
   Left+=(Advances[N]+2)*Unit;
  }
 };
 auto Arc=[&](float x,float y,float r,float start,float end,FLinearColor Tint,float Thick){
  int N=FMath::Max(1,FMath::CeilToInt((end-start)/4));
  for(int j=0;j<N;j++){
   float a=FMath::DegreesToRadians(start+(end-start)*j/N),b=FMath::DegreesToRadians(start+(end-start)*(j+1)/N);
   Line(x+r*cos(a),y+r*sin(a),x+r*cos(b),y+r*sin(b),Tint,Thick);
  }
 };
 auto Icon=[&](int i,float x,float y,float width,float angle,FLinearColor Col){
  if(!G->Inventory.IsValidIndex(i)||!G->Inventory[i])return;
  const float x0=X+(x-width*.5f)*S,y0=Y+(y-width*.375f)*S;
  const FVector2D Pivot(.5,.5);
  DrawTexture(G->Inventory[i],x0+3*S,y0+5*S,width*S,width*.75f*S,0,0,1,1,{0,0,0,Col.A*.78f},BLEND_Translucent,1,false,angle,Pivot);
  DrawTexture(G->Inventory[i],x0,y0,width*S,width*.75f*S,0,0,1,1,Col,BLEND_Translucent,1,false,angle,Pivot);
 };
 FString Names[]={"STONE","ARC BOW","SLINGSHOT","BOOMERANG"};
 EScreen Page=G->Screen;
 if(G->ReviewImpact&&(G->Demo||G->Capture))return;
#if !UE_BUILD_SHIPPING
 if(static const bool Plain12=FParse::Param(FCommandLine::Get(),TEXT("ZeroPlain12"));Plain12&&G->Capture)return;
#endif
 if(G->Capture&&G->Reel42=="FaceB1")return;
 const bool After=Page==EScreen::Results&&G->Crushed;
#include "KillHud10.inl"
 if(G->Finale5.Active&&(G->Finale5.Nonlethal||G->Finale5.Age<3.26f))return;
 if(After&&G->ImpactAge<1.42f)return;
 auto Art36=[&](UTexture2D* T,float x,float y,float w,float h,FLinearColor Tint=FLinearColor::White){
  if(T)DrawTexture(T,X+x*S,Y+y*S,w*S,h*S,.001f,.003f,.998f,.994f,Tint);
 };
 auto Dim=[&](float opacity){DrawRect({.001f,.002f,.004f,opacity},0,0,W,H);};
 if(Page==EScreen::Title&&G->TitleBook){
  const auto& D=G->TitleBook->Directions[0];
  const FString Caption=FString(TEXT("Rainfall  ")) + Version;
  if(G->Opening36()){
   const float T=G->Intro36;
   const float Reveal=FMath::SmoothStep(1.9f,2.86f,T);
   Dim(.08f+.34f*Reveal);
   DrawRect({0,0,0,1},0,0,W,Y+125*S);
   DrawRect({0,0,0,1},0,Y+955*S,W,Y+125*S);
   PrintTitle(D.Word,"CHAOS ZERO",960,391,183,D.Ink.CopyWithNewOpacity(Reveal),1,0,975+49*Reveal);
   PrintTitle("Serif",Caption,960,618,53,D.Ink.CopyWithNewOpacity(FMath::SmoothStep(2.95f,3.49f,T)),1);
   PrintTitle(D.Menu,"SPACE    SKIP",1814,984,25,M,2);
   Dim(FMath::Max(1-FMath::SmoothStep(0.f,.76f,T),FMath::SmoothStep(4.76f,5.59f,T)));
   return;
  }
  const float Alpha=FMath::SmoothStep(.57f,.91f,G->MenuIn36);
  const float Shift=FMath::Cos(G->MenuSeconds*UE_PI/14.);
  Dim(.028f+.97f*(1-FMath::SmoothStep(0.f,.52f,G->MenuIn36)));
  if(Alpha<.001f)return;
  if(G->ClipTexture5&&G->ClipAlpha5>0.f)DrawTitleBackdrop6(*this,*Canvas,*G,X,Y,S);
  FLinearColor White=D.Ink.CopyWithNewOpacity(Alpha),Neon=D.Accent.CopyWithNewOpacity(Alpha);
  {
   // Negative-space stencil on the edge, leaving the wet street visible through the counters.
   for(int i=0;i<36;i++)Rect(i*10,0,10,1080,{.001f,.005f,.007f,Alpha*.44f*(1-i/36.f)});
   // Retain the stencil's negative bearing and its 5-unit idle drift.
   // Shift the entire lockup clear of the edge, including on 16:9.
   PrintTitle(D.Word,"CHAOS ZERO",-12+Shift*5,976-9*Shift,202,White,0,-90,861);
   Rect(205,94,267,126,{.004f,.01f,.015f,.86f*Alpha});
   Rect(209,110,3,56,Neon);
   PrintTitle("Serif",Caption,234,106,46,White,0,0,0,218);
   PrintTitle(D.Menu,"SHINONOME",239,175,20,Neon);
   Rect(367,177,84,25,FLinearColor(A.R,A.G,A.B,.92f*Alpha));
   PrintTitle("Head",TEXT("BETA 1"),409,169,22,{.004f,.008f,.012f,Alpha},1);
  }
  const float HintX=493.f,HintY=106.f;
  const int32 Stop11=G->Row+(G->Rival8?0:2);
  const bool Pick8=Stop11==AZeroRunner::StopEcho||Stop11==AZeroRunner::StopDuel;
  Rect(HintX,HintY,Pick8?836:518,59,{.002f,.005f,.007f,.86f*Alpha});
  if(Pick8){
   Rect(HintX+520,HintY+23,7,7,Neon);
   PrintTitle(D.Menu,"LEFT / RIGHT   RIVAL",HintX+546,HintY+15,22,White);
  }
  PrintTitle(D.Menu,"F   FREE ROAM",HintX+24,HintY+15,22,White);
  Rect(HintX+241,HintY+23,7,7,Neon);
  PrintTitle(D.Menu,"ENTER   CONFIRM",HintX+287,HintY+15,22,White);
  // The track that plays now, under the hint line. M moves on to the next.
  const FString Now10=TEXT("M   MUSIC     ")+G->TrackTitle10();
  Rect(HintX,HintY+63,518,46,{.002f,.005f,.007f,.78f*Alpha});
  for(int i=0;i<4;++i){
   const float Beat=8.f+11.f*FMath::Abs(FMath::Sin(float(G->MenuSeconds)*(2.1f+.7f*i)+i*1.3f));
   Rect(HintX+462+9*i,HintY+97-Beat,5,Beat,Neon);
  }
  PrintTitle(D.Menu,Now10,HintX+24,HintY+73,20,White,0,0,0,424);
  if(BlackBox13::Broken()){
   // R13. The last session has no last line. Nothing is sent, the player decides.
   Rect(205,862,900,92,{.002f,.005f,.007f,.88f*Alpha});
   Rect(209,868,3,80,A.CopyWithNewOpacity(Alpha));
   PrintTitle("Body",TEXT("Last time the game broke off. The black box has kept the last seconds."),234,870,26,White,0,0,0,850);
   PrintTitle(D.Menu,"B   SHOW THE FILE",234,913,20,A.CopyWithNewOpacity(Alpha));
   PrintTitle(D.Menu,"X   HIDE",500,913,20,White);
  }
  if(G->DisplayNotice.IsEmpty()){
   // One line about the stop under the hand.
   static const TCHAR* About[]={TEXT("Time turns three times. Your shadow repeats you, the first death is only a vision."),
    TEXT("Best of three rounds. Bring the city down on AXIOM."),TEXT("Alone against the city, for the highest score."),
    TEXT("Blueprint of the district: every building and where it falls."),TEXT("How the game works, in six moving pictures."),
    TEXT("Graphics, sound, resolution, keys and reticle."),TEXT("Leave the district.")};
   // At the foot of the picture, clear of the sign and of Nova.
   Rect(205,966,900,54,{.002f,.005f,.007f,.80f*Alpha});
   Rect(209,972,3,42,Neon);
   PrintTitle("Body",About[FMath::Clamp(Stop11,0,6)],234,975,27,White,0,0,0,850);
  }else{
   Rect(HintX,HintY+113,828,51,{.002f,.005f,.007f,.9f*Alpha});
   PrintTitle(D.Menu,G->DisplayNotice,HintX+24,HintY+124,21,White,0,0,0,780);
  }
  return;
 }
 if(G->Sheet11(Page))return; // Drawn by the viewport Slate widget.
 if(Page!=EScreen::Run){
  const bool Title=Page==EScreen::Title;
  Dim(After?.03f:Title?.06f:.38f);
  if(G->Veil36)DrawTexture(G->Veil36,0,0,X+S*1370,H,.002f,.25f,.996f,.5f,{.003f,.008f,.012f,1});
  Art36(G->Mark36,127,78,39,39,A);
  Text("SHINONOME",185,86,24,F);
  Rect(353,90,1,19,M);
  PrintTitle("Serif",FString(TEXT("Rainfall  "))+Version,379,69,37,F);
  // R13. The public name of this version, so that a tester can say which one was played.
  Rect(569,88,104,25,A.CopyWithNewOpacity(.92f));
  PrintTitle("Head",TEXT("BETA 1"),621,80,23,{.004f,.008f,.012f,1.f},1);
  FString Rows[6];
  if(Page==EScreen::Pause){
   Text("PAUSED",124,255,105,F);
   if(G->Versus8&&G->Duel8&&G->Echo11&&G->Echo11->On)Text(FString::Printf(TEXT("ECHO     /     TURN   %d   OF   %d"),G->Echo11->Turn+1,FEcho11::Turns),132,402,26,A);
   else if(G->Versus8&&G->Duel8)Text(FString::Printf(TEXT("ROUND   %d     /     YOU   %d  :  %d   AXIOM"),G->Duel8->Round,G->Duel8->Wins[0],G->Duel8->Wins[1]),132,402,26,A);
   else Text(FString::Printf(TEXT("SEED   %05d     /     SCORE   %06d"),G->Seed,G->Score),132,402,26,A);
   Rows[0]="RESUME";Rows[1]=G->Versus8?"RESTART MATCH":"REPLAY SEED";Rows[2]=G->Versus8?"NEW DISTRICT":"NEW SEED";Rows[3]="SETTINGS";Rows[4]="HELP";Rows[5]="MAIN MENU";
  }else{
   if(G->Versus8&&G->Duel8){
    const auto& Match8=*G->Duel8;
    const FLinearColor Ice8(.30f,.80f,1.f);
    const bool Echo11=G->Echo11&&G->Echo11->On;
    Text(Match8.Verdict,130,193,40,Match8.Winner==0?A:Match8.Winner==1?Ice8:F,0,900);
    if(Echo11){
     Text(Match8.Winner==0?TEXT("YOU LIVE"):Match8.Winner==1?TEXT("AXIOM LIVES"):TEXT("NOBODY WINS"),123,250,116,Match8.Winner==0?A:Match8.Winner==1?Ice8:F,0,900);
     Text(FString::Printf(TEXT("TURN %d OF %d     /     %d  %s OF YOUR PAST     /     %d  %s CHANGED"),G->Echo11->Turn+1,FEcho11::Turns,
      G->Echo11->Thrown[0],G->Echo11->Thrown[0]==1?TEXT("THROW"):TEXT("THROWS"),G->Echo11->Changed,G->Echo11->Changed==1?TEXT("FUTURE"):TEXT("FUTURES")),132,402,24,M,0,1150);
    }else{
    Text(FString::FromInt(Match8.Wins[0]),123,239,139,A);
    Text(":",246,239,139,M,1);
    Text(FString::FromInt(Match8.Wins[1]),286,239,139,Ice8);
    Text("YOU",132,402,24,M);Text("AXIOM",292,402,24,M);
    Text(FString::Printf(TEXT("ROUND %d     /     %02d  TOWERS     /     %d  HITS LANDED"),Match8.Round,G->Towers,Match8.Landed),430,402,24,M);
    }
    if(!Match8.Lesson.IsEmpty())Text(Match8.Lesson,132,448,21,Ice8);
    Rows[0]=Echo11||Match8.Decided()?TEXT("NEW MATCH"):Match8.Winner==INDEX_NONE?TEXT("REPLAY ROUND"):TEXT("NEXT ROUND");
    Rows[1]=FString(TEXT("RIVAL   "))+FDuel8::LevelName(G->RivalLevel8);
    Rows[2]="MAIN MENU";
   }else{
   const bool Buried13=G->Crushed||(G->Recall13&&G->Recall13->Holds&&G->Recall13->Buried);
   Text(Buried13?"CRUSHED BY DEBRIS":"ROUND COMPLETE",130,193,40,A);
   Text(FString::Printf(TEXT("%06d"),G->Score),123,239,139,F);
   Text(FString::Printf(TEXT("%02d  TOWERS     /     %02d  PROPS     /     x%d  BEST CHAIN"),G->Towers,G->PropsBroken,G->Peak),132,402,26,M);
   if(Buried13)Text("KEEP YOUR DISTANCE     /     R   RETRY",132,448,21,A);
   Rows[0]="REPLAY SEED";Rows[1]="NEW SEED";Rows[2]="MAIN MENU";
   if(G->Rows()==4){Rows[2]=G->Recall13->Done?"FROM THE AIR AGAIN":"SEE IT FROM THE AIR";Rows[3]="MAIN MENU";}
   }
  }
  for(int i=0;i<G->Rows();i++){
   const float y=490+68*i;
   const bool Sel=G->Row==i;
   const float Move=Sel?FMath::SmoothStep(0.f,.16f,G->RowAge36):0;
   const float Len=524;
   Rect(130,y+1,Len,1,{.6f,.75f,.78f,.18f});
   if(Sel){
    Art36(G->Veil36,130,y+1,Len*(.77f+.23f*Move),66,{.94f,.212f,.043f,.22f});
    Rect(130,y+1,63+62*Move,3,A);
   }
   Text(FString::Printf(TEXT("%02d"),i+1),148,y+22,22,Sel?A:M);
   Text(Rows[i],205+9*Move,y+14,38,Sel?F:M);
   if(Sel){
    const float Right=607+10*Move;
    Line(Right-24,y+33,Right,y+33,A,2);
    Line(Right-9,y+24,Right,y+33,A,2);
    Line(Right-9,y+42,Right,y+33,A,2);
   }
  }
  if(Title&&!G->DisplayNotice.IsEmpty()){
   Rect(124,896,1400,43,K);
   Text(G->DisplayNotice,136,903,22,C);
  }
  Text(FString(TEXT("W / S   SELECT          ENTER   CONFIRM          M   MUSIC   /   "))+G->TrackTitle10(),131,962,24,M,0,1100);
  return;
 }
 if(G->Entry36<1.f)Dim(.95f*(1.f-FMath::SmoothStep(0.f,1.f,G->Entry36)));
 if(G->Versus8&&G->Duel8&&G->Rival8){
#include "DuelHud8.inl"
 }
 if(G->Inspect||(G->Clean&&!G->Wheel)||G->GripReview)return;
 if(G->InDanger()){
  Rect(774,70,372,50,K);
  Rect(774,70,5,50,A);
  Text("FALLING DEBRIS / MOVE",960,80,26,A,1,338);
 }
 if(G->Chase>.14f)return;
 const auto Ink=FLinearColor(.003f,.008f,.012f,.82f);
 if(!G->Versus8){
 Art36(G->Veil36,69,63,464,82,{.002f,.007f,.012f,.96f});
 Art36(G->Mark36,88,82,42,42,A);
 Text(FString::Printf(TEXT("%06d"),G->Score),151,74,54,F);
 if(G->Combo>1){
  Rect(69,148,266,57,Ink);
  Text(FString::Printf(TEXT("x%d  CHAIN"),G->Combo),91,157,32,A,0,222);
  Rect(91,197,G->Chain*75,3,A);
 }
 Rect(1506,63,340,68,Ink);
 Text(FString::Printf(TEXT("%02d   TOWERS"),G->Towers),1526,83,24,G->ShowTime>0?A:F,0,146);
 Rect(1682,85,1,21,M);
 Text(FString::Printf(TEXT("%02d   PROPS"),G->PropsBroken),1826,83,24,M,2,134);
 if(G->ShowTime>0){
  Rect(1506,134,340,46,Ink);
  Text("DISTRICT COLLAPSE  +1400",1826,144,23,A,2,300);
 }
 }
 if(G->Follow&&!G->Versus8){
  Rect(69,208,266,40,Ink);
  Text("FLIGHT CAM    ON",91,215,21,A,0,222);
 }
 const float Swap=G->Charging?0.f:FMath::Clamp(G->Swap,0.f,1.f);
 const bool Outgoing=Swap>.58f;
 const int Item=Outgoing?G->StowedTool:G->Tool;
 const float Alpha=FMath::SmoothStep(0.f,1.f,Outgoing?(Swap-.58f)/.42f:1.f-Swap/.58f);
 if(G->InFirst()&&(Item>0||G->Item44>0)&&!G->Wheel){
  #include "GripHud5.inl"
 }else{
 Art36(G->Veil36,68,893,567,120,{.002f,.006f,.008f,.96f});
 Rect(68,893,64,3,A);
 Icon(Item,145+(1-Alpha)*(Outgoing?-23:23),950,136,(1-Alpha)*(Outgoing?-14:18),{1,1,1,Alpha});
 Text(Names[Item],226,907,30,{F.R,F.G,F.B,Alpha});
 Text("TAB",228,959,20,M);
 for(int i=0;i<4;i++){
  const float X0=283+i*33;
  Text(FString::FromInt(i+1),X0+9,957,21,Item==i?A:M,1);
  Rect(X0,985,19,Item==i?3:1,Item==i?A:M);
 }
 Rect(1594,921,250,90,Ink);
 Text(G->Free?"FREE ROAM":G->Versus8?"LOADED":"REMAINING",1614,935,22,M);
 Text(G->Free?FString("++"):FString::Printf(TEXT("%02d"),G->Ammo),1824,926,40,A,2);
 Text(G->PerspectiveKey().ToString()+(G->InFirst()?" / FIRST PERSON":" / THIRD PERSON"),1614,974,21,F,0,210);
 if(G->Charging||G->Ammo==0){
  Rect(738,940,444,72,Ink);
  Text(G->Ammo==0?G->Versus8?"RELOADING":"SETTLING":"RELEASE   LAUNCH     RMB   CANCEL",960,951,21,F,1,404);
  Rect(758,988,404,5,M);Rect(758,988,404*G->Power,5,A);
 }else if(G->Ammo==G->Budget&&!G->Wheel){
  Rect(647,1008,626,49,Ink);
  Text("LMB CHARGE   SPACE JUMP   C FLIGHT CAM   ALT ORBIT",960,1019,21,F,1,586);
 }
 }
 if(G->Wheel){
  DrawRect({.002f,.005f,.009f,.57f},0,0,W,H);
  for(int i=0;i<4;i++){
   int q[]={2,3,1,0};float Start=90*q[i]+1.5; bool Sel=G->Hover==i;
   if(G->Sector)DrawTexture(G->Sector,X+725*S,Y+305*S,470*S,470*S,0,0,1,1,Sel?FLinearColor(.18f,.056f,.009f,.95f):K,BLEND_Translucent,1,false,q[i]*90.f,{.5,.5});
   Arc(960,540,238,Start,Start+87,Sel?A:M,Sel?7:2);
   float x=960+(i%2?108:-108),y=540+(i>1?93:-112);
   Icon(i,x,y-4,Sel?137:118,Sel?2.f*FMath::Sin(G->Clock*3.7f):0,Sel?FLinearColor::White:FLinearColor(.7f,.77f,.81f,.83f));
   Text(Names[i],x,y+48,18,Sel?A:F,1);
  }
  for(int j=0;j<80;j++)Arc(960,540,254,j*4.5,j*4.5+1.4,j%10?M:A,j%10?2:8);
  for(int y=-57;y<=57;y++){float w=FMath::Sqrt(float(57*57-y*y));Rect(960-w,540+y,2*w,1.25f,K);}
  Arc(960,540,61,0,360,M,1.5);Text(FString::Printf(TEXT("0%d"),G->Hover+1),960,518,40,A,1);
  Text("RELEASE TAB TO EQUIP",960,837,25,F,1);
 }
}
