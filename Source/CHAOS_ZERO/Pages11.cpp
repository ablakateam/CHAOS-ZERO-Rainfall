#include "Pages11.h"
#include "Zero.h"
#include "Duel8.h"
#include "Echo11.h"
#include "RainTitle.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace Pages11
{
const FLinearColor Ink(.002f,.006f,.010f),Teal(.26f,.98f,.95f),Sodium(1.f,.43f,.085f),Paper(.98f,.98f,.92f),Muted(.46f,.65f,.67f);
const FLinearColor Me(1.f,.30f,.055f),Foe(.24f,.74f,1.f),Doom(1.f,.05f,.035f);
// The blueprint has its own colours: chalk on Prussian blue.
const FLinearColor Blue(.0045f,.026f,.072f),Chalk(.60f,.82f,1.f),Faint(.10f,.26f,.46f);
constexpr float MapX=560.f,MapY=556.f,MapK=.0772f,MapHalf=440.f;
constexpr double Side=575.,Deep=1128.; // Half the front and the depth of a building.
// The danger zone of a building hit from the street, the same figures as AZeroRunner::Spill10.
constexpr double Spill=1900.,Spread=740.,Corner=620.;
constexpr float TabX=90.f,TabY=158.f,TabW=286.f,TabH=52.f;

struct FLine {const TCHAR* E;const TCHAR* R;};

// Everything is laid out on 1920 x 1080 and scaled like the rest of the interface.
struct FSheet
{
 const FGeometry& Geo;
 FSlateWindowElementList& Out;
 int32& Layer;
 UFont* Type=nullptr;
 bool Russian=false;
 float Unit=1.f,Pixel=1.f;
 FVector2f Origin=FVector2f::ZeroVector;
 FVector2f At(float X,float Y) const {return Origin+FVector2f(X,Y)*Unit;}
 FString Say(const FLine& L) const {return Russian?L.R:L.E;}
 void Flood(FLinearColor C)
 {
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
 }
 void Box(float X,float Y,float W,float H,FLinearColor C)
 {
  if(C.A<.003f||W<=0.f||H<=0.f)return;
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(W,H)*Unit,FSlateLayoutTransform(At(X,Y))),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
 }
 void Path(TArray<FVector2f> P,FLinearColor C,float Width=2.f)
 {
  if(P.Num()<2||C.A<.003f)return;
  for(auto& V:P)V=At(V.X,V.Y);
  // MakeLines takes the thickness in device pixels.
  FSlateDrawElement::MakeLines(Out,++Layer,Geo.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,C,true,FMath::Max(1.f,Width*Unit/Pixel));
 }
 void Line(float X,float Y,float A,float B,FLinearColor C,float Width=2.f){Path({{X,Y},{A,B}},C,Width);}
 void Dashes(float X,float Y,float A,float B,FLinearColor C,float Width=2.f,float Mark=12.f,float Gap=8.f,float Slide=0.f)
 {
  const FVector2f S(X,Y),D=FVector2f(A,B)-S;
  const float L=D.Size();
  if(L<1.f)return;
  const FVector2f N=D/L;
  for(float T=-FMath::Fmod(Slide,Mark+Gap);T<L;T+=Mark+Gap){
   const float U=FMath::Max(0.f,T),W=FMath::Min(L,T+Mark);
   if(W>U)Path({S+N*U,S+N*W},C,Width);
  }
 }
 void Frame(float X,float Y,float W,float H,FLinearColor C,float Width=2.f){Path({{X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},{X,Y}},C,Width);}
 void Disc(float X,float Y,float R,FLinearColor C)
 {
  static const FSlateRoundedBoxBrush Round(FLinearColor::White); // Half the height as radius at every size.
  if(C.A<.003f||R<=0.f)return;
  FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(2*R,2*R)*Unit,FSlateLayoutTransform(At(X-R,Y-R))),&Round,ESlateDrawEffect::None,C);
 }
 void Arc(float X,float Y,float R,float Start,float Sweep,FLinearColor C,float Width=2.f)
 {
  TArray<FVector2f> P;
  const int32 N=FMath::Max(3,FMath::CeilToInt(FMath::Abs(Sweep)/7.f));
  for(int32 I=0;I<=N;++I){
   const float A=FMath::DegreesToRadians(Start+Sweep*I/N);
   P.Add({X+R*FMath::Cos(A),Y+R*FMath::Sin(A)});
  }
  Path(MoveTemp(P),C,Width);
 }
 // A filled convex shape.
 void Fill(TArrayView<const FVector2f> P,FLinearColor C)
 {
  if(P.Num()<3||C.A<.003f)return;
  TArray<FSlateVertex> V;
  TArray<SlateIndex> Tri;
  const auto& Shape=Geo.GetAccumulatedRenderTransform();
  const FColor Tone=C.ToFColorSRGB();
  for(const auto& Q:P)V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Shape,At(Q.X,Q.Y),FVector2f(.5f,.5f),Tone));
  for(int32 I=2;I<P.Num();++I){Tri.Add(0);Tri.Add(I-1);Tri.Add(I);}
  const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"),FVector2f(1.f,1.f),1.f);
  FSlateDrawElement::MakeCustomVerts(Out,++Layer,Handle,V,Tri,nullptr,0,0,ESlateDrawEffect::None);
 }
 // Slanted lines inside an upright rectangle.
 void Hatch(float X,float Y,float W,float H,float Step,FLinearColor C,float Width=1.f,float Slide=0.f)
 {
  for(float D=FMath::Fmod(Slide,Step)-H;D<W;D+=Step){
   const float A=FMath::Max(D,0.f),B=FMath::Min(D+H,W);
   if(B>A)Line(X+A,Y+H-(A-D),X+B,Y+H-(B-D),C,Width);
  }
 }
 FSlateFontInfo Font(float Height,FName Face) const
 {
  const float Size=FMath::Max(1.f,Height*Unit*.75f);
  return Type?FSlateFontInfo(Type,Size,Face):FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(Size));
 }
 float Width(const FString& T,float Height,FName Face) const
 {
  return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T,Font(Height,Face)).X)/Unit;
 }
 // Y is the middle of the line. Align 0 left, 1 centre, 2 right.
 void Text(float X,float Y,const FString& T,float Height,FLinearColor C,int32 Align=0,FName Face=TEXT("Body"),float Limit=0.f)
 {
  if(T.IsEmpty()||C.A<.003f)return;
  const auto Info=Font(Height,Face);
  const FVector2f Size(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T,Info));
  const float Fit=Limit>0.f?FMath::Min(1.f,Limit*Unit/FMath::Max(1.f,Size.X)):1.f;
  const FVector2f P=At(X,Y)-FVector2f(Size.X*Fit*.5f*Align,Size.Y*Fit*.5f);
  FSlateDrawElement::MakeText(Out,++Layer,Geo.ToPaintGeometry(Geo.GetLocalSize(),FSlateLayoutTransform(Fit,P)),T,Info,ESlateDrawEffect::None,C);
 }
 // Wraps at words. Returns the middle of the line after the last.
 float Para(float X,float Y,const FString& T,float Height,FLinearColor C,float Wide,float Lead=1.32f,FName Face=TEXT("Body"))
 {
  TArray<FString> Words;
  T.ParseIntoArray(Words,TEXT(" "));
  FString Row;
  for(const auto& W:Words){
   const FString Next=Row.IsEmpty()?W:Row+TEXT(" ")+W;
   if(!Row.IsEmpty()&&Width(Next,Height,Face)>Wide){Text(X,Y,Row,Height,C,0,Face);Y+=Height*Lead;Row=W;}
   else Row=Next;
  }
  if(!Row.IsEmpty()){Text(X,Y,Row,Height,C,0,Face);Y+=Height*Lead;}
  return Y;
 }
 void Picture(const FSlateBrush& B,float X,float Y,float W,float H,FLinearColor C=FLinearColor::White)
 {
  if(B.GetResourceObject())FSlateDrawElement::MakeBox(Out,++Layer,Geo.ToPaintGeometry(FVector2f(W,H)*Unit,FSlateLayoutTransform(At(X,Y))),&B,ESlateDrawEffect::None,C);
 }
};
float Pass(float A,float B,float X){return FMath::SmoothStep(A,B,X);}

