#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class AZeroRunner;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
class FSlateWindowElementList;
struct FGeometry;

// R11. Red paint. A fatal blow opens a wound on the part of the body that was hit. Drops fly
// from there, leave splats where they land, a pool runs out under the fallen, and when it is
// the player, the same paint hits the glass of the screen, runs down it and dries.
struct FPaint11
{
 struct FDrop { FVector P=FVector::ZeroVector,V=FVector::ZeroVector; float Radius=1.f,Age=0.f; };
 struct FSplat
 {
  TWeakObjectPtr<UDecalComponent> Decal;
  TWeakObjectPtr<UMaterialInstanceDynamic> Skin;
  float Age=0.f,Time=.12f,Most=1.1f;
 };
 struct FGlass
 {
  FVector2f At=FVector2f::ZeroVector; // Centre of the splat, in fractions of the screen.
  float Size=.4f,Delay=0.f,Run=1.f,Dry=0.f,Grow=0.f,Drip=0.f;
  TStrongObjectPtr<UMaterialInstanceDynamic> Skin;
  FSlateBrush Brush;
 };
 static constexpr float Tall=1.9f;
 static constexpr int32 MostDrops=150,MostSplats=38;

 // The wound. Who is 0 for the player, 1 for AXIOM.
 int32 Who=INDEX_NONE;
 FName Bone;
 FVector Local=FVector::ZeroVector,Away=FVector::UpVector; // In the space of the bone, and in the world.
 float Age=-1.f;
 int32 Spurts=0;
 bool Pooled=false,Again=false,Fatal=false;
 FRandomStream Dice{11};

 TArray<FDrop> Drops;
 TArray<FSplat> Splats;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Cloud;

 // On the glass.
 TArray<TUniquePtr<FGlass>> Glass;
 float GlassAge=0.f,DryAt=0.f,DryFor=1.f;
 bool Rewinding=false; // Time runs back: the paint leaves the glass the way it came.

 int32 Flown=0,Landed=0,Stains=0;

 void Fatal11(AZeroRunner& G,int32 Side,const FVector& Point,const FVector& Velocity);
 // A stone or an arrow in the back: a few drops, two marks at the rim of the view.
 void Graze(AZeroRunner& G,int32 Side,const FVector& Point,const FVector& Velocity);
 void Throw(AZeroRunner& G,const FVector& P,const FVector& Way,int32 Count,float Speed,float Spread,float Size);
 void Screen(AZeroRunner& G,int32 Kind,float Dry,float Fade); // Kind 0 full, 1 a few at the rim, 2 a camera that stood too close.
 void Tick(AZeroRunner& G,float D);
 void Paint(const FGeometry& Geo,FSlateWindowElementList& Out,int32& Layer) const;
 void Clear();
private:
 USkeletalMeshComponent* Body(const AZeroRunner& G) const;
 void Splat(AZeroRunner& G,const FVector& P,const FVector& Into,const FVector& Along,float Size,float Deep,int32 Cell,float Time,USceneComponent* On=nullptr,FName Socket=NAME_None);
 void Spurt(AZeroRunner& G,float Power);
 void Pool(AZeroRunner& G);
 void Fly(AZeroRunner& G,float D);
};
