#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rival8.generated.h"

class ACharacter;
class AController;
class AZeroRunner;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FFinale5;
struct FShot;

// Everything the shared action layer (UNovaPost7) needs to know about the
// person it poses. Nova and AXIOM fill the same record, so both play the
// same authored performance through the same graph.
struct FDrive8
{
 bool Valid=false,Ready=false,Fallen=false,Showcase=false,First=false;
 bool Charging=false,HandOff=false,Falling=false;
 int32 Item=0,GestureTool=0,TotalShots=0;
 float PoseTime=0.f,GestureAge=2.f,GestureLength=.14f,GestureStrength=0.f;
 double Power=0.,Speed=0.;
 float Swap=0.f; // 1 as a change of tool begins, the new one shows below .58.
 const FFinale5* Stage=nullptr;
 // Aimed stance (Aim8): world target and eye, look pitch, the held tool
 // relative to its hand and the finger length relative to Nova.
 bool Mounted=false;
 FVector Target=FVector::ZeroVector,Lens=FVector::ZeroVector,Level=FVector::ZeroVector;
 float Pitch=0.f,Hand=1.f;
 FTransform Mount=FTransform::Identity;
 // Resolve the owner of a sample driver: the player's pawn or the rival.
 static FDrive8 Read(const AActor* Driver);
};

// Vision: the player's death is shown, but it is a premonition. Rewind: time runs back (R11, ECHO).
enum class EStage8:uint8 { Off, Count, Fight, Burial, Closed, Vision, Rewind };

// Tunable temper of the opponent. Index 0..2 on the settings page.
struct FTemper8
{
 float React,Cooldown,Spread,Wander,Learn;
 static const FTemper8& Get(int32 Level);
 // Ahead on rounds it eases off a little, so a match stays open.
 static FTemper8 Now(int32 Level,int32 Lead);
};

// AXIOM. A second sample CMC character with its own MetaHuman, wardrobe and
// held items. It perceives the same city records as the game rules do and
// acts only through movement input, aim and the four tools.
UCLASS(NotPlaceable,Transient)
class AZeroRival : public AActor
{
 GENERATED_BODY()
public:
 AZeroRival();
 // Null when the package lacks the assembled opponent. Solo play is unaffected.
 static AZeroRival* Create(AZeroRunner& Game);
 static bool Available();
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;

 void Place(const FVector& Feet,double Yaw,int32 Seed);
 void Stow();                       // Hidden and inert outside a duel.
 void Warm(float Seconds);          // Keep his full textures in memory for a while.
 // Senses, mind, body and items. A mercy pause keeps moving but holds fire.
 void Advance(float Dt,bool Fight,bool Mercy=false);
 float Linger=0.f; // Seconds spent in the open crossing.
 void Bury(UPrimitiveComponent* Slab,const FVector& Point,const FVector& Velocity);
 void Stagger(const FVector& Point,const FVector& Velocity,int32 Tool);
 void RestBody(float Dt);
 bool Contact(float Dt);            // Swept debris contact. True on burial.
 void AfterSolver(float Dt);
 double Clearance(const FVector& A,const FVector& B,FVector* At=nullptr) const;

 FVector Centre() const;
 double Threat(const FVector& Feet) const; // How much falls on a place, 0 to 6.
 FVector Chest() const;
 FVector Speed() const;
 FVector HandPoint(int32 Tool) const;
 FVector ReturnPoint() const;
 FQuat ItemRotation(int32 Tool) const;
 UStaticMeshComponent* Item(int32 Slot) const;
 FDrive8 Drive() const;
 bool Alive() const {return Active&&!Buried;}

 UPROPERTY(Transient) TObjectPtr<AZeroRunner> Game;
 UPROPERTY(Transient) TObjectPtr<ACharacter> Driver;
 UPROPERTY(Transient) TObjectPtr<AController> Brain;
 UPROPERTY(Transient) TObjectPtr<AActor> Assembly;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Body;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Head;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Outfit;
 UPROPERTY(Transient) TArray<TObjectPtr<AActor>> Held; // 3,4,5,6,17,18
 UPROPERTY(Transient) TObjectPtr<AActor> Strings[2];