void Head(FSheet& S,const FLine& Title,const FLine& Note)
{
 S.Box(90,62,4,60,Sodium);
 S.Text(116,90,S.Say(Title),62,Paper,0,TEXT("Head"));
 S.Text(1830,78,TEXT("CHAOS ZERO"),24,Paper,2,TEXT("Stencil"));
 S.Text(1830,108,S.Say(Note),17,Teal,2,TEXT("Metro"));
}
void Foot(FSheet& S,const FString& Keys)
{
 S.Box(90,1022,1740,1,FLinearColor(.042f,.102f,.114f));
 S.Text(90,1046,Keys,20,Muted,0,TEXT("Body"));
 S.Text(1830,1046,S.Russian?TEXT("L   ENGLISH"):TEXT("L   РУССКИЙ"),20,Teal,2,TEXT("Body"));
}

// ---------------------------------------------------------------- the blueprint

FVector2f Plan(const FVector& P){return {MapX+float(P.X)*MapK,MapY+float(P.Y)*MapK};}
// Upright rectangle of a piece given in the space of its building.
FBox2f Foot2(const FBlockSection& B,double X0,double Y0,double X1,double Y1)
{
 FBox2f R(ForceInit);
 R+=Plan(B.P+B.R.RotateVector(FVector(X0,Y0,0.)));
 R+=Plan(B.P+B.R.RotateVector(FVector(X1,Y1,0.)));
 return R;
}
FVector Front(const FBlockSection& B){return B.R.RotateVector(FVector(0.,-1.,0.));}
int32 Floors(const FBlockSection& B){return FMath::RoundToInt((B.H-510.)/370.);}
const TCHAR* Tenant(const FBlockSection& B)
{
 if(!FMath::IsNearlyEqual(FMath::Abs(B.P.X),1340.,2.)||!FMath::IsNearlyEqual(FMath::Abs(B.P.Y),880.,2.))return nullptr;
 return B.P.X<0.?B.P.Y<0.?TEXT("ABLAKA"):TEXT("EBOXLAB"):B.P.Y<0.?TEXT("FORKTAG"):TEXT("SALONITY");
}

