#include "Aim8.h"
#include "Rival8.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNodeBase.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"

// Component axes of both bodies: +X left, +Y forward, +Z up. Offsets in the
// tables are (forward, right, up) in centimetres in the frame of the aim.
namespace Aim8
{
namespace
{
const FName Digits[]={TEXT("thumb_01_r"),TEXT("thumb_02_r"),TEXT("thumb_03_r"),TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r"),TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r"),TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r"),TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")};
// Three-finger hook. The string lies in the last joint crease of the index,
// middle and ring finger, with the nock between index and middle.
const FQuat Hook[]={
  {-0.56457,0.16998,-0.05602,0.80574},
  {-0.00000,0.00000,-0.39073,0.92050},
  {-0.00000,-0.00000,-0.27564,0.96126},
  {0.00528,0.02993,-0.33736,0.94088},
  {0.00000,0.00000,-0.68774,0.72596},
  {0.00000,-0.00000,-0.33944,0.94063},
  {-0.00181,-0.00851,-0.33987,0.94043},
  {-0.00000,0.00000,-0.71805,0.69599},
  {0.00000,0.00000,-0.34167,0.93982},
  {-0.00273,-0.01722,-0.23237,0.97247},
  {-0.00000,0.00000,-0.64485,0.76431},
  {-0.00000,0.00000,-0.34572,0.93834},
  {0.00361,0.03431,-0.35825,0.93299},
  {0.00000,-0.00000,-0.55919,0.82904},
  {-0.00000,0.00000,-0.27564,0.96126}};
// Thumb pad against the side of the index on a small pouch.
const FQuat Pinch[]={
  {-0.13537,0.30940,-0.05386,0.93970},
  {0.13721,-0.08029,-0.03826,0.98654},
  {0.00494,-0.12015,-0.05252,0.99135},
  {0.01004,-0.00839,-0.17701,0.98412},
  {0.00594,0.05722,-0.50277,0.86251},
  {-0.00150,0.03153,-0.31088,0.94992},
  {-0.00438,0.00151,-0.41243,0.91098},
  {-0.00581,0.00045,-0.42552,0.90493},
  {-0.00318,-0.00041,-0.17773,0.98407},
  {-0.05653,-0.02047,-0.36535,0.92893},
  {-0.05318,-0.04177,-0.48399,0.87246},
  {-0.02219,-0.03123,-0.21620,0.97560},
  {-0.07893,-0.06319,-0.44357,0.89052},
  {-0.08294,-0.09214,-0.47005,0.87389},
  {-0.03649,-0.06173,-0.20770,0.97556}};
const FVector HookPoint(-9.591,3.753,1.065),PinchPoint(-11.2,4.6,4.5);
const FQuat ArrowRoll(0.,.24192,-.97030,0.);
const FQuat WristBase(UE_HALF_SQRT_2,0.,0.,UE_HALF_SQRT_2);
constexpr double PelletScale=.33;
const FVector Nock(-41.6,.2,0.);

// One stance. Angles in degrees.
struct FStance
{
 FVector Anchor;             // Draw point at full draw.
 double Cant,HandCant;       // Roll of the tool and of the draw hand.
 double Heading,Ready;       // Chest heading right of the aim, full and nocked.
 double Back,Up,BackL,UpL;   // Shoulder girdle, right then left.
 double Tilt;                // Head tilt to the string.
 double Slack;               // Straightness of the front arm.
 double Rest;                // Draw length with the string at rest.
 FVector PoleR,PoleL;        // Elbow directions.
};
FStance Stances[2][2]={
 {{{8.6,3.4,-7.2},6.,-22.,80.,46.,18.,14.,8.,4.,5.,.978,31.,{-1.,1.,.12},{-.05,-.8,-.6}},
  {{8.5,5.2,-3.6},8.,-55.,64.,36.,16.,12.,8.,4.,4.,.982,28.,{-1.,1.,.10},{-.05,-.8,-.6}}},
 {{{17.,8.5,-10.},20.,-10.,60.,46.,8.,6.,10.,8.,0.,.975,24.,{-.6,1.,-.5},{0.,-.35,-1.}},
  {{17.,8.5,-9.},10.,-50.,46.,36.,8.,6.,10.,8.,0.,.975,20.,{-.6,1.,-.5},{0.,-.35,-1.}}}};

// Eye view between shots: the stance sinks out of the sight line and cants
// over, the elbow bends, and the fingers stay on the string.
struct FRest {FVector Shift;double Cant,HandCant,Heading,Slack;};
FRest Rests[2]={{{8.,0.,-11.},50.,20.,36.,.92},{{4.,2.,-5.},10.,-45.,32.,.92}};
// Boomerang carry: wrist shift, then the finger direction it settles to.
FVector Settle[2]={{7.,4.,-6.},{.80,-.34,.18}};

