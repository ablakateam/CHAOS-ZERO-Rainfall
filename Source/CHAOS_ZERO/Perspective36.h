#pragma once
#include "Zero.h"

// Forward lean on a downward glance keeps the front of the jacket at the
// lower edge of the picture. The view is independent of the animated head.
namespace CourierView
{
// Also called when the follow or impact camera activates after pose sampling.
void SyncView(AZeroRunner& Runner,bool Immersive);

inline FVector Lens(const AZeroRunner& Runner)
{
 const double Down=FMath::SmoothStep(24.,84.,-Runner.Look.Pitch);
 const double Move=FMath::Clamp(Runner.GetVelocity().Size2D()/605.,0.,1.);
 const double Z=67.6-3.6*Down+.16*sin(Runner.Clock*2.07)
     +.52*Move*sin(Runner.Stride*2.)-.9*Runner.LandingLoad*exp(-Runner.LandingAge*18.);
 const FRotator Heading(0.,Runner.Look.Yaw,0.);
 const double EyeOffset=Runner.Item44==3?1.5:10.5;
 return Runner.GetActorLocation()+Heading.RotateVector({EyeOffset+12.5*Down,.35*Move*sin(Runner.Stride),Z});
}
}