void Map(FSheet& S,const FPages11& Book,const AZeroRunner& G)
{
 const float T=Book.Age;
 S.Flood(Blue.CopyWithNewOpacity(.992f));
 // The sheet: a fine square every five metres, a strong one every twenty-five.
 const float L=MapX-MapHalf,U=MapY-MapHalf,Size=2.f*MapHalf,Cell=500.f*MapK;
 for(int32 I=-11;I<=11;++I){
  const float D=I*Cell;
  const FLinearColor C=Faint.CopyWithNewOpacity(I%5?.20f:.50f);
  S.Box(MapX+D,U,1.2f,Size,C);S.Box(L,MapY+D,Size,1.2f,C);
 }
 S.Frame(L,U,Size,Size,Chalk,2.4f);
 S.Frame(L-26,U-26,Size+52,Size+52,Chalk.CopyWithNewOpacity(.55f),1.4f);
 for(int32 I=0;I<8;++I){
  const float D=Size/8.f*(I+.5f);
  const FString N=FString::FromInt(I+1),A=FString::Chr(TCHAR('A'+I));
  S.Text(L+D,U-13,N,15,Chalk.CopyWithNewOpacity(.7f),1,TEXT("Metro"));S.Text(L+D,U+Size+13,N,15,Chalk.CopyWithNewOpacity(.7f),1,TEXT("Metro"));
  S.Text(L-13,U+D,A,15,Chalk.CopyWithNewOpacity(.7f),1,TEXT("Metro"));S.Text(L+Size+13,U+D,A,15,Chalk.CopyWithNewOpacity(.7f),1,TEXT("Metro"));
 }
 // Pavements, then the middle of the road.
 for(const auto& B:G.Paving){
  const FVector2f A=Plan(B.Min),C=Plan(B.Max);
  S.Box(A.X,A.Y,C.X-A.X,C.Y-A.Y,FLinearColor(.055f,.17f,.33f,.55f));
 }
 const float End=MapK*4900.f,Mid=MapK*800.f;
 for(float D:{-1.f,1.f}){
  S.Dashes(MapX+D*Mid,MapY,MapX+D*End,MapY,Chalk.CopyWithNewOpacity(.5f),1.4f,14,10);
  S.Dashes(MapX,MapY+D*Mid,MapX,MapY+D*End,Chalk.CopyWithNewOpacity(.5f),1.4f,14,10);
 }
 for(int32 I=-3;I<=3;++I)for(float D:{-1.f,1.f}){
  S.Box(MapX+I*7.f-2.f,MapY+D*62.f-8.f,3.4f,16,Chalk.CopyWithNewOpacity(.34f));
  S.Box(MapX+D*62.f-8.f,MapY+I*7.f-2.f,16,3.4f,Chalk.CopyWithNewOpacity(.34f));
 }
 const int32 Chosen=Book.Towers.IsValidIndex(G.Row)?Book.Towers[G.Row]:INDEX_NONE;
 // Where the chosen front comes down.
 if(G.City.IsValidIndex(Chosen)){
  const auto& B=G.City[Chosen];
  const double Tip=B.R.UnrotateVector(G.Corner8(Chosen)).X; // A corner building also leans over the crossing.
  const auto Z=Foot2(B,-Spread-(Tip<-.5?Corner:0.),-Spill,Spread+(Tip>.5?Corner:0.),0.);
  const float Grow=Pass(0.f,.35f,T);
  S.Box(Z.Min.X,Z.Min.Y,Z.GetSize().X,Z.GetSize().Y,Me.CopyWithNewOpacity(.16f*Grow));
  S.Hatch(Z.Min.X,Z.Min.Y,Z.GetSize().X,Z.GetSize().Y,13,Me.CopyWithNewOpacity(.85f*Grow),1.6f,T*9.f);
  S.Frame(Z.Min.X,Z.Min.Y,Z.GetSize().X,Z.GetSize().Y,Me.CopyWithNewOpacity(Grow),1.8f);
 }
 struct FPlate {FVector2f M;int32 I;bool Here;const TCHAR* Name;float Limit;};
 TArray<FPlate> Names;
 for(int32 I=0;I<Book.Towers.Num();++I){
  const auto& B=G.City[Book.Towers[I]];
  const auto R=Foot2(B,-Side,0.,Side,Deep);
  const FVector2f A=R.Min,D=R.GetSize(),M=R.GetCenter();
  const bool Here=Book.Towers[I]==Chosen;
  const FLinearColor Tone=Here?Me:Chalk;
  S.Box(A.X,A.Y,D.X,D.Y,Here?FLinearColor(.17f,.045f,.012f,1.f):FLinearColor(.009f,.052f,.125f,1.f));
  S.Hatch(A.X,A.Y,D.X,D.Y,11,Tone.CopyWithNewOpacity(Here?.30f:.14f),1.f);
  S.Frame(A.X,A.Y,D.X,D.Y,Tone,Here?2.8f:1.8f);
  // The heavy edge is the front. It falls that way.
  const FVector2f N{float(Front(B).X),float(Front(B).Y)};
  const FVector2f Lip=M+N*FVector2f(D.X*.5f,D.Y*.5f),Run(FMath::Abs(N.Y)*D.X*.5f,FMath::Abs(N.X)*D.Y*.5f);
  S.Line(Lip.X-Run.X,Lip.Y-Run.Y,Lip.X+Run.X,Lip.Y+Run.Y,Tone,5.f);
  // Neighbours share a wall on the plan. The number stands in the part that stays visible.
  FVector2f Free(0,0);
  for(int32 J=0;J<Book.Towers.Num();++J)if(J!=I){
   const auto Q=Foot2(G.City[Book.Towers[J]],-Side,0.,Side,Deep);
   const FVector2f Ov(FMath::Min(R.Max.X,Q.Max.X)-FMath::Max(R.Min.X,Q.Min.X),FMath::Min(R.Max.Y,Q.Max.Y)-FMath::Max(R.Min.Y,Q.Min.Y));
   if(Ov.X<=0.f||Ov.Y<=0.f)continue;
   if(Ov.X<Ov.Y)Free.X+=.5f*Ov.X*(Q.GetCenter().X>M.X?-1.f:1.f);else Free.Y+=.5f*Ov.Y*(Q.GetCenter().Y>M.Y?-1.f:1.f);
  }
  Names.Add({M+Free,I,Here,Tenant(B),D.X-2.f*FMath::Abs(Free.X)-10.f});
 }
 for(const auto& [M,I,Here,Name,Limit]:Names){
  S.Text(M.X,M.Y-(Name?10:0),FString::Printf(TEXT("%02d"),I+1),26,Here?Paper:Chalk,1,TEXT("Head"));
  if(Name)S.Text(M.X,M.Y+18,Name,15,Here?Paper:Chalk,1,TEXT("Head"),Limit);
 }
 // Overhead: bridges, and the four closed stations.
 for(const auto& B:G.City){
  if(B.Type==EBlockType::Span){
   const FVector2f A=Plan(B.P-FVector(200.,870.,0.)),C=Plan(B.P+FVector(200.,870.,0.));
   for(float X:{A.X,C.X})S.Dashes(X,A.Y,X,C.Y,Chalk.CopyWithNewOpacity(.9f),1.6f,7,5);
   S.Line(A.X,A.Y,C.X,C.Y,Chalk.CopyWithNewOpacity(.32f),1.2f);S.Line(C.X,A.Y,A.X,C.Y,Chalk.CopyWithNewOpacity(.32f),1.2f);
  }else if(B.Type==EBlockType::Gate){
   const bool Up=FMath::Abs(B.P.Y)>1.;
   const FVector2f P=Plan(B.P);
   const FVector2f H=Up?FVector2f(66,9):FVector2f(9,66);
   S.Box(P.X-H.X,P.Y-H.Y,2*H.X,2*H.Y,Chalk.CopyWithNewOpacity(.85f));
  }
 }
 const FLine Gates[]={{TEXT("NORTH STATION"),TEXT("СЕВЕРНАЯ СТАНЦИЯ")},{TEXT("SOUTH STATION"),TEXT("ЮЖНАЯ СТАНЦИЯ")}};
 S.Text(MapX,MapY-MapK*5090.f+22,S.Say(Gates[0]),15,Chalk,1,TEXT("Body"),118.f);
 S.Text(MapX,MapY+MapK*5090.f-22,S.Say(Gates[1]),15,Chalk,1,TEXT("Body"),118.f);
 const FLine Yard{TEXT("BACK YARD"),TEXT("ЗАДНИЙ ДВОР")},Avenue{TEXT("EAST LINE AVENUE"),TEXT("ПРОСПЕКТ ИСТ-ЛАЙН")};
 for(float X:{-1.f,1.f})for(float Y:{-1.f,1.f})S.Text(MapX+X*MapK*3030.f,MapY+Y*MapK*2630.f,S.Say(Yard),15,Chalk.CopyWithNewOpacity(.72f),1,TEXT("Body"));
 S.Text(MapX+MapK*2650.f,MapY-19,S.Say(Avenue),15,Chalk.CopyWithNewOpacity(.85f),1,TEXT("Body"));
 // Who starts where.
 const float Beat=.5f+.5f*FMath::Sin(Book.Total*3.2f);
 const FVector2f Start=Plan(G.Home),Rival=Plan(FVector(-350.,0.,0.));
 const auto Mark=[&](FVector2f P,FLinearColor C,const FLine& Name,float Turn){
  S.Arc(P.X,P.Y,12.f+9.f*Beat,0,360,C.CopyWithNewOpacity(.65f*(1.f-Beat)),2.f);
  S.Disc(P.X,P.Y,8.5f,C);
  const FVector2f Tip=P+FVector2f(Turn*25.f,0);
  S.Path({Tip+FVector2f(-Turn*8.f,-7),Tip,Tip+FVector2f(-Turn*8.f,7)},C,3.f);
  const float W=S.Width(S.Say(Name),20,TEXT("Head"))+16;
  S.Box(P.X-W*.5f,P.Y+18,W,26,Blue.CopyWithNewOpacity(.94f));
  S.Text(P.X,P.Y+31,S.Say(Name),20,C,1,TEXT("Head"));
 };
 Mark(Start,Me,{TEXT("YOU"),TEXT("ВЫ")},1.f);
 Mark(Rival,Foe,{TEXT("AXIOM"),TEXT("АКСИОМ")},-1.f);

 // ---- the right side: the building, the key, the stamp of the drawing
 const float X=1078.f,Wide=752.f;
 S.Box(X,62,4,60,Me);
 S.Text(X+24,90,S.Say({TEXT("DISTRICT MAP"),TEXT("КАРТА РАЙОНА")}),62,Paper,0,TEXT("Head"));
 S.Text(X+Wide,78,TEXT("CHAOS ZERO"),24,Paper,2,TEXT("Stencil"));
 S.Text(X+Wide,108,TEXT("SHINONOME   /   EAST LINE"),17,Chalk,2,TEXT("Metro"));
 S.Frame(X,146,Wide,392,Chalk.CopyWithNewOpacity(.6f),1.6f);
 if(G.City.IsValidIndex(Chosen)){
  const auto& B=G.City[Chosen];
  const FVector N=Front(B);
  S.Text(X+26,182,S.Say({TEXT("BUILDING"),TEXT("ЗДАНИЕ")}),22,Chalk,0,TEXT("Body"));
  S.Text(X+26,238,FString::Printf(TEXT("%02d"),G.Row+1),86,Me,0,TEXT("Head"));
  const auto Fact=[&](float Y,const FLine& Name,const FString& Value){
   S.Box(X+26,Y+19,300,1,Chalk.CopyWithNewOpacity(.28f));
   S.Text(X+26,Y,S.Say(Name),20,Chalk,0,TEXT("Body"));
   S.Text(X+326,Y,Value,24,Paper,2,TEXT("Head"),190);
  };
  Fact(320,{TEXT("FLOORS"),TEXT("ЭТАЖЕЙ")},FString::FromInt(Floors(B)));
  Fact(362,{TEXT("HEIGHT"),TEXT("ВЫСОТА")},S.Russian?FString::Printf(TEXT("%.0f М"),B.H/100.):FString::Printf(TEXT("%.0f M"),B.H/100.));
  Fact(404,{TEXT("DANGER ZONE"),TEXT("ОПАСНАЯ ЗОНА")},S.Russian?FString::Printf(TEXT("%.0f М"),Spill/100.):FString::Printf(TEXT("%.0f M"),Spill/100.));
  const bool Main=FMath::Abs(N.Y)>.5&&FMath::Abs(B.P.Y)<2000.,Cross=FMath::Abs(N.X)>.5;
  Fact(446,{TEXT("FALLS ON"),TEXT("ПАДАЕТ НА")},S.Say(Main?FLine{TEXT("THE AVENUE"),TEXT("ПРОСПЕКТ")}:Cross?FLine{TEXT("THE CROSS STREET"),TEXT("ПОПЕРЕЧНУЮ")}:FLine{TEXT("THE BACK YARD"),TEXT("ЗАДНИЙ ДВОР")}));
  const auto* Name=Tenant(B);
  Fact(488,{TEXT("SIGN"),TEXT("ВЫВЕСКА")},Name?FString(Name):FString(TEXT("—")));
  // The same building from the side, falling again and again.
  constexpr float Scale=.0535f;
  const float Loop=FMath::Fmod(T,5.2f),Base=508.f,Foot=X+640.f,Zone=float(Spill)*Scale,Thick=64.f;
  // It leans, then breaks up storey by storey. The heap is as long as the zone.
  const float Broken=Pass(1.9f,2.7f,Loop),Tall=FMath::Lerp(float(B.H)*Scale,FMath::Min(float(B.H)*Scale,Zone),Broken);
  const float Angle=1.50f*FMath::Pow(Pass(1.2f,2.7f,Loop),1.7f),Fade=1.f-Pass(4.6f,5.1f,Loop);
  const FVector2f Hinge(Foot,Base),UpWay(-FMath::Sin(Angle),-FMath::Cos(Angle)),Back(FMath::Cos(Angle),-FMath::Sin(Angle));
  S.Line(X+350,Base,X+Wide-22,Base,Chalk,2.f);
  S.Hatch(Foot-Zone,Base+2,Zone,12,9,Me.CopyWithNewOpacity(.9f),1.6f,Book.Total*9.f);
  const int32 Many=Floors(B)+1;
  const FVector2f C0=Hinge,C1=Hinge+UpWay*Tall,C2=C1+Back*Thick,C3=Hinge+Back*Thick;
  const FVector2f Shell[]={C0,C1,C2,C3};
  S.Fill(Shell,FLinearColor(.17f,.045f,.012f,.95f*Fade));
  S.Path({C0,C1,C2,C3,C0},Me.CopyWithNewOpacity(Fade),2.2f);
  for(int32 I=1;I<Many;++I){
   const FVector2f F=Hinge+UpWay*(Tall*I/Many);
   S.Path({F,F+Back*Thick},Me.CopyWithNewOpacity(.55f*Fade),1.4f);
  }
  S.Line(C0.X,C0.Y,C1.X,C1.Y,Me.CopyWithNewOpacity(Fade),5.f);
  const float Flee=FMath::Clamp((Loop-1.35f)/1.5f,0.f,1.f);
  // R12. No figure of sticks: the player is the same dot as on the plan.
  S.Disc(Foot-52.f-112.f*Flee,Base-10.f,9.f,Me.CopyWithNewOpacity(Fade));
 }
 // The key.
 float Y=574;
 const auto Key=[&](int32 Column,const FLine& Name,TFunctionRef<void(float,float)> Sign){
  const float Kx=X+Column*384.f;
  Sign(Kx+26,Y);
  S.Text(Kx+66,Y,S.Say(Name),21,Paper,0,TEXT("Body"),Column?300.f:306.f);
 };
 Key(0,{TEXT("Building. The heavy edge is its front"),TEXT("Здание. Толстая линия — фасад")},[&](float A,float B){S.Frame(A-17,B-13,34,26,Chalk,1.8f);S.Line(A-17,B+13,A+17,B+13,Chalk,5.f);});
 Key(1,{TEXT("Danger zone: debris lands here"),TEXT("Опасная зона: сюда летят обломки")},[&](float A,float B){S.Hatch(A-17,B-13,34,26,9,Me,1.6f);S.Frame(A-17,B-13,34,26,Me,1.6f);});
 Y+=44;
 Key(0,{TEXT("Bridge overhead. It can be brought down"),TEXT("Мост над улицей. Его можно обрушить")},[&](float A,float B){S.Dashes(A-9,B-14,A-9,B+14,Chalk,1.8f,6,4);S.Dashes(A+9,B-14,A+9,B+14,Chalk,1.8f,6,4);});
 Key(1,{TEXT("Station gate. The edge of the district"),TEXT("Ворота станции. Граница района")},[&](float A,float B){S.Box(A-17,B-5,34,10,Chalk);});
 Y+=44;
 Key(0,{TEXT("You start here"),TEXT("Здесь начинаете вы")},[&](float A,float B){S.Disc(A,B,9,Me);});
 Key(1,{TEXT("AXIOM starts here"),TEXT("Здесь начинает АКСИОМ")},[&](float A,float B){S.Disc(A,B,9,Foe);});
 // One simple rule under the key.
 S.Box(X,Y+40,Wide,86,FLinearColor(.17f,.045f,.012f,.75f));
 S.Box(X,Y+40,5,86,Me);
 S.Text(X+26,Y+66,S.Say({TEXT("A building falls to the side that was hit."),TEXT("Здание падает в ту сторону, куда попали.")}),26,Paper,0,TEXT("Body"),Wide-46);
 S.Text(X+26,Y+100,S.Say({TEXT("Hit from the street it covers the hatched zone. Lure AXIOM there."),TEXT("Удар с улицы — обломки накроют штриховку. Заманите туда АКСИОМА.")}),22,Chalk,0,TEXT("Body"),Wide-46);
 // The stamp in the corner of the drawing.
 const float Sy=860;
 S.Frame(X,Sy,Wide,136,Chalk,1.8f);
 S.Line(X+250,Sy,X+250,Sy+136,Chalk,1.4f);S.Line(X+520,Sy,X+520,Sy+136,Chalk,1.4f);S.Line(X,Sy+68,X+520,Sy+68,Chalk,1.4f);
 const auto Cellof=[&](float A,float B,const FLine& Name,const FString& Value){
  S.Text(A+16,B+18,S.Say(Name),15,Chalk.CopyWithNewOpacity(.8f),0,TEXT("Body"));
  S.Text(A+16,B+44,Value,24,Paper,0,TEXT("Head"),226);
 };
 Cellof(X,Sy,{TEXT("PROJECT"),TEXT("ПРОЕКТ")},TEXT("CHAOS ZERO"));
 Cellof(X+250,Sy,{TEXT("DRAWN BY"),TEXT("ЧЕРТИЛИ")},TEXT("ABLAKA × EBOXLAB"));
 Cellof(X,Sy+68,{TEXT("SHEET"),TEXT("ЛИСТ")},FString(TEXT("RAINFALL "))+ANSI_TO_TCHAR(UE_STRINGIZE(RAIN_VERSION)));
 Cellof(X+250,Sy+68,{TEXT("BUILDINGS"),TEXT("ЗДАНИЙ")},FString::FromInt(Book.Towers.Num()));
 const float Bar=MapK*2000.f;
 S.Path({{X+545,Sy+84},{X+545,Sy+94},{X+545+Bar,Sy+94},{X+545+Bar,Sy+84}},Paper,2.f);
 S.Text(X+545+Bar*.5f,Sy+112,S.Russian?TEXT("20 М"):TEXT("20 M"),18,Paper,1,TEXT("Head"));
 S.Line(X+545+Bar*.5f,Sy+64,X+545+Bar*.5f,Sy+22,Paper,2.f);
 S.Path({{X+537+Bar*.5f,Sy+34},{X+545+Bar*.5f,Sy+20},{X+553+Bar*.5f,Sy+34}},Paper,2.f);
 S.Text(X+571+Bar*.5f,Sy+42,S.Russian?TEXT("С"):TEXT("N"),24,Paper,1,TEXT("Head"));
 Foot(S,S.Russian?TEXT("W / S  или мышь   ВЫБРАТЬ ЗДАНИЕ          ESC   НАЗАД"):TEXT("W / S  or mouse   CHOOSE A BUILDING          ESC   BACK"));
}