 bool Active=false,Buried=false;
 bool Puppet8=false; // Capture reels drive him directly.
 float BurialAge=0.f,StunTime=0.f;
 FVector BurialPoint=FVector::ZeroVector,BurialAxis=FVector::ForwardVector;
 int32 Level=1,Throws=0,Dodges=0,Hits=0;

 // Learned over the match. Positive favours the player's right.
 float LeanSide=0.f,LeanFar=0.f;
 int32 Lessons=0;

private:
 bool Build(AZeroRunner& Runner);
 void Publish();
 void DrawStrings();
 void Steps(float Dt);              // Boots on the street, heard by the player.
 void Pose(float Dt);
 void Launch();
 void Think(float Dt);
 void Navigate(float Dt);
 void Attack(float Dt);
 void Observe(float Dt);
 void Survey();
 bool Under10(const FVector& Feet);
 bool Beneath10(int32 Index,const FVector& Feet) const;
 bool Body10(int32 Kind,double Lean,float Loose);
 bool Pin10();
 int32 Pinned=INDEX_NONE; // The leaning front he last threw a second item for.
 FVector Overhead=FVector::ZeroVector; // What he stares at before he runs.
 double FreeWay(const FVector& From,const FVector& Direction,double Reach) const;
 void ChooseGoal();
 bool SelectTarget();
 bool SolveAim(const FVector& From,int32 Kind,double Force,const FVector& Point,FVector& Out) const;
 int32 FirstHit(const FVector& From,const FVector& Velocity,int32 Kind,double* Miss=nullptr) const;
 void Select(int32 Kind);

 // One danger area on the street. Boxes are fronts about to spill, discs
 // are the predicted landings of large pieces already in the air.
 struct FHazard8
 {
  FVector P=FVector::ZeroVector;
  FQuat R=FQuat::Identity;
  FVector2D Low=FVector2D::ZeroVector,High=FVector2D::ZeroVector;
  double Radius=0.,Weight=1.;
 };
 struct FLesson8
 {
  FVector From=FVector::ZeroVector,Side=FVector::ZeroVector;
  float Age=0.f;
 };
 TArray<FHazard8> Hazards;
 TMap<int32,float> Noticed;
 TArray<FLesson8> Open;

 FRandomStream Dice;
 FRotator Look=FRotator::ZeroRotator,Wanted=FRotator::ZeroRotator;
 FVector Goal=FVector::ZeroVector,Heading=FVector::ZeroVector,Anchor=FVector::ZeroVector;
 double Palm8=1.;
 FVector AimPoint=FVector::ZeroVector,Error=FVector::ZeroVector,LastSpot=FVector::ZeroVector;
 FVector PlayerSpeed=FVector::ZeroVector,PlayerWas=FVector::ZeroVector;
 FTransform BodyBind=FTransform::Identity;
 TMap<TWeakObjectPtr<UPrimitiveComponent>,FTransform> Tracks;
 int32 Tool=0,Stowed=0,Item8=0,Section=INDEX_NONE,Gait=1,Total=0,GestureTool=0;
 float Clock=0.f,GoalAge=0.f,Dodge=0.f,Settled=0.f;
 double Here=0.;
 bool Direct=false,Mercy8=false,Blocked=false;
 float Power=0.f,WantedPower=.9f,Shoulder=0.f,Swap=0.f,GestureAge=2.f,GestureLength=.14f,GestureStrength=0.f;
 float PoseTime=0.f,Decide=0.f,Rest=0.f,Startle=0.f,Alarm=0.f,Stuck=0.f,Hop=0.f,Hesitate=0.f,Weave=0.f,HoldPose=0.f;
 float Flinch=0.f;
 float StrideAge[2]={9.f,9.f};
 bool Planted[2]={true,true},Aloft=false;
 bool Charging=false,HandOff=false,Sensed=false,Fleeing=false,Simulated=false;
 friend class AZeroRunner;
};
