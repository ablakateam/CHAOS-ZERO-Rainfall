#pragma once
// Unreal cm, seconds, kg, radians. All angular vectors are world-space.
namespace Dynamics37 {
inline FVector Safe(const FVector& V,double Ceiling)
{
 return V.ContainsNaN()||!FMath::IsFinite(V.SizeSquared())?FVector::ZeroVector:V.GetClampedToMaxSize(Ceiling);
}
// Only excess slide speed sees this drag. Integrate it analytically so that
// a solver eviction is continuous even at high speed or under frame spikes.
inline FVector Travel(FVector& V,double Seconds,double Gravity,bool Heavy,double Limit=545.)
{
 FVector Delta=V*Seconds;
 const double Lateral=V.Size2D();
 if(Heavy&&Lateral>Limit){
  constexpr double K=7.;
  const double Decay=FMath::Exp(-K*Seconds);
  const FVector Excess=FVector(V.X,V.Y,0.)*((Lateral-Limit)/Lateral);
  V-=Excess*(1.-Decay);
  Delta+=Excess*((1.-Decay)/K-Seconds);
 }
 Delta.Z+=.5*Gravity*Seconds*Seconds;
 V.Z+=Gravity*Seconds;
 return Delta;
}
inline FQuat Rotate(const FQuat& Q,const FVector& W,double Seconds)
{
 const double Rate=W.Size();
 return Rate>1.e-8?(FQuat(W/Rate,Rate*Seconds)*Q).GetNormalized():Q.GetNormalized();
}

// Conservative advancement of a vertical capsule relative to an oriented
// box. At each time find the nearest point of the capsule's axis to the
// box. Squared axis distance is convex, so its derivative brackets the
// minimum. The speed bound includes translation and the fastest corner.
// Inputs and outputs are world positions, including both moving centers.
inline bool FirstBoxContact(const FVector& From,const FVector& To,
                            const FTransform& Before,const FTransform& After,
                            const FVector& Extent,double Radius,double Half,
                            double& T,FVector& Point,FVector& Normal)
{
 const FVector Travel=After.GetLocation()-Before.GetLocation();
 const double Bound=((To-From)-Travel).Size()+
    Extent.Size()*Before.GetRotation().AngularDistance(After.GetRotation());
 T=0.;
 for(int I=0;I<96&&T<=1.;++I){
  const FQuat Q=FQuat::Slerp(Before.GetRotation(),After.GetRotation(),T);
  const FVector Pivot=Before.GetLocation()+Travel*T;
  const FVector Origin=Q.UnrotateVector(FMath::Lerp(From,To,T)-Pivot);
  const FVector Axis=Q.UnrotateVector(FVector::UpVector);
  double Lo=Radius-Half,Hi=Half-Radius;
  for(int K=0;K<21;++K){
   const double Mid=.5*(Lo+Hi);
   const FVector P=Origin+Axis*Mid;
   if((P-P.ComponentMax(-Extent).ComponentMin(Extent)).Dot(Axis)>0.)Hi=Mid;
   else Lo=Mid;
  }
  const FVector P=Origin+Axis*(.5*(Lo+Hi));
  const FVector Surface=P.ComponentMax(-Extent).ComponentMin(Extent);
  const double Gap=(P-Surface).Size()-Radius;
  if(Gap<=.01){
   Point=Pivot+Q.RotateVector(Surface);
   Normal=Q.RotateVector(P-Surface).GetSafeNormal();
   return true;
  }
  if(Gap>.01+(1.-T)*Bound||Bound<=1.e-8)return false;
  T+=(Gap-.0001)/Bound;
 }
 return false;
}
// A frictionless normal impulse against a free oriented box. Contact lever
// arm includes velocity due to rotation; separating contacts add no energy.
inline void Contact(FVector& Push,FVector& Turn,const FVector& Size,const FQuat& Q,
                    double Mass,const FVector& Arm,const FVector& N,const FVector& Relative)
{
 Push=Turn=FVector::ZeroVector;
 const double Closing=-Relative.Dot(N);
 if(Closing<=0.||!FMath::IsFinite(Closing)||Mass<=0.||!FMath::IsFinite(Mass))return;
 const FVector Sq=Size*Size;
 const FVector I=FVector(Sq.Y+Sq.Z,Sq.Z+Sq.X,Sq.X+Sq.Y).ComponentMax(FVector(1.))*(Mass/12.);
 const FVector Lever=Arm^N;
 const FVector Inv=Q.RotateVector(Q.UnrotateVector(Lever)/I);
 // 4 kg effective game contact, restitution 0.18. N points out of the target.
 const double J=1.18*Closing/(.25+1./Mass+FMath::Max(0.,Lever.Dot(Inv)));
 Push=Safe(-N*(J/Mass),950.);
 Turn=Safe(-Inv*J,9.);
}
}