// ---------------------------------------------------------------- the help

const FLine Chapters[]={
 {TEXT("GOAL"),TEXT("ЦЕЛЬ")},{TEXT("CONTROLS"),TEXT("УПРАВЛЕНИЕ")},{TEXT("WEAPONS"),TEXT("ОРУЖИЕ")},
 {TEXT("DEBRIS"),TEXT("ОБЛОМКИ")},{TEXT("ECHO"),TEXT("ЭХО")},{TEXT("TEAM"),TEXT("КОМАНДА")}};
constexpr float Px=90.f,Py=236.f,Pw=1130.f,Ph=752.f; // The picture.
constexpr float Tx=1268.f,Tw=562.f;                   // The words beside it.

void Panel(FSheet& S)
{
 S.Box(Px,Py,Pw,Ph,FLinearColor(.0045f,.014f,.020f,1.f));
 S.Frame(Px,Py,Pw,Ph,FLinearColor(.05f,.13f,.15f),1.6f);
}
// Numbered statements. The one the picture shows right now is lit.
void Steps(FSheet& S,TArrayView<const FLine> Heads,TArrayView<const FLine> Words,int32 Lit,float Size=25.f,float Between=30.f)
{
 float Y=262.f;
 for(int32 I=0;I<Heads.Num();++I){
  const bool On=I==Lit;
  if(On)S.Box(Tx-18,Y-20,4,40,Sodium);
  S.Text(Tx,Y,FString::FromInt(I+1),46,On?Sodium:Muted.CopyWithNewOpacity(.75f),0,TEXT("Head"));
  S.Text(Tx+48,Y,S.Say(Heads[I]),34,On?Paper:Paper.CopyWithNewOpacity(.78f),0,TEXT("Head"),Tw-48);
  Y=S.Para(Tx+48,Y+38,S.Say(Words[I]),Size,On?Paper:Muted,Tw-48);
  Y+=Between;
 }
}
// The film of the page, the number of the step it is at, and a mark for each step along the lower edge.
void Film(FSheet& S,const FFootage12& F,bool Number=true)
{
 Panel(S);
 S.Picture(F.Frame(),Px,Py,Pw,Ph);
 const int32 Many=FMath::Max(1,F.Steps());
 const float Gap=Many>8?4.f:8.f,W=(Pw-48.f-Gap*(Many-1))/Many;
 for(int32 I=0;I<Many;++I){
  const float X=Px+24+I*(W+Gap),Y=Py+Ph-20;
  S.Box(X,Y,W,5,FLinearColor(.002f,.006f,.010f,.70f));
  S.Box(X,Y,W*(I<F.Step?1.f:I==F.Step?F.Part:0.f),5,I==F.Step?Sodium:Paper.CopyWithNewOpacity(.55f));
 }
 if(Number){
  S.Box(Px+20,Py+20,62,62,FLinearColor(.002f,.006f,.010f,.80f));
  S.Box(Px+20,Py+20,4,62,Sodium);
  S.Text(Px+53,Py+51,FString::FromInt(F.Step+1),46,Paper,1,TEXT("Head"));
 }
 S.Frame(Px,Py,Pw,Ph,FLinearColor(.05f,.13f,.15f),1.6f);
}

