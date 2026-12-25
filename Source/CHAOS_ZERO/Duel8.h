#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Rival8.h"

// Pieces of a front or a bridge carry this tag in a duel. Only they can end a
// round, and only while they come down or slide at speed. Vans, kiosks and a
// slab that rolls to rest cost the fighter a step instead.
namespace Weight8
{
inline const FName Tag(TEXT("Heavy8"));
inline bool Lethal(const UActorComponent& C,const FVector& Velocity,double Above)
{
 return C.ComponentHasTag(Tag)&&(Velocity.Size()>540.||(Velocity.Z<-190.&&Above>12.));
}
}

// One match against AXIOM. Best of three. Falling structure ends a round at
// once. A thrown item takes health, and the last of it ends the round as well.
// Times marked "real" ignore slow motion.
struct FDuel8
{
 static constexpr int32 Magazine=6;
 static constexpr float Reload=2.6f,CountTime=3.2f,SuddenAt=50.f,LimitAt=110.f;
 static constexpr float CloseShot=1.55f,BurialTime=5.2f;

 EStage8 Stage=EStage8::Off;
 int32 Round=1,Need=2,Wins[2]={0,0},Winner=INDEX_NONE;
 float Age=0.f;          // Real seconds in this stage.
 float Clock=0.f;        // Game seconds of fighting.
 float Refill=0.f,Stun=0.f,NextDrop=0.f;
 float HurtAge=9.f,HitAge=9.f;
 FVector HurtFrom=FVector::ForwardVector;
 int32 Beat=0,Landed=0,Taken=0;
 // R12. Health, the same for both. The harder a weapon is to hit with, the more it takes.
 // Two stones, three pellets, four arrows or six boomerangs thrown with full strength.
 static constexpr float Whole=100.f,HeadMore=1.5f,LowAt=30.f;
 static constexpr int32 Rubble=4; // After the four weapons: small debris.
 static float Bite(int32 Tool)
 {
  static constexpr float Most[]={50.f,25.f,34.f,17.f};
  return Most[FMath::Clamp(Tool,0,3)];
 }
 static float Bite(int32 Tool,float Power,bool Head)
 {
  return Bite(Tool)*FMath::Lerp(.4f,1.f,FMath::Clamp(Power/.9f,0.f,1.f))*(Head?HeadMore:1.f);
 }
 float Life[2]={Whole,Whole},Shown[2]={Whole,Whole};
 float LossAge[2]={9.f,9.f},Loss[2]={0.f,0.f},GritAge[2]={9.f,9.f};
 bool OnHead[2]={false,false};
 int32 Felled=INDEX_NONE,FelledBy=INDEX_NONE; // The weapon and the side that took the last of it. None: a front did it.
 FString Told(int32 Who) const
 {
  static const TCHAR* Things[]={TEXT("STONE"),TEXT("ARROW"),TEXT("SLINGSHOT"),TEXT("BOOMERANG")};
  if(Felled==Rubble)return Who?TEXT("THE CITY WORE AXIOM DOWN"):TEXT("THE CITY WORE YOU DOWN");
  if(FelledBy>1)return Who?TEXT("YOUR PAST TOOK AXIOM DOWN"):TEXT("AXIOM'S PAST TOOK YOU DOWN");
  const FString Thing(Things[FMath::Clamp(Felled,0,3)]);
  return Who?TEXT("YOUR ")+Thing+TEXT(" TOOK AXIOM DOWN"):TEXT("AXIOM'S ")+Thing+TEXT(" TOOK YOU DOWN");
 }
 bool Sudden=false;
 // Rubble that comes down on the opponent once the blow has carried him.
 static constexpr int32 Load=9;
 float PourAt=-1.f;
 int32 Poured=0;
 FVector HipWas=FVector::ZeroVector,Slide=FVector::ZeroVector;
 // A quiet street gives way by itself, near each side in turn.
 static constexpr float QuietAt=14.f;
 // A struck front groans before it lets go, long enough to run clear of it.
 static constexpr float Groan=1.15f;
 float Sift=0.f;
 float OwnAge=0.f; // Seconds since the player went under, in real time.
 float Quiet=0.f,TremorAge=9.f;
 // From sudden death on, slabs from the roofs, at each side in turn.
 static constexpr float SkyFall=1.75f,HeatAt=70.f;
 float Heat() const{return FMath::Clamp((Clock-HeatAt)/20.f,0.f,1.f);}
 // R10: two careful fighters could dodge until time ran out. The last half minute closes that door:
 // more slabs, less warning, for both sides alike.
 float Final() const{return FMath::Clamp((Clock-80.f)/20.f,0.f,1.f);}
 float NextSky=2.f;
 // Rubble can close around a fighter on every side. Index 0 is the player.
 struct FPocket8{FVector At=FVector::ZeroVector;float Shut=0.f,Still=0.f;};
 FPocket8 Pocket[2];
 float NextFeel=0.f;
 int32 SkyTurn=0;
 int32 Fallen=0,Turn=0;
 FString Verdict,Lesson;

 // Burial lens. Two shots, each held until something blocks it.
 FVector Focus=FVector::ZeroVector,Lens=FVector::ZeroVector,Way=FVector::ForwardVector;
 int32 Shot=INDEX_NONE;
 float LensAge=0.f;
 int32 Cuts=0;
 bool Dusted=false;
 int32 Spot=0,SpotShot=INDEX_NONE; // Chosen place of the burial key light.

 // Seconds given to the opponent before the first count of a match.
 float Opening=0.f;
 float Ruin=0.f,RuinAge=9.f; // Share of dark facades around the player.
 bool Presenting() const {return Stage==EStage8::Count&&Age<Opening;}

 bool Decided() const {return Wins[0]>=Need||Wins[1]>=Need;}
 bool Frozen() const {return Stage==EStage8::Count||Stage==EStage8::Burial||Stage==EStage8::Vision||Stage==EStage8::Rewind;}
 static const TCHAR* LevelName(int32 Level)
 {
  static const TCHAR* Names[]={TEXT("CALM"),TEXT("SHARP"),TEXT("RUTHLESS")};
  return Names[FMath::Clamp(Level,0,2)];
 }
};
