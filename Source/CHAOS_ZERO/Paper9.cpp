// R9. Loose paper in the street wind. Sheets lift off in a gust, bend and tumble,
// slide out along the wet asphalt and jump aside when a body or a blast goes by.
// The bending itself is in M_Sheet9, driven by three floats per sheet.
#include "City37.h"
#include "Zero.h"
#include "Rival8.h"
#include "Components/InstancedStaticMeshComponent.h"

void FCityLife37::Gust9(const FVector& At,double Power)
{
 constexpr double Reach=1500.;
 for(auto& S:Sheets9){
  const FVector Out=S.P-At;
  const double R=Out.Size2D();
  if(R>Reach)continue;
  const double K=FMath::Square(1.-R/Reach)*Power;
  S.V+=(Out*FVector(1.,1.,0.)).GetSafeNormal()*K*(.8+.4*S.Luck)+FVector(0.,0.,K*(.35+.5*S.Luck));
  S.Spin+=FVector(S.Luck-.5,.5-S.Luck*.7,.4)*K*.03;
  S.Down=false;
 }
}

void FCityLife37::Paper9(AZeroRunner& G,const FVector& Lens,float Delta)
{
 auto* C=Paper.Get();
 if(!C)return;
 const int32 Want=G.Quality<1?20:G.Quality==1?32:44;
 const double T=G.StreetClock,Dt=FMath::Clamp(double(Delta),0.,.05);
 constexpr double Range=2700.;
 const auto Place=[&](FSheet9& S,bool First){
  for(int32 Try=0;Try<8;++Try){
   const double A=Dice9.FRandRange(0.f,6.2831f),R=First?Dice9.FRandRange(260.f,float(Range)*.95f):Dice9.FRandRange(1900.f,float(Range)*.95f);
   FVector P(Lens.X+R*FMath::Cos(A),Lens.Y+R*FMath::Sin(A),0.);
   // Only over the two carriageways and their pavements.
   if(FMath::Min(FMath::Abs(P.X),FMath::Abs(P.Y))>800.||FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>4850.)continue;
   S=FSheet9();
   S.Luck=Dice9.FRand();S.Phase=Dice9.FRandRange(0.f,6.28f);S.Page=Dice9.RandRange(0,7);
   const int32 Kind=S.Page>=6?2:S.Page>=2?1:0;
   S.Size=(Kind==0?FVector2D(56.,40.):Kind==1?FVector2D(30.,21.5):FVector2D(17.,8.5))*Dice9.FRandRange(.9f,1.12f);
   P.Z=G.PavingZ(P)+.7;
   S.Down=Dice9.FRand()<.6f;
   if(!S.Down)P.Z+=Dice9.FRandRange(20.f,190.f);
   S.P=P;S.Q=FQuat(FVector::UpVector,A*3.);
   S.Alive=true;
   return;
  }
  S.Alive=false;
 };
 if(Sheets9.Num()!=Want){
  Dice9.Initialize(90417);
  Sheets9.SetNum(Want);
  for(auto& S:Sheets9)Place(S,true);
 }
 struct FMover{FVector P,V;double S;};
 TArray<FMover,TInlineAllocator<2>> Bodies;
 const auto Mover=[&](const FVector& P,const FVector& V){Bodies.Add({P,V*FVector(1.,1.,0.),V.Size2D()});};
 if(G.Screen==EScreen::Run){
  Mover(G.GetActorLocation(),G.GetVelocity());
  if(G.Versus8&&G.Rival8&&G.Rival8->Alive())Mover(G.Rival8->Centre(),G.Rival8->Speed());
 }
 TArray<FTransform> Poses;
 TArray<float> Data;
 Poses.Reserve(Want);Data.Reserve(Want*3);
 for(auto& S:Sheets9){
  if(!S.Alive||FVector::DistSquared2D(S.P,Lens)>FMath::Square(Range)){Place(S,false);if(!S.Alive)continue;}
  // Turbulence in the street canyon on top of the shared gust front.
  const double Hum=S.Phase+T;
  FVector Air=G.Wind37*(.72+.36*FMath::Sin(S.P.X*.0041+S.P.Y*.0033-T*1.3))
   +FVector(64.*FMath::Sin(S.P.Y*.0087+T*1.31)+38.*FMath::Sin(S.P.X*.013-T*2.3+S.Phase),
            72.*FMath::Cos(S.P.X*.0071-T*1.07)+35.*FMath::Sin(S.P.Y*.015+T*1.9+S.Phase),0.);
  const double Blow=Air.Size2D();
  Air.Z=FMath::Clamp((Blow-150.)*1.05,-60.,190.)*(.6+.8*S.Luck)+58.*FMath::Sin(Hum*2.7+S.P.X*.01);
  for(const auto& B:Bodies){
   const FVector Out=S.P-B.P;
   const double R=Out.Size2D();
   if(R>185.||B.S<140.||FMath::Abs(Out.Z)>210.)continue;
   const double K=(1.-R/185.)*FMath::Min(1.,Dt*13.);
   S.V+=((Out*FVector(1.,1.,0.)).GetSafeNormal()*.72+B.V.GetSafeNormal()*.55)*B.S*K+FVector(0.,0.,B.S*.62*K);
   S.Spin+=FVector(S.Luck-.4,.6-S.Luck,.5)*6.*K;
   S.Down=false;
  }
  const double Floor=G.PavingZ(S.P)+.7;
  if(S.Down){
   // Damp stock clings. A sheet waits for its own threshold, then goes.
   const double Edge=192.+88.*S.Luck;
   S.V=FMath::VInterpTo(S.V,Blow>Edge*.86?Air*FVector(.42,.42,0.):FVector::ZeroVector,Dt,3.2);
   S.P+=S.V*Dt;S.P.Z=Floor;
   if(Blow>Edge&&FMath::Frac(FMath::Sin(Hum*12.9898)*43758.5453)<Dt*1.7){
    S.Down=false;
    S.V+=FVector(0.,0.,120.+150.*S.Luck);
    S.Spin=FVector(FMath::Sin(S.Phase),FMath::Cos(S.Phase),.3)*(2.2+3.*S.Luck);
   }
   const FVector Up=S.Q.GetAxisZ();
   const FQuat Flat=FQuat::FindBetweenNormals(Up,Up.Z<0.?FVector::DownVector:FVector::UpVector)*S.Q;
   S.Q=FQuat::Slerp(S.Q,FQuat(FVector::UpVector,S.V.Size2D()*.004*Dt*(S.Luck-.5))*Flat,FMath::Min(1.,Dt*11.)).GetNormalized();
   S.Bend=FMath::FInterpTo(S.Bend,.10f+float(FMath::Clamp((Blow-110.)/420.,0.,.34)),float(Dt),5.f);
  }else{
   // Broadside it hangs on the air, edge-on it slips through.
   const double Face=FMath::Abs(S.Q.GetAxisZ().Z),Drag=3.4+3.8*Face;
   S.V+=((Air-S.V)*Drag+FVector(0.,0.,-980.)+S.Q.GetAxisX()*FMath::Sin(Hum*3.9)*210.)*Dt;
   S.P+=S.V*Dt;
   const FVector Roll=FVector::CrossProduct(FVector::UpVector,Air)*.017+FVector(FMath::Sin(Hum*2.1),FMath::Cos(Hum*1.7),FMath::Sin(Hum*.9))*1.9;
   S.Spin=FMath::VInterpTo(S.Spin,Roll,Dt,1.9);
   const double W=S.Spin.Size();
   if(W>.001)S.Q=(FQuat(S.Spin/W,FMath::Min(W,14.)*Dt)*S.Q).GetNormalized();
   S.Bend=FMath::FInterpTo(S.Bend,float(FMath::Clamp(.42+.0021*(Air-S.V).Size(),.42,1.)),float(Dt),6.f);
   if(S.P.Z<=Floor){S.P.Z=Floor;S.Down=true;S.V.Z=0.;S.V*=.55;}
  }
  // House walls. Sheets slide along them.
  for(const auto& W:Walls9){
   if(!G.City.IsValidIndex(W.Section)||G.City[W.Section].Down)continue;
   const FVector D=S.P-W.Center;
   const double X=W.Half.X-FMath::Abs(D.X),Y=W.Half.Y-FMath::Abs(D.Y);
   if(X<=0.||Y<=0.)continue;
   if(X<Y){S.P.X+=X*FMath::Sign(D.X);S.V.X*=-.2;}else{S.P.Y+=Y*FMath::Sign(D.Y);S.V.Y*=-.2;}
  }
  const double Skim=S.Down?S.Size.X*.03*S.Bend:0.;
  Poses.Emplace(S.Q,S.P+FVector(0.,0.,Skim),FVector(S.Size.X,S.Size.Y,100.)*.01);
  // The curl always rises from the ground, whichever face is down.
  const double Rise=S.Bend*S.Size.X*(S.Down&&S.Q.GetAxisZ().Z<0.?-1.:1.);
  Data.Append({float(Rise),float(S.Phase),float(S.Page)});
 }
 if(C->GetInstanceCount()!=Poses.Num()){
  C->ClearInstances();
  C->SetNumCustomDataFloats(3);
  if(Poses.Num())C->AddInstances(Poses,false,false,false);
 }
 for(int32 I=0;I<Poses.Num();++I)C->SetCustomData(I,MakeArrayView(Data.GetData()+3*I,3),false);
 if(Poses.Num())C->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}