// Boomerang: palm towards the head, wing trailing behind the fist, then a
// near-vertical swing with a late wrist. Wrist position, finger direction,
// palm direction, elbow direction, chest heading, shoulder back and up.
struct FKey {double T;FVector Wrist,Fingers,Palm,Pole;double Heading,Back,Up;};
FKey Swing[2][5]={
 {{.10,{9.,28.,-11.},{.20,.02,.98},{.30,-.95,.05},{-.2,1.,-.6},34.,6.,3.},
  {.20,{-17.,25.,2.},{-.35,.05,.94},{.35,-.93,.10},{-.35,1.,-.25},46.,14.,8.},
  {.25,{2.,27.,13.},{0.,.05,1.},{.30,-.95,0.},{.2,1.,-.2},28.,4.,10.},
  {.30,{40.,20.,6.},{.80,-.10,.60},{-.05,-.99,-.10},{0.,1.,-.4},10.,-8.,8.},
  {.37,{36.,-2.,-34.},{.55,-.35,-.75},{-.45,-.85,.10},{-.2,1.,-.2},3.,-10.,-2.}},
 {{.10,{31.,17.,-15.},{.30,-.10,.95},{0.,-.60,.80},{-.2,1.,-.8},26.,0.,0.},
  {.20,{16.,25.,-4.},{-.05,-.05,.99},{.20,-.97,0.},{-.2,1.,-.5},34.,8.,8.},
  {.25,{33.,17.,1.},{.35,-.05,.93},{.08,-.99,0.},{-.1,1.,-.5},22.,2.,6.},
  {.30,{46.,10.,-5.},{.85,-.12,.50},{-.05,-.99,-.10},{0.,1.,-.6},10.,-8.,4.},
  {.37,{37.,-4.,-33.},{.70,-.45,-.55},{-.40,-.88,.10},{-.2,1.,-.6},6.,-8.,0.}}};