void Goal(FSheet& S,const FPages11& Book)
{
 Film(S,Book.Footage);
 static const FLine H[]={
  {TEXT("HIT THE BUILDING"),TEXT("БЕЙТЕ ПО ЗДАНИЮ")},
  {TEXT("IT FALLS WHERE YOU HIT"),TEXT("ОНО ПАДАЕТ ТУДА, КУДА ПОПАЛИ")},
  {TEXT("BURY AXIOM"),TEXT("ЗАВАЛИТЕ АКСИОМА")},
  {TEXT("OR WEAR THEM DOWN"),TEXT("ИЛИ ВЫБЕЙТЕ ВСЁ ЗДОРОВЬЕ")},
  {TEXT("THE CITY IS FAIR"),TEXT("ГОРОД ЧЕСТЕН")}};
 static const FLine W[]={
  {TEXT("One hit is enough, with any weapon."),TEXT("Хватит одного попадания из любого оружия.")},
  {TEXT("A hit on the front brings it down on the street, a hit from behind into the yard."),TEXT("Удар в фасад — на улицу. Удар сзади — во двор.")},
  {TEXT("Whoever is caught under it loses the round at once."),TEXT("Кого накрыло обломками, тот сразу проиграл раунд.")},
  {TEXT("Each of you has 100 health. A stone takes half of it."),TEXT("У каждого 100 здоровья. Камень отнимает половину.")},
  {TEXT("It buries you just as easily. Throw, then move."),TEXT("Вас он похоронит так же легко. Бросили — уходите.")}};
 Steps(S,H,W,Book.Footage.Step,25.f,24.f);
}

