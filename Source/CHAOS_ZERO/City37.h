#pragma once
#include "CoreMinimal.h"

class AZeroRunner;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UNiagaraComponent;
class UMaterialInstanceDynamic;

// All components are owned by Block. Keep no UObject alive across a world teardown.
struct FCityLife37
{
 using FBatch=TWeakObjectPtr<UInstancedStaticMeshComponent>;
 enum class ELoad:uint8 { Lantern, Cloth, Board };
 struct FSwing {
  FVector Pivot,LightOrigin;
  int32 Section;
  ELoad Load;
  FVector2D Tilt{},Velocity{};
  bool SideLamp=false;
  TArray<FBatch> Parts;
  TWeakObjectPtr<UPointLightComponent> Light;
 };
 struct FLine {
  // R11. Where a line crosses the avenue. Both ends hold on a wall there, and none runs through a bridge.
  // Towers stand at 1340, 2300, 4220 and 5180 to both sides, 960 wide, bridges at 1100, 2780 and 4460.
  static double Along(int32 Row){
   static constexpr double At11[]={-4320.,-5140.,-2040.,-1640.,-2460.,1380.,2300.,3980.,4900.};
   return At11[FMath::Clamp(Row+4,0,8)];
  }
  int32 Section,Row;
  int32 Anchor[2]={INDEX_NONE,INDEX_NONE};
  double Fall[2]={-1.,-1.};
  FVector Pull[2]={FVector::ZeroVector,FVector::ZeroVector}; // R10. How far a leaning tower has taken each eyelet.
  bool Touched[2]={false,false};
  bool Swept=false;
  FVector Hit=FVector::ZeroVector;
  // A released end can be kicked sideways by a passing boot.
  double Kick[2]={0.,0.},KickSpeed[2]={0.,0.},LastKick[2]={-1.,-1.};
  FBatch Cord,Flash;
  TWeakObjectPtr<UPointLightComponent> Light;
  float Age=-1.f;
  TArray<int32> Blackout;
  FVector At(int k,int j,int Half,FVector Wind) const;
  FVector Supported(const AZeroRunner& G,int k,int j,int Side) const;
  void Animate(AZeroRunner& G,float Delta);
  void Report38(AZeroRunner& G,const TCHAR* Event,int Subject=INDEX_NONE,FVector P=FVector::ZeroVector) const;
 };
 struct FMark {
  TWeakObjectPtr<class UStaticMeshComponent> Plane;
  TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
  float Strength=.5f,Spread=1.f,Shape=1.f,Decay=1.f;
  float Age=-1.f;
 };
 struct FDrip { int32 Section; FVector Mouth; double Last=-1.; };
 TArray<FSwing> Swings;
 TArray<FLine> Lines;
 TArray<FDrip> Drips;
 TArray<int32> Roofs;
 struct FAwning38 { FVector Center,Half; int32 Section; };
 TArray<FAwning38> Awnings38;
 TArray<FVector> Origins;
 TArray<TWeakObjectPtr<UNiagaraComponent>> Vents;
 TArray<FMark> Boots,Rings;
 FBatch Rain,Dust,Paper,Wrappers,Strips38,Collars40;
 struct FFabric38 { FVector Pin; int32 Section; double Width,Height; };
 TArray<FFabric38> Pennants38;
 // R9. Loose paper with its own flight. Bend, phase and page go to M_Sheet9.
 struct FSheet9 { FVector P=FVector::ZeroVector,V=FVector::ZeroVector,Spin=FVector::ZeroVector;FQuat Q=FQuat::Identity;
  FVector2D Size=FVector2D(30.,21.);double Phase=0.,Luck=.5;float Bend=.2f;int32 Page=0;bool Down=true,Alive=false; };
 TArray<FSheet9> Sheets9;
 TArray<FAwning38> Walls9;
 FRandomStream Dice9;
 void Paper9(AZeroRunner& G,const FVector& Lens,float Delta);
 void Gust9(const FVector& At,double Power);
 FVector Draft38=FVector::ZeroVector;
 bool WindOff38=false,Reverse38=false,NoShadow38=false,NoLight38=false,Record38=false;
 float NextSample38=0.f;
 bool InAir38=false;
 double Landing38=-1.,Impact38=0.;
 FString CityTrace38,WireTrace38,SoleTrace38,PrintTrace40;
 FVector WindAt(double T) const;
 void Save38(const AZeroRunner& G) const;
 void Expose40(AZeroRunner& G);
 void SideStreet38(AZeroRunner& G);
 void Cloth38(const AZeroRunner& G,FVector Lens,double T);
 double Film38(const AZeroRunner& G,FVector P,double Floor) const;
 int32 BootCursor=0,RingCursor=0;
 double LastWet=-1.;
 int RainState42=0;
 double NextMist=0.,NextCreak=0.,NextFlutter=0.,NextDrip=0.,NextDrop=0.;
 bool Planted[2]={false,false};
 FVector LastPrint[2]={FVector::ZeroVector,FVector::ZeroVector};
 FRandomStream Foam{87210};
 void Start(AZeroRunner& G);
 void Tick(AZeroRunner& G,float Delta);
 void Weather(AZeroRunner& G,FVector Lens,float Delta);
 bool Dry(const AZeroRunner& G,FVector P) const;
};