#if UE_BUILD_DEVELOPMENT
// Review aid. Lines "stance <first> <item> <20 numbers>" or
// "key <first> <index> <16 numbers>" replace a row before the first pose.
void Tune()
{
 static bool Read=false;
 if(Read)return;
 Read=true;
 FString Path;
 TArray<FString> Lines;
 if(!FParse::Value(FCommandLine::Get(),TEXT("ZeroAim8="),Path)||!FFileHelper::LoadFileToStringArray(Lines,*Path))return;
 int32 Used=0;
 for(const FString& Line:Lines){
  TArray<FString> W;
  Line.ParseIntoArrayWS(W);
  if(W.Num()<3)continue;
  const auto N=[&](int32 I){return W.IsValidIndex(I)?FCString::Atod(*W[I]):0.;};
  const auto V=[&](int32 I){return FVector(N(I),N(I+1),N(I+2));};
  const int32 View=FMath::Clamp(int32(N(1)),0,1);
  if(W[0]==TEXT("stance")&&W.Num()==23){
   Stances[View][FMath::Clamp(int32(N(2))-1,0,1)]={V(3),N(6),N(7),N(8),N(9),N(10),N(11),N(12),N(13),N(14),N(15),N(16),V(17),V(20)};
   ++Used;
  }else if(W[0]==TEXT("rest")&&W.Num()==9){
   Rests[FMath::Clamp(int32(N(1))-1,0,1)]={V(2),N(5),N(6),N(7),N(8)};++Used;
  }else if(W[0]==TEXT("settle")&&W.Num()==7){
   Settle[0]=V(1);Settle[1]=V(4);++Used;
  }else if(W[0]==TEXT("key")&&W.Num()==19){
   Swing[View][FMath::Clamp(int32(N(2)),0,4)]={N(3),V(4),V(7),V(10),V(13),N(16),N(17),N(18)};++Used;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Aim8 tuned %d rows from %s"),Used,*Path);
}
#endif

FQuat Axes(FVector X,FVector Z)
{
 X=X.GetSafeNormal();
 Z=(Z-(Z|X)*X).GetSafeNormal();
 return FMatrix(X,FVector::CrossProduct(Z,X),Z,FVector::ZeroVector).ToQuat().GetNormalized();
}
FQuat About(const FVector& Axis,double Degrees)
{
 return FQuat(Axis,FMath::DegreesToRadians(Degrees));
}
// Rotation of Q about its local X axis, in degrees within a half turn.
double Roll(const FQuat& Q)
{
 return FRotator::NormalizeAxis(FMath::RadiansToDegrees(2.*FMath::Atan2(Q.X,Q.W)));
}

struct FAimFrame
{
 FVector F,R,U;
 explicit FAimFrame(const FVector& Way)
 {
  F=Way.GetSafeNormal();
  R=FVector::CrossProduct(FVector::UpVector,F).GetSafeNormal();
  if(R.IsNearlyZero())R=FVector(-1.,0.,0.);
  U=FVector::CrossProduct(F,R);
 }
 FVector operator()(const FVector& V) const {return V.X*F+V.Y*R+V.Z*U;}
};

class FBody
{
public:
 FBody(FCompactPose& InPose):Pose(InPose),Bones(InPose.GetBoneContainer()){}
 FCompactPoseBoneIndex Find(FName Name) const
 {
  const int32 I=Bones.GetPoseBoneIndexForBoneName(Name);
  return I==INDEX_NONE?FCompactPoseBoneIndex(INDEX_NONE):Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(I));
 }
 FTransform At(FCompactPoseBoneIndex I) const
 {
  FTransform T=Pose[I];
  for(auto P=Bones.GetParentBoneIndex(I);P.GetInt()!=INDEX_NONE;P=Bones.GetParentBoneIndex(P))T=T*Pose[P];
  return T;
 }
 FVector P(FName Name) const {return At(Find(Name)).GetLocation();}
 FQuat Q(FName Name) const {return At(Find(Name)).GetRotation();}
 // Component rotation. Children keep their local pose.
 void Turn(FName Name,const FQuat& Component)
 {
  const auto I=Find(Name);
  Keep(I);
  Pose[I].SetRotation((At(Bones.GetParentBoneIndex(I)).GetRotation().Inverse()*Component).GetNormalized());
 }
 void Local(FName Name,const FQuat& Rotation,double Weight)
 {
  const auto I=Find(Name);
  if(I.GetInt()==INDEX_NONE)return;
  Keep(I);
  Pose[I].SetRotation(FQuat::Slerp(Pose[I].GetRotation(),Rotation,Weight).GetNormalized());
 }
 // Cross-fade everything that was edited with the pose it came from.
 void Blend(double Weight)
 {
  for(const auto& E:Edited)Pose[E.Key].SetRotation(FQuat::Slerp(E.Value,Pose[E.Key].GetRotation(),Weight).GetNormalized());
  Edited.Reset();
 }
 bool Has(std::initializer_list<const TCHAR*> Names) const
 {
  for(const TCHAR* N:Names)if(Find(FName(N)).GetInt()==INDEX_NONE)return false;
  return true;
 }
 FCompactPose& Pose;
 const FBoneContainer& Bones;
private:
 void Keep(FCompactPoseBoneIndex I)
 {
  if(!Edited.ContainsByPredicate([&](const auto& E){return E.Key==I;}))Edited.Emplace(I,Pose[I].GetRotation());
 }
 TArray<TPair<FCompactPoseBoneIndex,FQuat>,TInlineAllocator<40>> Edited;
};

const FName Spine[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};

// Turn the chest beside the line of the shot. Archers and throwers do this
// because a frontal chest needs more forearm roll than an elbow has.
void Chest(FBody& B,const FAimFrame& A,double Heading,double Lift,double Tilt,double Back,double Up,double BackL,double UpL,double Free)
{
 static constexpr double Share[]={.14,.32,.55,.80,1.};
 const FAimFrame Flat(FVector(A.F.X,A.F.Y,0.));
 const FVector Line=B.P(TEXT("upperarm_r"))-B.P(TEXT("upperarm_l"));
 const double Now=FMath::RadiansToDegrees(FMath::Atan2(-(Line|Flat.F),Line|Flat.R));
 const double Turn=FMath::Clamp(FRotator::NormalizeAxis(Heading-Now),-35.,62.)*Free;
 const double Lean=FMath::Clamp(Lift*.42,-20.,20.)*Free;
 FQuat Was[8];
 const FName Chain[]={Spine[0],Spine[1],Spine[2],Spine[3],Spine[4],TEXT("neck_01"),TEXT("neck_02"),TEXT("head")};
 for(int32 I=0;I<8;++I)Was[I]=B.Q(Chain[I]);
 const auto Bend=[&](double Yaw,double Pitch){return About(Flat.R,-Pitch)*About(FVector::UpVector,Yaw);};
 for(int32 I=0;I<5;++I)B.Turn(Spine[I],Bend(Turn*Share[I],Lean*Share[I])*Was[I]);
 B.Turn(Chain[5],Bend(Turn*.45,Lean*.8)*Was[5]);
 B.Turn(Chain[6],Bend(Turn*.20,Lean*.9)*Was[6]);
 // The eyes stay on the target while the body turns under them.
 const FQuat Sight=Axes(A.F,A.U)*Axes(Was[7].RotateVector(FVector::YAxisVector),Was[7].RotateVector(FVector::XAxisVector)).Inverse();
 B.Turn(Chain[7],About(A.F,Tilt)*FQuat::Slerp(FQuat::Identity,Sight,Free)*Was[7]);
 for(int32 Side=0;Side<2;++Side){
  const FName Bone=Side?TEXT("clavicle_l"):TEXT("clavicle_r");
  B.Turn(Bone,About(FVector::UpVector,Side?BackL:Back)*About(Flat.F,Side?UpL:-Up)*B.Q(Bone));
 }
}

// How far the elbow swings about the line from shoulder to wrist so that the
// hand does not have to fold at the wrist. Degrees, zero while the bend is easy.
double Relief(const FVector& Fingers,const FVector& Wrist,const FVector& Centre,const FVector& Out,const FVector& Side,double Radius,double Easy)
{
 static constexpr double Room=65.,Step=5.;
 static constexpr int32 Count=27;
 double Cost[Count];
 int32 Best=0;
 for(int32 I=0;I<Count;++I){
  const double Turn=I*Step-Room,C=FMath::DegreesToRadians(Turn);
  const FVector Fore=(Wrist-Centre-Radius*(FMath::Cos(C)*Out+FMath::Sin(C)*Side)).GetSafeNormal();
  const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Fore|Fingers,-1.,1.)));
  Cost[I]=FMath::Square(FMath::Max(0.,Bend-Easy)/10.)+.8*FMath::Square(Turn/45.);
  if(Cost[I]<Cost[Best])Best=I;
 }
 double Fine=0.;
 if(Best>0&&Best<Count-1){
  const double Curve=Cost[Best-1]-2.*Cost[Best]+Cost[Best+1];
  if(Curve>1.e-6)Fine=FMath::Clamp(.5*(Cost[Best-1]-Cost[Best+1])/Curve,-.5,.5);
 }
 return (Best+Fine)*Step-Room;
}