void Controls(FSheet& S,const FPages11& Book)
{
 Film(S,Book.Footage,false);
 struct FAct {const TCHAR* Caps;FLine Name;const TCHAR* Codes;};
 static const FAct Acts[]={
  {TEXT("W A S D"),{TEXT("Walk"),TEXT("Идти")},TEXT("WASD")},
  {TEXT("SHIFT"),{TEXT("Run"),TEXT("Бежать")},TEXT("^W")},
  {TEXT("SPACE"),{TEXT("Jump"),TEXT("Прыжок")},TEXT("_")},
  {TEXT("MOUSE"),{TEXT("Aim"),TEXT("Прицел")},TEXT("m")},
  {TEXT("LMB"),{TEXT("Hold to charge, release to throw"),TEXT("Держать — замах, отпустить — бросок")},TEXT("l")},
  {TEXT("RMB"),{TEXT("Look closer, cancel a throw"),TEXT("Приблизить, отменить бросок")},TEXT("r")},
  {TEXT("1 2 3 4"),{TEXT("Stone, bow, slingshot, boomerang"),TEXT("Камень, лук, рогатка, бумеранг")},TEXT("1234")},
  {TEXT("TAB"),{TEXT("Hold for the weapon wheel"),TEXT("Держать — колесо оружия")},TEXT("t")},
  {TEXT("V"),{TEXT("First or third person"),TEXT("От первого или третьего лица")},TEXT("V")},
  {TEXT("C"),{TEXT("Solo: camera follows the throw"),TEXT("В одиночной: камера за броском")},TEXT("C")},
  {TEXT("ALT"),{TEXT("Look around yourself"),TEXT("Осмотреть героя")},TEXT("a")},
  {TEXT("H"),{TEXT("Hide the interface"),TEXT("Спрятать интерфейс")},TEXT("H")},
  {TEXT("R  /  N"),{TEXT("Restart, new district"),TEXT("Заново, новый район")},TEXT("RN")},
  {TEXT("M"),{TEXT("Next track in the menu"),TEXT("Следующий трек в меню")},TEXT("M")},
  {TEXT("ESC"),{TEXT("Pause"),TEXT("Пауза")},TEXT("e")}};
 constexpr int32 Many=UE_ARRAY_COUNT(Acts);
 const int32 Lit=FMath::Clamp(Book.Footage.Step,0,Many-1);
 const FString Codes=Acts[Lit].Codes;
 const float Beat=Book.Footage.Part,Push=Pass(.04f,.10f,Beat)*(1.f-Pass(.86f,.94f,Beat));
 // The keys of this act stand on the picture, pressed as long as it lasts.
 const float Plate=138.f,Top=Py+Ph-48.f-Plate,Left=Px+24.f;
 const bool Mouse=Codes.Len()==1&&(Codes[0]=='m'||Codes[0]=='l'||Codes[0]=='r'),Cross=Codes==TEXT("WASD");
 constexpr float K=58.f;
 const auto WideOf=[&](TCHAR C){return C=='_'?240.f:C=='^'?128.f:C=='t'||C=='e'||C=='a'?92.f:K;};
 float Keys=0.f;
 if(Mouse)Keys=70.f;else if(Cross)Keys=3.f*K+12.f;else for(const TCHAR C:Codes)Keys+=WideOf(C)+6.f;
 const FString Name=S.Say(Acts[Lit].Name);
 const float Wide=FMath::Min(Pw-48.f,Keys+76.f+FMath::Max(S.Width(Name,32,TEXT("Body")),160.f));
 S.Box(Left,Top,Wide,Plate,FLinearColor(.002f,.006f,.010f,.82f));
 S.Box(Left,Top,4,Plate,Sodium);
 const auto Cap=[&](float X,float Y,float W,const TCHAR* Word,float Down){
  S.Box(X,Y+5,W,K-4,FLinearColor(.001f,.003f,.004f));
  S.Box(X,Y+4*Down,W,K-4,FMath::Lerp(FLinearColor(.018f,.050f,.060f),FLinearColor(.40f,.13f,.02f),Down));
  S.Frame(X,Y+4*Down,W,K-4,Down>.3f?Sodium:Teal.CopyWithNewOpacity(.7f),Down>.3f?2.4f:1.6f);
  S.Text(X+W*.5f,Y+4*Down+(K-4)*.5f,Word,W>K?20:28,Paper,1,TEXT("Head"),W-10);
 };
 const float X0=Left+24.f,Middle=Top+Plate*.5f;
 if(Mouse){
  const float Sway=Codes==TEXT("m")?9.f*FMath::Sin(Book.Total*4.f):0.f,Mx=X0+35.f+Sway,My=Middle,Mw=64.f,Mh=100.f;
  S.Box(Mx-Mw*.5f,My-Mh*.5f,Mw,Mh,FLinearColor(.018f,.050f,.060f));
  if(Codes!=TEXT("m"))S.Box(Mx+(Codes==TEXT("r")?1.5f:-Mw*.5f),My-Mh*.5f,Mw*.5f-1.5f,42,FLinearColor(.40f,.13f,.02f).CopyWithNewOpacity(Push));
  S.Frame(Mx-Mw*.5f,My-Mh*.5f,Mw,Mh,Sodium,2.f);
  S.Line(Mx-Mw*.5f,My-Mh*.5f+42,Mx+Mw*.5f,My-Mh*.5f+42,Teal.CopyWithNewOpacity(.5f),1.6f);
  S.Line(Mx,My-Mh*.5f,Mx,My-Mh*.5f+42,Teal.CopyWithNewOpacity(.5f),1.6f);
 }else if(Cross){
  // One direction after another, as the film walks them.
  const int32 Way=FMath::Min(3,int32(Beat*4.f));
  Cap(X0+K+6,Middle-K-2,K,TEXT("W"),Way==0?Push:0.f);
  Cap(X0,Middle+3,K,TEXT("A"),Way==3?Push:0.f);
  Cap(X0+K+6,Middle+3,K,TEXT("S"),Way==2?Push:0.f);
  Cap(X0+2*(K+6),Middle+3,K,TEXT("D"),Way==1?Push:0.f);
 }else{
  float X=X0;
  for(int32 I=0;I<Codes.Len();++I){
   const TCHAR C=Codes[I];
   const TCHAR One[]={C,0};
   const bool Row=Codes==TEXT("1234"),Pair=Codes==TEXT("RN");
   const float Down=Row?(int32(Beat*4.f)==I?Push:0.f):Pair?(int32(Beat*2.f)==I?Push:0.f):Push;
   Cap(X,Middle-K*.5f,WideOf(C),C=='_'?TEXT("SPACE"):C=='^'?TEXT("SHIFT"):C=='t'?TEXT("TAB"):C=='e'?TEXT("ESC"):C=='a'?TEXT("ALT"):One,Down);
   X+=WideOf(C)+6.f;
  }
 }
 S.Text(X0+Keys+24,Middle-20,Acts[Lit].Caps,26,Sodium,0,TEXT("Head"));
 S.Text(X0+Keys+24,Middle+18,Name,32,Paper,0,TEXT("Body"),Pw-Keys-130.f);
 for(int32 I=0;I<Many;++I){
  const float Y=258.f+46.4f*I;
  const bool Now=I==Lit;
  if(Now)S.Box(Tx-12,Y-21,Tw+12,42,FLinearColor(.16f,.050f,.010f,.9f));
  S.Text(Tx,Y,Acts[I].Caps,24,Now?Sodium:Teal,0,TEXT("Head"));
  S.Text(Tx+132,Y,S.Say(Acts[I].Name),25,Now?Paper:Paper.CopyWithNewOpacity(.8f),0,TEXT("Body"),Tw-140);
  S.Box(Tx,Y+23,Tw,1,FLinearColor(.042f,.102f,.114f));
 }
 S.Text(Tx,Py+Ph-22,S.Say({TEXT("The wheel of the mouse also changes the weapon."),TEXT("Колесо мыши тоже меняет оружие.")}),21,Muted,0,TEXT("Body"),Tw);
}

void Weapons(FSheet& S,const FPages11& Book)
{
 struct FArm {FLine Name,Use;float Speed,Charge;};
 // Speed at full charge in metres a second and the time to charge, as they are in the game.
 static const FArm Arms[]={
  {{TEXT("STONE"),TEXT("КАМЕНЬ")},{TEXT("The hardest to land and the strongest. Flies in a high arc, aim above the target."),TEXT("Попасть труднее всего, зато бьёт сильнее всех. Летит дугой, цельтесь выше.")},22.f,1.f},
  {{TEXT("ARC BOW"),TEXT("ЛУК")},{TEXT("The fastest and the straightest. For buildings and rivals far away."),TEXT("Самый быстрый и прямой. Для дальних зданий и дальних целей.")},47.f,1.22f},
  {{TEXT("SLINGSHOT"),TEXT("РОГАТКА")},{TEXT("Ready in half a second and hits hard. For when there is no time."),TEXT("Готова за полсекунды и бьёт больно. Когда времени нет.")},36.f,.63f},
  {{TEXT("BOOMERANG"),TEXT("БУМЕРАНГ")},{TEXT("Wide and easy to land, but the weakest. Comes back to the hand."),TEXT("Попасть легче всего, но бьёт слабее всех. Возвращается в руку.")},29.f,1.f}};
 constexpr float Tall=706.f; // Leaves a line under the cards.
 const float W=422.f,Gap=17.f;
 for(int32 I=0;I<4;++I){
  const auto& A=Arms[I];
  const float X=90.f+(W+Gap)*I,Y=Py;
  S.Box(X,Y,W,Tall,FLinearColor(.0045f,.014f,.020f));
  S.Picture(Book.Footage.Frame(I),X,Y,W,W/1.5f);
  S.Frame(X,Y,W,Tall,FLinearColor(.05f,.13f,.15f),1.6f);
  const float Under=Y+W/1.5f;
  S.Text(X+26,Under+38,FString::FromInt(I+1),40,Sodium,0,TEXT("Head"));
  S.Text(X+66,Under+38,S.Say(A.Name),40,Paper,0,TEXT("Head"),W-90);
  const auto Meter=[&](float My,const FLine& Name,float Level,const FString& Value,FLinearColor Tone){
   S.Text(X+26,My,S.Say(Name),21,Muted,0,TEXT("Body"));
   S.Text(X+W-26,My,Value,24,Paper,2,TEXT("Head"));
   S.Box(X+26,My+19,W-52,6,FLinearColor(.017f,.046f,.053f));
   S.Box(X+26,My+19,(W-52)*Level*Pass(0.f,.7f,Book.Age),6,Tone);
  };
  // The very numbers the duel counts with.
  const float Bite=FDuel8::Bite(I);
  const int32 Hits=FMath::CeilToInt(FDuel8::Whole/Bite);
  Meter(Under+92,{TEXT("DAMAGE"),TEXT("УРОН")},Bite/FDuel8::Bite(0),
        FString::Printf(TEXT("%.0f   /   %d %s"),Bite,Hits,S.Russian?Hits<5?TEXT("ПОПАДАНИЯ"):TEXT("ПОПАДАНИЙ"):TEXT("HITS TO WIN")),Sodium);
  Meter(Under+150,{TEXT("SPEED"),TEXT("СКОРОСТЬ")},A.Speed/47.f,FString::Printf(TEXT("%.0f %s"),A.Speed,S.Russian?TEXT("М/С"):TEXT("M/S")),Teal);
  Meter(Under+208,{TEXT("FULL CHARGE"),TEXT("ПОЛНЫЙ ЗАМАХ")},A.Charge/1.22f,FString::Printf(TEXT("%.1f %s"),A.Charge,S.Russian?TEXT("С"):TEXT("S")),Teal);
  S.Para(X+26,Under+274,S.Say(A.Use),25,Paper,W-52);
 }
 S.Text(90,966,S.Say({TEXT("Any of them brings a building down with a single hit. A weak throw hurts less, a hit in the head half as much again."),
  TEXT("Любое оружие рушит здание с одного попадания. Слабый бросок бьёт слабее, попадание в голову — в полтора раза сильнее.")}),24,Paper,0,TEXT("Body"),1740);
 S.Text(90,998,S.Say({TEXT("Six throws in the hand, a spent one comes back after a moment."),
  TEXT("В запасе шесть бросков, потраченный быстро возвращается.")}),22,Muted,0,TEXT("Body"),1740);
}