// Two segments and an elbow that only hinges. Wrist roll is spread later.
void Limb(FBody& B,bool Right,const FVector& Wrist,const FQuat& Hand,const FVector& Pole,bool Eye,FElbow8& Elbow)
{
 const FName Upper=Right?TEXT("upperarm_r"):TEXT("upperarm_l"),Lower=Right?TEXT("lowerarm_r"):TEXT("lowerarm_l"),End=Right?TEXT("hand_r"):TEXT("hand_l");
 const FName Knuckle=Right?TEXT("middle_01_r"):TEXT("middle_01_l");
 const FVector S=B.P(Upper);
 const double LU=B.Pose[B.Find(Lower)].GetTranslation().Size(),LF=B.Pose[B.Find(End)].GetTranslation().Size();
 const FVector Way=Wrist-S;
 const double L=FMath::Clamp(Way.Size(),FMath::Abs(LU-LF)+4.,(LU+LF)*.9985);
 const FVector N=Way.GetSafeNormal();
 FVector Out=(Pole-(Pole|N)*N).GetSafeNormal();
 const double Angle=FMath::Acos(FMath::Clamp((LU*LU+L*L-LF*LF)/(2.*LU*L),-1.,1.));
 const FVector W=S+N*L;
 if(B.Find(Knuckle).GetInt()!=INDEX_NONE){
  const FVector Fingers=Hand.RotateVector(B.Q(End).UnrotateVector(B.P(Knuckle)-B.P(End))).GetSafeNormal();
  const FVector Side=FVector::CrossProduct(N,Out);
  // Seen from outside the elbow keeps its line unless the wrist needs it.
  const double Best=Relief(Fingers,W,S+N*(LU*FMath::Cos(Angle)),Out,Side,LU*FMath::Sin(Angle),Eye?20.:32.);
  double& Held=Elbow.Turn[Right?0:1];
  bool& Known=Elbow.Known[Right?0:1];
  Held=Known?FMath::Clamp(Best,Held-Elbow.Reach,Held+Elbow.Reach):Best;
  Known=true;
  const double Turn=FMath::DegreesToRadians(Held);
  Out=FMath::Cos(Turn)*Out+FMath::Sin(Turn)*Side;
 }
 const FVector E=S+LU*(FMath::Cos(Angle)*N+FMath::Sin(Angle)*Out);
 const double Sign=Right?-1.:1.;
 const FVector XU=Sign*(E-S).GetSafeNormal(),XL=Sign*(W-E).GetSafeNormal();
 FVector Hinge=FVector::CrossProduct(XU,XL);
 if(Hinge.Size()<=.02)Hinge=FVector::CrossProduct(Out,N);
 const FQuat Fore=Axes(XL,Hinge);
 // A little of the roll belongs to the elbow end of the forearm.
 const double Twist=Roll((Fore*WristBase).Inverse()*Hand);
 B.Turn(Upper,Axes(XU,Hinge));
 B.Turn(Lower,Fore*About(FVector::XAxisVector,Twist*.12));
 B.Turn(End,Hand);
}

void Bow(FBody& B,const FAim8& G,FElbow8& Elbow)
{
 FStance S=Stances[G.First?1:0][G.Item==2?1:0];
 if(G.First&&G.Low>0.f){
  const auto& L=Rests[G.Item==2?1:0];
  const double W=FMath::SmoothStep(0.f,1.f,G.Low);
  S.Anchor+=L.Shift*W;
  S.Cant=FMath::Lerp(S.Cant,L.Cant,W);
  S.HandCant=FMath::Lerp(S.HandCant,L.HandCant,W);
  S.Ready=FMath::Lerp(S.Ready,L.Heading,W);
  S.Slack=FMath::Lerp(S.Slack,L.Slack,W);
 }
 S.Anchor+=G.Sway*(1.-.7*G.Draw);
 const FVector Head=B.P(TEXT("head")),From=G.First?G.Level:Head;
 const double Size=B.Pose[B.Find(TEXT("lowerarm_r"))].GetTranslation().Size()/27.6;
 FAimFrame A(G.Target-From);
 if(G.First)A=FAimFrame(FVector(A.F.X,A.F.Y,0.));
 const double Lift=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(A.F.Z,-1.,1.)));
 const double Ease=G.Draw*G.Draw*(3.-2.*G.Draw);
 Chest(B,A,FMath::Lerp(S.Ready,S.Heading,Ease),Lift,S.Tilt*Ease,S.Back*Ease,S.Up,S.BackL,S.UpL,1.);
 const FVector Origin=G.First?G.Level:B.P(TEXT("head"));
 const FVector Full=Origin+A(S.Anchor*(G.First?1.:Size));
 // Converge on the target from the string, not from the eye.
 if(!G.First)A=FAimFrame(G.Target-Full);
 const auto Tilted=[&](double Degrees){
  const double C=FMath::DegreesToRadians(Degrees);
  return FMath::Cos(C)*A.U+FMath::Sin(C)*A.R;
 };
 const FVector Up=Tilted(S.Cant),UpHand=Tilted(S.HandCant);
 const FQuat Grip=G.Mount.GetRotation().Inverse();
 const FVector Lever=G.Mount.GetLocation(),Shoulder=B.P(TEXT("upperarm_l"));
 const double K=G.Mount.GetScale3D().GetAbs().Dot(FVector(1./3.,1./3.,1./3.));
 const double Arm=B.Pose[B.Find(TEXT("lowerarm_l"))].GetTranslation().Size()+B.Pose[B.Find(TEXT("hand_l"))].GetTranslation().Size();
 const bool Fork=G.Item==2;
 FQuat HandL;
 const auto Place=[&](double Length){
  if(Fork){
   const FQuat D=FMatrix(A.F,FVector::CrossProduct(Up,A.F),Up,FVector::ZeroVector).ToQuat();
   HandL=D*Grip;
   return Full+A.F*Length-D.RotateVector(FVector(0.,0.,13.*G.Mount.GetScale3D().Z))-HandL.RotateVector(Lever);
  }
  const FVector At=Full+A.F*Length;
  FVector X=-A.F,C;
  FQuat Q;
  for(int32 I=0;I<3;++I){
   Q=Axes(X,Up);
   C=At-Q.RotateVector(FVector(-8.5*K,3.6*K+.75,5.*K));
   X=-(C-(Full-Q.RotateVector(FVector(0.,0.,5.*K))));
  }
  HandL=Q*Grip;
  return C-Q.RotateVector(FVector(-8.5*K,0.,0.))-HandL.RotateVector(Lever);
 };
 double Low=10.,High=100.;
 for(int32 I=0;I<16;++I){
  const double Mid=.5*(Low+High);
  if((Place(Mid)-Shoulder).Size()<Arm*S.Slack)Low=Mid;else High=Mid;
 }
 const FVector WristL=Place(Low);
 // The front arm sets the line first. The string then travels along it.
 const double Length=FMath::Lerp(FMath::Min(S.Rest,Low),Low,Ease);
 const FVector Follow=G.Loose*(-7.*A.F+3.5*A.R-1.*A.U)*(G.First?.55:1.);
 const FVector Point=Full+A.F*(Low-Length)+Follow;
 const FQuat HandR=Axes(-A.F,UpHand);
 const FVector Reach=(Fork?PinchPoint:HookPoint)*G.Hand;
 Limb(B,true,Point-HandR.RotateVector(Reach),HandR,A(S.PoleR),G.First,Elbow);
 Limb(B,false,WristL,HandL,A(S.PoleL),G.First,Elbow);
 const FQuat* Table=Fork?Pinch:Hook;
 for(int32 I=0;I<UE_ARRAY_COUNT(Digits);++I)B.Local(Digits[I],Table[I],1.-G.Loose);
}