void Debris(FSheet& S,const FPages11& Book)
{
 Film(S,Book.Footage);
 static const FLine H[]={{TEXT("LISTEN AND READ"),TEXT("СЛУШАЙТЕ И СМОТРИТЕ")},{TEXT("RUN SIDEWAYS"),TEXT("БЕГИТЕ ВБОК")},{TEXT("BEHIND IT YOU ARE SAFE"),TEXT("ПОЗАДИ БЕЗОПАСНО")},{TEXT("THE BRIDGE GOES TOO"),TEXT("МОСТ ПАДАЕТ ВМЕСТЕ С НИМ")}};
 static const FLine W[]={
  {TEXT("The building groans and leans for about two seconds, and the warning lights up at the top. That is your time to leave."),TEXT("Здание стонет и кренится около двух секунд, сверху загорается предупреждение. Это время, чтобы уйти.")},
  {TEXT("Along the wall and out of the zone. Straight away from the building the front is faster than you."),TEXT("Вдоль стены и прочь из зоны. Если бежать прямо от здания, фасад вас догонит.")},
  {TEXT("When the front is hit, the yards and lanes at the back stay clear."),TEXT("Если попали в фасад, дворы и переулки за домом остаются чистыми.")},
  {TEXT("A falling building takes along the bridge over the street, the wires and the lamps beside it. Never wait under a bridge."),TEXT("Здание тянет за собой мост над улицей, провода и фонари рядом. Не ждите под мостом.")}};
 Steps(S,H,W,Book.Footage.Step);
}

// The mode in the words the owner chose: a circle of time, the past helps, the future warns.
void Echoes(FSheet& S,const FPages11& Book)
{
 Film(S,Book.Footage);
 static const FLine H[]={
  {TEXT("TIME GOES IN A CIRCLE"),TEXT("ВРЕМЯ ИДЁТ ПО КРУГУ")},
  {TEXT("THE PAST HELPS"),TEXT("ПРОШЛОЕ ПОМОГАЕТ")},
  {TEXT("THE FUTURE WARNS"),TEXT("БУДУЩЕЕ ПРЕДУПРЕЖДАЕТ")},
  {TEXT("HOW TO WIN"),TEXT("КАК ПОБЕДИТЬ")},
  {TEXT("THE TRICK"),TEXT("ХИТРОСТЬ")}};
 static const FLine W[]={
  {TEXT("You play about half a minute, then everything is back at the start and the houses stand again. Three times."),
   TEXT("Полминуты игры — и всё снова как в начале, дома опять целы. И так три раза.")},
  {TEXT("Your orange shadow does all you did last time. Its stone is real and the house really falls. AXIOM has a blue one."),
   TEXT("Оранжевая тень повторяет всё, что вы делали в прошлый раз. Её камень настоящий, и дом падает по-настоящему. У АКСИОМА тень синяя.")},
  {TEXT("Your first death was only a bad dream. A red mark with a clock shows where and when. Step away in time."),
   TEXT("Первая гибель — только дурной сон. Красная метка с часами покажет, где и когда. Отойдите вовремя.")},
  {TEXT("The second death is real, and on the last circle every one is. Finish AXIOM for real and stay alive."),
   TEXT("Вторая гибель уже настоящая, а на последнем круге — любая. Погубите АКСИОМА по-настоящему и останьтесь живы.")},
  {TEXT("Throw a stone now, and on the next circle your shadow throws it again for you."),
   TEXT("Бросьте камень сейчас — на следующем круге тень бросит его за вас ещё раз.")}};
 Steps(S,H,W,Book.Footage.Step,22.f,17.f);
}

void Team(FSheet& S,const FPages11& Book,const FSlateBrush* Marks)
{
 const float T=Book.Age;
 S.Text(960,276,S.Say({TEXT("DEVELOPMENT TEAM"),TEXT("КОМАНДА РАЗРАБОТКИ")}),34,Muted,1,TEXT("Head"));
 const FLine Names[]={{TEXT("ablaka.com"),TEXT("ablaka.com")},{TEXT("eboxlab.com"),TEXT("eboxlab.com")}};
 for(int32 I=0;I<2;++I){
  const float X=90.f+I*890.f,Y=330.f,W=850.f,H=470.f,In=Pass(.10f+.18f*I,.55f+.18f*I,T);
  const FLinearColor Glow=I?FLinearColor(.10f,.20f,.62f):FLinearColor(.12f,.40f,.09f);
  S.Box(X,Y,W,H,FLinearColor(.0065f,.012f,.018f,In));
  S.Box(X,Y+H-5,W*In,5,Glow*2.2f);
  S.Frame(X,Y,W,H,Glow.CopyWithNewOpacity(.55f*In),1.8f);
  S.Picture(Marks[I],X+W*.5f-380.f,Y+36.f,760.f,304.f,FLinearColor(1,1,1,In));
  S.Text(X+W*.5f,Y+H-66,Names[I].E,42,Paper.CopyWithNewOpacity(In),1,TEXT("Head"));
 }
 S.Text(960,868,S.Say({TEXT("Game, city, physics, sound and everything that falls."),TEXT("Игра, город, физика, звук и всё, что падает.")}),28,Paper,1,TEXT("Body"));
 S.Text(960,916,FString(TEXT("CHAOS ZERO   /   Rainfall "))+ANSI_TO_TCHAR(UE_STRINGIZE(RAIN_VERSION))+TEXT("   /   2026"),22,Muted,1,TEXT("Metro"));
 S.Text(960,954,S.Say({TEXT("Made with Unreal Engine. Unreal is a trademark of Epic Games."),TEXT("Сделано на Unreal Engine. Unreal — товарный знак Epic Games.")}),20,Muted.CopyWithNewOpacity(.75f),1,TEXT("Body"));
}
}

// ---------------------------------------------------------------- the book itself