void Throw(FBody& B,const FAim8& G,FElbow8& Elbow)
{
 const auto& Keys=Swing[G.First?1:0];
 FAimFrame A(G.Target-(G.First?G.Level:B.P(TEXT("head"))));
 // The swing follows the shot in height without tipping the whole arc over.
 const double Lift=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(A.F.Z,-1.,1.)));
 A=FAimFrame(FVector(A.F.X,A.F.Y,G.First?0.:FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Lift*.7,-28.,34.)))*A.F.Size2D()));
 const double T=FMath::Clamp(double(G.Key),Keys[0].T,Keys[4].T);
 int32 I=0;
 while(I<3&&T>=Keys[I+1].T)++I;
 const double Span=Keys[I+1].T-Keys[I].T,X=(T-Keys[I].T)/Span;
 // The arm rests at both ends and at the top of the back swing.
 const auto Slope=[&](int32 K,auto Read){
  using V=decltype(Read(Keys[0]));
  return K==0||K==1||K==4?V(Read(Keys[0])*0.):V((Read(Keys[K+1])-Read(Keys[K-1]))/(Keys[K+1].T-Keys[K-1].T));
 };
 const auto Curve=[&](auto Read){
  const double X2=X*X,X3=X2*X;
  return Read(Keys[I])*(2*X3-3*X2+1)+Slope(I,Read)*((X3-2*X2+X)*Span)+Read(Keys[I+1])*(-2*X3+3*X2)+Slope(I+1,Read)*((X3-X2)*Span);
 };
 const double Heading=Curve([](const FKey& K){return K.Heading;});
 const double Back=Curve([](const FKey& K){return K.Back;}),Up=Curve([](const FKey& K){return K.Up;});
 // A full-body step already carries the trunk. Only the arm is rebuilt then.
 const double Free=1.-G.Step;
 Chest(B,A,Heading,Lift,0.,Back,Up,0.,0.,Free);
 const double Size=(B.Pose[B.Find(TEXT("lowerarm_r"))].GetTranslation().Size()+B.Pose[B.Find(TEXT("hand_r"))].GetTranslation().Size())/53.32;
 const FVector Origin=G.First?G.Level:B.P(TEXT("head"));
 const double Down=G.First?FMath::SmoothStep(0.f,1.f,G.Low):0.;
 const FVector Wrist=Origin+A(Curve([](const FKey& K){return K.Wrist;})*(G.First?1.:Size)+Settle[0]*Down+G.Sway);
 const FVector Fingers=A(FMath::Lerp(Curve([](const FKey& K){return K.Fingers;}),Settle[1],Down)).GetSafeNormal();
 const FVector Palm=A(Curve([](const FKey& K){return K.Palm;}));
 // Fingers run along -X and the palm faces +Y.
 const FVector Y=(Palm-(Palm|Fingers)*Fingers).GetSafeNormal();
 const FQuat Hand=FMatrix(-Fingers,Y,FVector::CrossProduct(-Fingers,Y),FVector::ZeroVector).ToQuat().GetNormalized();
 Limb(B,true,Wrist,Hand,A(Curve([](const FKey& K){return K.Pole;})),G.First,Elbow);
}

// Hold the arms in the frame of the eye when the look leaves the horizon.
void Frame(FBody& B,const FAim8& G)
{
 const FQuat Tip=About(FVector(1.,0.,0.),G.Pitch);
 for(const FName Bone:{FName(TEXT("clavicle_l")),FName(TEXT("clavicle_r"))}){
  const auto I=B.Find(Bone);
  auto T=B.At(I);
  T.SetLocation(G.Lens+Tip.RotateVector(T.GetLocation()-G.Level-FVector(0.,0.,34.*FMath::SmoothStep(0.f,1.f,G.Dip))));
  T.SetRotation((Tip*T.GetRotation()).GetNormalized());
  B.Pose[I]=T.GetRelativeTransform(B.At(B.Bones.GetParentBoneIndex(I)));
  B.Pose[I].NormalizeRotation();
 }
}

// The sample clips never drive the two twist joints of the MetaHuman forearm,
// so a rolled wrist used to wring the sleeve at the cuff.
void Spread(FBody& B)
{
 for(int32 Side=0;Side<2;++Side){
  const auto Hand=B.Find(Side?TEXT("hand_l"):TEXT("hand_r"));
  const auto Near=B.Find(Side?TEXT("lowerarm_twist_02_l"):TEXT("lowerarm_twist_02_r"));
  const auto Far=B.Find(Side?TEXT("lowerarm_twist_01_l"):TEXT("lowerarm_twist_01_r"));
  if(Hand.GetInt()==INDEX_NONE)continue;
  const double Turn=Roll(B.Pose[Hand].GetRotation()*WristBase.Inverse());
  if(Near.GetInt()!=INDEX_NONE)B.Pose[Near].SetRotation(About(FVector::XAxisVector,Turn*.34));
  if(Far.GetInt()!=INDEX_NONE)B.Pose[Far].SetRotation(About(FVector::XAxisVector,Turn*.70));
 }
}
}

FTransform Carry(int32 Slot,const FVector& Scale,double Hand)
{
 if(Slot==18)return FTransform(FQuat::Identity,PinchPoint*Hand,FVector(PelletScale));
 return FTransform(ArrowRoll,HookPoint*Hand-ArrowRoll.RotateVector(Nock*Scale),Scale);
}

double Twang(double Age)
{
 return Age<0.||Age>.6?0.:-2.4*FMath::Exp(-10.*Age)*FMath::Cos(74.*Age);
}

void Advance(FAim8& G,const FDrive8& D,const USkeletalMeshComponent& Body,float Step,float Dt)
{
#if UE_BUILD_DEVELOPMENT
 Tune();
#endif
 G.Live=D.Valid&&D.Ready&&!D.Fallen&&!D.Showcase&&D.Mounted;
 if(!G.Live){G.Raise=G.Draw=G.Loose=G.Fade=G.Dip=0.f;G.Item=G.Shown=INDEX_NONE;return;}
 const auto& Base=Body.GetComponentTransform();
 const bool Cut=G.First!=D.First;
 G.First=D.First;
 G.Clock+=Dt;
 G.Pitch=D.Pitch;
 G.Hand=D.Hand;
 G.Step=Step;
 G.Target=Base.InverseTransformPosition(D.Target);
 G.Lens=Base.InverseTransformPosition(D.Lens);
 G.Level=Base.InverseTransformPosition(D.Level);
 const float T=FMath::Clamp(D.PoseTime,0.f,.5f);
 // A new tool, or the end of a follow-through in the eye view, where the
 // sheet jumps back to its first key.
 if(G.Shown==INDEX_NONE||Cut)G.Fade=0.f;
 else if(G.Shown!=D.Item||(D.First&&G.Past-T>.15f)){++G.Turnover;G.Fade=1.f;}
 else G.Fade=FMath::Max(0.f,G.Fade-Dt/.24f);
 G.Shown=D.Item;
 G.Past=T;
 G.Dip=!D.First||Cut?0.f:D.Swap>.58f?FMath::Min(1.f,G.Dip+Dt/.14f):FMath::Max(0.f,G.Dip-Dt/.2f);
 const bool Stance=D.Item>=1&&D.Item<=3;
 // A new tool waits until the outgoing stance is down.
 if(G.Item!=D.Item&&(G.Raise<=.02f||G.Item==INDEX_NONE||Cut)){
  G.Item=D.Item;
  G.Raise=G.Draw=G.Loose=0.f;
  G.Key=.1f;
 }
 const bool Same=G.Item==D.Item;
 if(Same)G.Mount=D.Mount;
 // The eye view keeps its own carry. Walking, breathing and a quick look
 // reach the hands as lag, never as an error between hand and tool.
 G.Low=G.First?FMath::FInterpConstantTo(Cut?1.f:G.Low,T<.1f?1.f-T*10.f:T<.385f?0.f:FMath::SmoothStep(.385f,.5f,T),Dt,5.5f):0.f;
 G.Sway=FVector::ZeroVector;
 if(G.First&&Dt>1.e-4f){
  const FVector At=Base.GetLocation();
  const FRotator Facing=(D.Target-D.Lens).Rotation();
  const double Pace=Cut?0.:FMath::Min(720.,(At-G.Was).Size2D()/Dt);
  G.Pace=FMath::FInterpTo(G.Pace,Pace<700.?Pace:G.Pace,Dt,8.);
  G.Phase=FMath::Fmod(G.Phase+UE_DOUBLE_PI*G.Pace*Dt/FMath::Lerp(72.,128.,FMath::Clamp(G.Pace/600.,0.,1.)),UE_DOUBLE_TWO_PI);
  G.Breath=FMath::Fmod(G.Breath+Dt*1.5,UE_DOUBLE_TWO_PI);
  const auto Rate=[&](double Now,double Before){return Cut?0.:FMath::Clamp(FRotator::NormalizeAxis(Now-Before)/Dt,-300.,300.);};
  G.DragYaw=FMath::FInterpTo(G.DragYaw,Rate(Facing.Yaw,G.LookWas.Yaw),Dt,9.);
  G.DragPitch=FMath::FInterpTo(G.DragPitch,Rate(Facing.Pitch,G.LookWas.Pitch),Dt,9.);
  G.Was=At;
  G.LookWas=Facing;
  const double Gait=FMath::Clamp(G.Pace/480.,0.,1.25);
  G.Sway=FVector(.35*Gait*FMath::Cos(2.*G.Phase),1.15*Gait*FMath::Sin(G.Phase)-.011*G.DragYaw,
                 -.85*Gait*FMath::Square(FMath::Sin(G.Phase))+.22*FMath::Sin(G.Breath)-.009*G.DragPitch);
 }
 const float Want=!Same||!Stance?0.f:G.First?1.f:T<.1f?T*10.f:T<.385f?1.f:1.f-FMath::SmoothStep(.385f,.5f,T);
 G.Raise=Want>G.Raise?FMath::Min(Want,G.Raise+Dt/.17f):FMath::Max(Want,G.Raise-Dt/.13f);
 if(!Same)return;
 const float Pull=FMath::Clamp((T-.1f)*10.f,0.f,1.f);
 if(T<.3f||D.HandOff||D.Charging){
  // Do not pull the string before the front arm is up.
  const float Allowed=FMath::SmoothStep(.55f,1.f,G.Raise);
  G.Draw=FMath::FInterpConstantTo(G.Draw,FMath::Min(Pull,Allowed),Dt,D.HandOff?14.f:7.f);
  G.Loose=FMath::Max(0.f,G.Loose-Dt/.08f);
 }else G.Loose=FMath::Min(1.f,G.Loose+Dt/.07f);
 G.Key=T<.1f?.1f:T>.3f||D.HandOff?T:FMath::FInterpConstantTo(FMath::Min(G.Key,.2f),T,Dt,.5f);
}
}