void FPages11::Ready11(AZeroRunner& G)
{
 if(Ready)return;
 Ready=true;
 FString Saved;
 if(GConfig&&GConfig->GetString(TEXT("Zero"),TEXT("HelpLanguage"),Saved,GGameUserSettingsIni))Russian=Saved==TEXT("RU");
 else Russian=FInternationalization::Get().GetDefaultCulture()->GetTwoLetterISOLanguageName()==TEXT("ru");
 const auto Load=[&](const TCHAR* Name,FVector2D Size){
  auto* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Zero/Art/%s.%s"),Name,Name));
  Keep.Add(TStrongObjectPtr<UTexture2D>(T));
  FSlateImageBrush B(T,Size);
  return FSlateBrush(B);
 };
 Marks[0]=Load(TEXT("T_Team11_A"),{760,304});Marks[1]=Load(TEXT("T_Team11_E"),{760,304});
}
void FPages11::Open(AZeroRunner& G)
{
 Ready11(G);
 Age=Total=0.f;Last=0;
 // Buildings in the order one reads them: from the top left to the bottom right.
 Towers.Reset();
 for(int32 I=0;I<G.City.Num();++I)if(G.City[I].Type==EBlockType::Tower)Towers.Add(I);
 const auto Middle=[&](int32 I){const auto& B=G.City[I];return B.P+B.R.RotateVector(FVector(0.,Pages11::Deep*.5,0.));};
 Towers.Sort([&](int32 A,int32 B){
  const FVector P=Middle(A),Q=Middle(B);
  const int32 Pr=FMath::RoundToInt(P.Y/600.),Qr=FMath::RoundToInt(Q.Y/600.);
  return Pr!=Qr?Pr<Qr:P.X<Q.X;
 });
}
int32 FPages11::Rows(const AZeroRunner& G) const {return G.Screen==EScreen::Map?FMath::Max(1,Towers.Num()):Chapters;}
void FPages11::Tick(AZeroRunner& G)
{
 const float D=FMath::Clamp(float(FApp::GetDeltaTime()),0.f,.1f);
 if(Last!=G.Row){Last=G.Row;Age=0.f;}
 Age+=D;Total+=D;
 Footage.Tick(G,G.Screen==EScreen::Help&&G.Row<FFootage12::Films?int32(G.Row):INDEX_NONE,D);
}
void FPages11::Speak(AZeroRunner& G)
{
 Russian=!Russian;
 if(GConfig&&!G.Test&&!G.Capture&&!G.KeyTest&&!G.Demo){
  GConfig->SetString(TEXT("Zero"),TEXT("HelpLanguage"),Russian?TEXT("RU"):TEXT("EN"),GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
 G.Sound("Select",{},.6f,4);
}
int32 FPages11::Hit(const AZeroRunner& G,float X,float Y) const
{
 using namespace Pages11;
 if(X>1660&&Y>1026)return Language;
 if(X<760&&Y>1026)return Leave;
 if(G.Screen==EScreen::Help)return Y>=TabY&&Y<TabY+TabH&&X>=TabX&&X<TabX+(TabW+4.8f)*Chapters?FMath::Min(Chapters-1,int32((X-TabX)/(TabW+4.8f))):INDEX_NONE;
 for(int32 I=0;I<Towers.Num();++I)if(G.City.IsValidIndex(Towers[I])){
  const auto R=Foot2(G.City[Towers[I]],-Side,0.,Side,Deep);
  if(X>=R.Min.X&&X<=R.Max.X&&Y>=R.Min.Y&&Y<=R.Max.Y)return I;
 }
 return INDEX_NONE;
}
void FPages11::Input(AZeroRunner& G)
{
 auto* PC=G.PC.Get();
 const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
 const int32 Many=Rows(G),Old=G.Row;
 if(Press(EKeys::L)||Press(EKeys::Gamepad_FaceButton_Left)){Speak(G);return;}
 if(Press(EKeys::W)||Press(EKeys::Up)||Press(EKeys::A)||Press(EKeys::Left)||Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::Gamepad_DPad_Left))G.Row=(G.Row+Many-1)%Many;
 if(Press(EKeys::S)||Press(EKeys::Down)||Press(EKeys::D)||Press(EKeys::Right)||Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::Gamepad_DPad_Right))G.Row=(G.Row+1)%Many;
 if(G.Screen==EScreen::Help&&(Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom)))G.Row=(G.Row+1)%Many;
 float Mx=0.f,My=0.f;
 int32 Sx=0,Sy=0;
 PC->GetViewportSize(Sx,Sy);
 if(PC->GetMousePosition(Mx,My)&&Sy>0){
  const float Scale=FMath::Min(Sx/1920.f,Sy/1080.f),X=(Mx-(Sx-1920*Scale)*.5f)/Scale,Y=(My-(Sy-1080*Scale)*.5f)/Scale;
  const bool Click=Press(EKeys::LeftMouseButton),Moved=FVector2D::Distance({X,Y},G.Dial)>1.;
  G.Dial={X,Y};
  const int32 Over=Click||Moved?Hit(G,X,Y):INDEX_NONE;
  if(Click&&Over==Language){Speak(G);return;}
  if(Click&&Over==Leave){G.Sound("Back",{},.6f,4);G.Enter(G.Parent);return;}
  if(Over>=0&&(Click||G.Screen==EScreen::Map))G.Row=Over;
 }
 if(Old!=G.Row)G.Sound("Navigate",{},.4f,4);
}
void FPages11::Paint(const AZeroRunner& G,const FGeometry& Geo,FSlateWindowElementList& Out,int32& Layer) const
{
 using namespace Pages11;
 const FVector2f Size(Geo.GetLocalSize());
 FSheet S{Geo,Out,Layer,G.TitleBook?G.TitleBook->Type.Get():nullptr,Russian};
 S.Unit=FMath::Min(Size.X/1920.f,Size.Y/1080.f);
 S.Pixel=1.f/Geo.GetAccumulatedLayoutTransform().GetScale();
 S.Origin=(Size-FVector2f(1920,1080)*S.Unit)*.5f;
 if(S.Unit<=0.f||!Ready)return;
 if(G.Screen==EScreen::Map){Map(S,*this,G);return;}
 S.Flood(Ink.CopyWithNewOpacity(.968f));
 Head(S,{TEXT("HOW TO PLAY"),TEXT("КАК ИГРАТЬ")},{TEXT("SIX SHORT PAGES"),TEXT("ШЕСТЬ КОРОТКИХ СТРАНИЦ")});
 const int32 Page=FMath::Clamp(int32(G.Row),0,Chapters-1);
 for(int32 I=0;I<Chapters;++I){
  const float X=TabX+I*(TabW+4.8f);
  const bool On=I==Page;
  S.Box(X,TabY,TabW,TabH,On?FLinearColor(.16f,.050f,.010f):FLinearColor(.0055f,.022f,.027f));
  S.Box(X,TabY+TabH-4,TabW,4,On?Sodium:FLinearColor(.042f,.102f,.114f));
  S.Text(X+18,TabY+24,FString::Printf(TEXT("%d"),I+1),22,On?Sodium:Muted,0,TEXT("Head"));
  S.Text(X+46,TabY+24,S.Say(Pages11::Chapters[I]),26,On?Paper:Paper.CopyWithNewOpacity(.72f),0,TEXT("Head"),TabW-60);
 }
 if(Page==0)Goal(S,*this);
 else if(Page==1)Controls(S,*this);
 else if(Page==2)Weapons(S,*this);
 else if(Page==3)Debris(S,*this);
 else if(Page==4)Echoes(S,*this);
 else Team(S,*this,Marks);
 Foot(S,Russian?TEXT("A / D   СТРАНИЦЫ          ESC   НАЗАД"):TEXT("A / D   PAGES          ESC   BACK"));
}