void FAimProxy8::Handover(FCompactPose& Pose)
{
 const FBoneContainer& Bones=Pose.GetBoneContainer();
 if(Links.IsEmpty()||Bound!=Bones.GetSerialNumber()){
  Bound=Bones.GetSerialNumber();
  Links.Reset();Last.Reset();Shift.Reset();
  const auto Add=[&](const FString& Name){
   const int32 I=Bones.GetPoseBoneIndexForBoneName(FName(*Name));
   if(I==INDEX_NONE)return;
   const auto C=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(I));
   if(C.GetInt()!=INDEX_NONE)Links.Add(C);
  };
  // The torso turns back with the arms, or the shoulders jump without them.
  for(const TCHAR* Back:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")})Add(Back);
  for(const TCHAR* Side:{TEXT("_l"),TEXT("_r")}){
   for(const TCHAR* Part:{TEXT("clavicle"),TEXT("upperarm"),TEXT("lowerarm"),TEXT("hand")})Add(FString(Part)+Side);
   for(const TCHAR* Digit:{TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
    for(const TCHAR* Joint:{TEXT("_metacarpal"),TEXT("_01"),TEXT("_02"),TEXT("_03")})Add(FString(Digit)+Joint+Side);
  }
 }
 const bool Known=Last.Num()==Links.Num();
 if(Seen!=Aim.Turnover){
  Seen=Aim.Turnover;
  Shift.Reset();
  if(Known)for(int32 I=0;I<Links.Num();++I)Shift.Add((Last[I]*Pose[Links[I]].GetRotation().Inverse()).GetNormalized());
 }
 const double Weight=Aim.Live&&Aim.Fade>0.f?FMath::SmoothStep(0.f,1.f,Aim.Fade):0.;
 if(Weight<=0.)Shift.Reset();
 Last.SetNum(Links.Num());
 for(int32 I=0;I<Links.Num();++I){
  auto& T=Pose[Links[I]];
  if(Shift.IsValidIndex(I))T.SetRotation((FQuat::Slerp(FQuat::Identity,Shift[I],Weight)*T.GetRotation()).GetNormalized());
  Last[I]=T.GetRotation();
 }
}

bool FAimProxy8::Evaluate_WithRoot(FPoseContext& Output,FAnimNode_Base* Root)
{
 EvaluateAnimationNode_WithRoot(Output,Root);
 using namespace Aim8;
 FBody B(Output.Pose);
 if(!B.Has({TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),TEXT("neck_02"),TEXT("head"),
            TEXT("clavicle_l"),TEXT("clavicle_r"),TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("lowerarm_l"),TEXT("lowerarm_r"),TEXT("hand_l"),TEXT("hand_r")}))return true;
 if(Aim.Live){
  if(Aim.Raise>0.f&&Aim.Item>=1){
   Elbow.Reach=420.*FMath::Clamp(Aim.Clock-Was,0.,.1);
   if(Aim.Item==3)Throw(B,Aim,Elbow);else Bow(B,Aim,Elbow);
   B.Blend(FMath::SmoothStep(0.f,1.f,Aim.Raise));
  }else Elbow=FElbow8();
  Was=Aim.Clock;
 }
 Handover(Output.Pose);
 if(Aim.Live&&Aim.First)Frame(B,Aim);
 Spread(B);
 return true;
}
