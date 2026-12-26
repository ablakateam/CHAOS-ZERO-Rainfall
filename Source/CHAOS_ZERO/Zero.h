#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Physics/Experimental/ChaosEventType.h"
#include "Chaos/ChaosNotifyHandlerInterface.h"
#include "Janga5.h"
#include "Finale5.h"
#include "Zero.generated.h"

namespace Rigid13 { struct FWarden; }
class UGeometryCollectionComponent;
class USplineMeshComponent;
class UAudioComponent;
class USoundWave;
class USoundClass;
class USoundMix;
class UPhysicalMaterial;
class USoundCue;
class UNiagaraSystem;
class UStaticMeshComponent;
class UPoseableMeshComponent;
class USkinnedMeshComponent;
class USkeletalMeshComponent;

UCLASS()
class AZeroMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 AZeroMode();
 virtual UClass* GetDefaultPawnClassForController_Implementation(AController* Player) override;
};

UCLASS()
class AZeroHud : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void AttachRainHUD();
 TSharedPtr<class SRainOverlay> RainOverlay;
 TWeakObjectPtr<class UGameViewportClient> RainViewport;
};

enum class EScreen : uint8 { Title, Run, Pause, Options, Results, Map, Help };
struct FNeonCircuit
{
 int32 Section=INDEX_NONE;
 FVector Centre=FVector::ZeroVector, Normal=FVector::ForwardVector, Socket=FVector::ZeroVector;
 TWeakObjectPtr<class UMaterialInstanceDynamic> Face;
 TWeakObjectPtr<class UPointLightComponent> Spill;
 float Rated=1.f, SpillWatts=0.f, ReadyAfter=0.f;
 bool bDoubleSided=false;
};
struct FRemovedProp
{
 TWeakObjectPtr<class UInstancedStaticMeshComponent> Batch;
 FTransform Tx;
 int32 Section=INDEX_NONE;
};
enum class EBlockType:uint8 { Tower, Span, Street, Gate, Cable };
struct FBlockSection
{
 EBlockType Type=EBlockType::Tower;
 int32 Cause8=0; // Side that queued it: 0 player, 1 AXIOM, 2 nobody.
 FVector P=FVector::ZeroVector;
 FRotator R=FRotator::ZeroRotator;
 int ElevationStyle=0;
 double H=0;
 float Delay=-1;
 bool Down=false;
 TArray<TWeakObjectPtr<USceneComponent>> Sources;
 TArray<TWeakObjectPtr<UPrimitiveComponent>> Solid;
};
// Moving pieces can finish their flight without another Chaos body during a cascade.
enum class EBreakCue : uint8 { Rend, Torsion, Slab, Girder, Spill, Pane, Bedrock, Count };
struct FSurfaceHit
{
 EBreakCue Surface=EBreakCue::Slab;
 float Mass=0,Speed=0,Birth=0;
 bool Heard=false,GroundHeard5=false;
};
struct FSettling42
{
 FVector P=FVector::ZeroVector;
 TMap<TWeakObjectPtr<AActor>,float> Pieces;
 double Total=0,Rest=0;
 int32 Id10=0;
 bool Hold10=false; // More storeys of the same building are still to come.
};
struct FAcoustic42
{
 FString Name,Sync;
 FVector P=FVector::ZeroVector;
 float Time=0,Delay=0,Distance=0,Gain=1,Pitch=1,Impulse=0,Mass=0;
 float From10=0; // Seconds into the source, for a take that opens with a pause.
 int Group=-1,Bus=2,ID=0,Frame=0;
 uint64 Engine=0;
 bool GroundFX5=false;
};
struct FStreetLoop42
{
 TWeakObjectPtr<UAudioComponent> Source;
 FVector Point=FVector::ZeroVector;
 float Gain=-1;
 FString Name;
};
struct FAudioShot
{
 TWeakObjectPtr<UAudioComponent> Source;
 TWeakObjectPtr<AActor> Passing;
 float DryPitch=1.f;
 float Gain=0;
 int Group=0,Bus=2;
};
struct FRunout
{
 TWeakObjectPtr<AActor> Model;
 FVector Velocity,Spin;
 FSurfaceHit Acoustics;
 float Age=0;
 bool Large=false,Struck=false,Bruised13=false; // Bruised13: it has touched somebody and has not killed them.
 uint8 Glances9=0; // Corners it already tipped over.
 FVector LocalCenter38=FVector::ZeroVector;
 FBox LocalSupport5=FBox(ForceInit);
};
struct FDustFront
{
 FVector P;
 float Delay=0,Scale=1;
 int Kind=0;
 bool Paired42=false;
 bool Ground45=false;
};
struct FFalling
{
 TWeakObjectPtr<AActor> Model;
 FVector Start;
 float Age=0;
 bool Hit=false,Large=false,Struck=false,Bruised13=false;
 FTransform Previous=FTransform::Identity;
 float Still=0;
};
struct FFlameLayer
{
 TWeakObjectPtr<UStaticMeshComponent> Quad;
 TWeakObjectPtr<class UMaterialInstanceDynamic> Shader;
 FVector Foot=FVector::ZeroVector;
 float Width=0,Height=0,Phase=0;
};
struct FWater35
{
 FVector Foot=FVector::ZeroVector;
 float Age=0;
 TWeakObjectPtr<AActor> Root;
 TWeakObjectPtr<class UInstancedStaticMeshComponent> Droplets;
 TWeakObjectPtr<UMaterialInstanceDynamic> Jet,Pool;
 TWeakObjectPtr<UAudioComponent> Hiss;
};
struct FFireSite
{
 TArray<FFlameLayer> Layers;
 FVector StartScale38=FVector::OneVector;
 bool Layered5=false;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Sparks;
 FVector P;
 TWeakObjectPtr<AActor> Glow;
 TArray<TWeakObjectPtr<UActorComponent>> FX;
 float Age=0;
};
struct FShot
{
 FVector P, V;
 int Tool=0, Bounces=0;
 bool DidBreak=false,Turned42=false,Passed42=false;
 int32 Side=0;        // 0 player, 1 AXIOM, 2 and 3 their shadows in ECHO.
 bool Struck8=false;  // Already met a body on this flight.
 float Age=0, Power=0,Windup=.14f;
 FRotator Attitude=FRotator::ZeroRotator;
 FVector AimPoint=FVector::ZeroVector;
 TWeakObjectPtr<AActor> Model;
 TWeakObjectPtr<UAudioComponent> Sound;
};
struct FBit
{
 TWeakObjectPtr<AActor> Model;
 float Age=0;
 int Surface=0;
 bool bTouched=false;
};

// Positions are in world cm, measured separately at the hit and the break.
// Only the Chaos delegate may append to Pieces. A hit can release no children.
struct FShard5
{
 int32 Index=INDEX_NONE,Parent=INDEX_NONE,EventFrame=INDEX_NONE;
 double Volume=0.,Distance=0.,Mass=0.;
 FVector Location=FVector::ZeroVector,EventLocation=FVector::ZeroVector;
 bool bLeaf=false;
};
struct FStrike5
{
 int32 Serial=0,Tool=0,Item=INDEX_NONE,Frame=0,Surface=0,Variant=0,Events=0,Unmapped=0;
 int32 Rods=0,SparkFrame=INDEX_NONE;
 FVector Point=FVector::ZeroVector;
 float Strain=0.f,Radius=0.f;
 TArray<FShard5> Pieces;
};
struct FRod5
{
 // All three vectors are in the rigid leaf frame. Start lies just below
 // this leaf's actual cut surface. Bend is the plane direction at release.
 int32 Index=INDEX_NONE,StrikeFrame=INDEX_NONE;
 TWeakObjectPtr<USplineMeshComponent> Model;
 FVector Start=FVector::ZeroVector,End=FVector::ZeroVector,Bend=FVector::ZeroVector;
 double Length=0.;
 float Alpha=0.f,Angle=0.f;
 FVector PreviousTip=FVector::ZeroVector;
 bool SampledTip=false,Scraped=false;
 // Previous post-solver bar and shard poses for material-point slip.
 static constexpr int32 Intervals=6;
 FVector PreviousCurve[Intervals+1]{};
 FTransform PreviousParent=FTransform::Identity;
 TArray<FTransform3f> PreviousShards;
 TArray<FHitResult> ScrapeHits;
};
struct FCluster5
{
 TWeakObjectPtr<UGeometryCollectionComponent> Component;
 int32 Surface=0,Variant=0,Serial=0,Hits=0,Leaves=0,LastStrike=INDEX_NONE;
 FName Exterior,Interior;
 TArray<FRod5> Rods;
 TArray<int32> PendingEffects;
 bool HasRods=false;
 double Span=0.,Time=0.;
 TSet<int32> Released;
 TArray<FVector> LocalCentres,AtImpact;
};

UCLASS()
class AZeroRunner : public ACharacter
{
 GENERATED_BODY()
public:
 AZeroRunner();
 FJanga5 Layers5;
 FFinale5 Finale5;
 // R8. A duel against AXIOM. Solo and free roam leave all of this idle.
 UPROPERTY(Transient) TObjectPtr<class AZeroRival> Rival8;
 TSharedPtr<struct FDuel8> Duel8;
 bool Versus8=false;
 int32 Acting8=0,RivalLevel8=1;
 int32 Hold8=0;float Cast8=-9.f;FVector Mark8=FVector::ZeroVector; // Scripted player only.
 void Pilot8(float Dt,int32 N);
 bool DuelFrozen8() const;
 bool DuelLens8() const;
 bool OwnGrave8() const;
 // In a duel the corner fronts topple towards the crossing. Unit direction
 // in the world, zero for every other section.
 FVector Lean8(int32 Section) const;
 void Topple8(int32 Section,int32 First,float Push=1.f);
 void Front8(int32 Section,const TCHAR* Event); // Capture log only.
 float Pace8() const;
 void SetLevel8(int32 Next);
 void BeginMatch8(int32 NextSeed);
 void NextRound8();
 void Again8(bool Fresh);
 void LeaveDuel8();
 void OpenRound8();
 void EndRound8(int32 Winner);
 void RivalBuried8();
 void Hurt8(const FVector& Point,const FVector& Velocity,int32 Kind);
 bool Wound12(int32 Who,float Loss,int32 Kind,int32 By,const FVector& Point,const FVector& Velocity); // True when it was the last of the health.
 bool Grit12(int32 Who,const FVector& Point,const FVector& Velocity); // Small debris.
 bool BodyHit8(FShot& A,const FVector& To);
 AActor* HeldPiece8(const FShot& A) const;
 void AdvanceDuel8(float Dt);
 void DuelCamera8(float Dt,FMinimalViewInfo& V);
 void DuelGrade8(FMinimalViewInfo& V) const;
 // Night fill for a street that is losing its neon, plus lamps for the opponent.
 void DuelLamps8(float Dt,const FVector& Lens);
 void ClearLens8();
 void Skyfall8(bool His);
 void Pockets8(float Dt);
 bool Breach8(bool His,const FVector& At,const FVector& Want,double Reach);
 void Crumble8(int32 Group,const FVector& At);
 // R9. Settled rubble falls when its support goes, and bags give way to a body.
 TSharedPtr<struct FSettle9> Settle9;
 TArray<TWeakObjectPtr<AActor>> Bags9;
 int32 Signs9=0,Walls9Painted=0,Signs10=0,Walls10Painted=0;
 void Loosen9(const FBox& Where);
 void Frozen9(UInstancedStaticMeshComponent* Batch,const FTransform& Tx,const FVector& V);
 void Support9(float Dt);
 bool Release9(UInstancedStaticMeshComponent* Batch,int32 Item,const FVector& V);
 FString Hanging9(int32& Count) const;
 void Course13(int32 Index,int32 j,int32 Courses,FRandomStream& Fracture,FRandomStream& Topology);
 int32 Rounds13() const; // How often the watch over resting debris has been all the way round.
#if !UE_BUILD_SHIPPING
 FString Rods11(int32& Count) const; // Bars and pipes that hang where a front stood.
#endif
#if !UE_BUILD_SHIPPING
 void Ledger9(int32 Frame) const;
#endif
 void Forget9();
 void Shove9(const FVector& Feet,const FVector& Way,double Speed);
 void Bodies9();
 void Tuck8();
 bool Tucked8=false; // The shoulder lens is inside Nova, so this view leaves her out.
 TArray<TWeakObjectPtr<UPrimitiveComponent>> Wires8; // Lines over the street, hidden from the burial lens.
 void GraveKey8(const FVector& On,const FVector& Lens,const FVector& Arm,double Side,float Gain,float Rate,float Real);
 void CharacterChannels8();
 TWeakObjectPtr<UPointLightComponent> Lamps8[4]; // The fourth is what the wet street throws back up, in the replay.
 int32 Channels8=0;
 float Warm8=9.f; // Seconds since the opponent's textures were last asked for.
 void StepShots8(float Dt,bool RivalOnly);
 UPROPERTY(Transient) TObjectPtr<USoundMix> FinaleMix5;
 bool Motion5=false,WasInAir5=false;
 UPROPERTY(Transient) TObjectPtr<ACharacter> Source5;
 FTransform CmcBind7=FTransform::Identity;
 UPROPERTY(Transient) TObjectPtr<AController> SourceController5;
 virtual void AddMovementInput(FVector Direction,float Amount=1.f,bool Force=false) override;
 virtual void Jump() override;
 virtual void StopJumping() override;
 void FollowSource5();
 void ResetSource5();
 bool StartSource5();
 void TraceSource5(const FString& Prefix);
 FString SourcePose5;
 uint8 Gait5=1;
 FVector LandingSpeed5=FVector::ZeroVector;
 UPROPERTY(Transient) TObjectPtr<class URainTitle> TitleBook;
 UPROPERTY(Transient) TObjectPtr<class UWidgetComponent> TitlePanel;
 UPROPERTY(Transient) TArray<TObjectPtr<AActor>> StationParts;
 UPROPERTY(Transient) TArray<TObjectPtr<class ULocalFogVolumeComponent>> StationFog;
 TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>> StationMist;
 UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> StationGlow;
 UPROPERTY(Transient) TObjectPtr<class UMediaPlaylist> ClipList5;
 UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> ClipPlayer5;
 UPROPERTY(Transient) TObjectPtr<class UMediaTexture> ClipTexture5;
 TSharedPtr<struct FAttract5> Cinema5;
 float ClipAlpha5=0.f;
 int32 ClipVisible5=INDEX_NONE;
 bool ClipDrawn5=false;
 double ClipSeconds5=0.;
 bool ClipHardware5=false;
 void BeginCinema5();
 void EndCinema5();
 void EchoCursor5(const UAudioComponent*,const USoundWave*,float);
 void AdvanceCinema5(float D);
 bool ProofCinema5(bool Finish);
 void SampleCinema5();
 FString Reel42;
 void InitSign();
 void TickSign();
 int32 HitTitle(float ScreenX,float ScreenY) const;
 void Review42(float D);
 bool PerfTitle=false;
 double PerfLast=0,RecordedTime42=0;
 TSharedPtr<struct FPerfTitle42,ESPMode::ThreadSafe> TitlePerf42;
 bool EnterTitlePerf42();
 bool MeasureTitle42(float Delta5);
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void CalcCamera(float Dt,FMinimalViewInfo& V) override;
 void BuildDistrict();
 bool DressRoom(int Section,int Floor,int Bay);
 void SpillRoom(int Section);
 void KeepFittings(UStaticMeshComponent* Body);
 void RemoveFittings(FTransform ProxyTransform);
 TArray<FTransform> FurniturePoses;
 TArray<FRemovedProp> StoredFittings;
 int32 FurnishedRooms=0,FurnitureReleased=0,FurnitureKept=0,FixtureDetails=0;
 bool SceneOptics5=true;
 void BuildAtmosphere();
 void UpdateAtmosphere(float D);
 void SetSignLevel(const FNeonCircuit& Circuit,float Level);
 TArray<FNeonCircuit> Circuits;
 // A sign on the perimeter belongs to no building and never goes down with one.
 bool Felled10(int32 Section) const { return City.IsValidIndex(Section)&&City[Section].Down; }
 FRandomStream GridNoise{782137};
 TWeakObjectPtr<class UExponentialHeightFogComponent> Haze;
 TArray<TWeakObjectPtr<class ULocalFogVolumeComponent>> MistBanks;
 int32 AtmosphereQuality=INDEX_NONE, FailingSign=INDEX_NONE, SignFaults=0;
 float StreetClock=0.f,NextFault=1.65f,FaultAge=0.f,StrikeDuration=.34f;
 void SetupRunner();
 bool AttachItems44();
 void PublishHands44();
 bool BindNock7();
 void DrawNock7(const FTransform& Shaft,FVector& Lower,FVector& Upper);
 TWeakObjectPtr<UStaticMeshComponent> NockLines7[3];
 int32 Item44=0;
 int32 ReviewTower44=INDEX_NONE;
 bool ArmsRaised44=false,HandOff44=false;
 float PoseTime44=0.f;
 double ItemScale44(int32 Index) const;
 void FitItem44(int32 Index);
 void Pose(float D);
 bool InShowcase() const {return Screen==EScreen::Title||(Sheet11(Screen)&&Parent==EScreen::Title);}
 double MenuSeconds=0.;
 bool FirstPerson=false;
 int FirstFov=95,ViewKey=0;
 FVector HoldScale43[4]={FVector::OneVector,FVector::OneVector,FVector::OneVector,FVector::OneVector};
 int ReticleSize=100,ReticleOpacity=80;
 float LastReticleHit=-1.f;
 bool ShowRainHUD() const;
 bool CaptureRainHUD() const;
 FKey PerspectiveKey() const;
 bool InFirst() const;
 void ToggleView();
 void FirstCamera(float Dt,FMinimalViewInfo& V);
 float Obstruction36=0, BoomLength36=0;
 static bool OldLens11();
 int32 Inside11=0; // Frames with the lens inside a visible body.
 FVector LastPivot6=FVector::ZeroVector,LastDesired6=FVector::ZeroVector;
 float ShoulderLength6(float Dt,const FVector& Pivot,const FVector& Desired,float Clear);
 void InitIdentity36();
 void TickIdentity36(float D);
 bool Opening36() const;
 bool SkipOpening36();
 void DirectTitle36(float Dt,FMinimalViewInfo& V);
 float Intro36=8.f, MenuIn36=1.f, RowAge36=0, Entry36=1.f;
 int LastRow36=0;
 TSharedPtr<struct FCityLife37> Life37;
 FVector Wind37=FVector::ZeroVector;
 int SplashHits37=0,Probe38=0,Raised38=0;
 double Depth38=0.;
 TSet<uint64> Unique38;
 int Prints37=0,Cuts37=0,Flashes37=0;
 bool TouchLine37(FVector A,FVector B,double Radius);
 void DropLines37(int Tower);
 void SnapLine37(int Index);
 void ResetLife37();
 int Ticks37=0;
 bool Ambient37=false,Neutral37=false;
 void Foley37(FString Key,FVector Point,float Gain=1.f);
 void StreetSound37(float D);
 FString Events37,Breeze37;
 float RainDelay37=0,WindDelay37=0;
 int ReverbZone44=0;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 int LiveClamps37=0;
 int Handoffs37=0, SafetyClamps37=0, Rebounds37=0;
 double HandoffLossJ37=0.,TransferGap37=0.;
 double Lost37=0.,PeakStep37=0.,Debt37=0.;
 bool Reel36=false, Played36=false;
 UPROPERTY() TObjectPtr<UTexture2D> Brand36;
 UPROPERTY() TObjectPtr<UTexture2D> Mark36;
 UPROPERTY() TObjectPtr<UTexture2D> Font36;
 UPROPERTY() TObjectPtr<UTexture2D> Veil36;
 bool MenuActive=false;
 void ResetPerformancePose();
 void BeginPerformanceRelease(float Duration,float Strength);
 float GestureAge=2,GestureLength=.14f,GestureStrength=0,ArmTension=0;
 float CatchAge=1,KitLag=0,ShoulderLag=0,LandingAge=1,LandingLoad=0;
 float FootOffset[2]={},FloorTilt[2]={};
 int GestureTool=0,StowedTool=0,CatchCount=0;
 FVector PreviousMotion=FVector::ZeroVector,BodyInertia=FVector::ZeroVector;
 bool WasAirborne=false;
 double Phase41=.27,Walk41=0.,Run41=0.,Float41=0.;
 FVector Axis41=FVector::ForwardVector;
 FVector PreviousStep41[2]={};
 bool OverEdge41[2]={};
 FVector SoleStart41[2]={},LastFoot41[2]={},Plant41[2]={};
 bool Standing41=true,Planted41[2]={},Flight41=false;
 int Lead41=0,BrakeSide41=0;
 double Stop41=1.,AirTime41=0.,StepEntry41=0.;
 FQuat WristHistory41=FQuat::Identity;
 bool OrbitGrip41=false,GripEye41=false;
 FVector PoseWrist41[2]={},PoseElbow41[2]={};
 bool ArmHistory41=false,PreviousEye41=false;
 double ViewMix41=0.,RaiseView41=0.;
 void Enter(EScreen Page);
 void Start(int NextSeed);
 void Change(int Dir);
 void Apply(bool bSave);
 void Equip(int Next);
 void Controls(float Dt);
 void Throw();
 void Step(float Dt);
 void Splinters(FVector P,int Surface);
 UAudioComponent* Sound(FString Name,FVector P=FVector::ZeroVector,float Gain=1,int Channel=2,float Pitch=1.f,int Group=-1);
 void InitDebrisAudio();
 void ClearDebrisAudio();
 void DebrisAudio(float Dt);
 void BreakCue(EBreakCue Surface,FVector P,float Strength,float Mass=0,float Impulse42=0,bool GroundFX5=false);
 void ImpactSound(FSurfaceHit& Info,FVector P,float Speed,bool Physical,bool GroundFX5=false);
 UFUNCTION()
 void StructureContact(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComponent,FVector NormalImpulse,const FHitResult& Hit);
 TMap<TWeakObjectPtr<UPrimitiveComponent>,FSurfaceHit> AudioBodies;
 UPROPERTY() TArray<TObjectPtr<USoundClass>> Classes42;
 UPROPERTY() TArray<TObjectPtr<USoundMix>> Mixes42;
 UPROPERTY(Transient) TArray<TObjectPtr<UPhysicalMaterial>> Surfaces42;
 UPROPERTY(Transient) TMap<FString,TObjectPtr<USoundCue>> Cues42;
 UPhysicalMaterial* Material42(int Index);
 int Surface42(FVector Point,double Ground,const FHitResult& Hit);
 TMap<FString,TArray<FString>> Families42;
 TMap<FString,int32> Previous42;
 TArray<FAcoustic42> Pending42,Clusters42;
 TArray<FSettling42> Settling42;
 bool Collect42=false;
 int32 Collect10=0,Groups10=0;
 TMap<FString,FStreetLoop42> Emitters42;
 TWeakObjectPtr<UAudioComponent> Music42,Hold42;
 FString Track42;
 int LastVolume42[5]={-1,-1,-1,-1,-1};
 int Event42=0,Repeat42=0,Failures42=0;
 bool Paused42=false,Ducked42=false;
 int32 MusicPick10=0,MusicNow10=0;
 float MusicAge10=0.f,MusicFade10=1.5f;
 void ReadTrack10();
 void PickTrack10(int32 Dir,bool Any=false);
 FString WantTrack10();
 FString TrackTitle10() const;
 bool Danger42=false,Focus42=false;
 bool Charge42=false,Ready42=false,Air42=false,Sole42[2]={true,true},Gust42=false;
 double ArmSample42=0,ArmSpeed42=0,LastJacket42=0;
 bool ArmValid42=false;
 float Duck42=0,Thunder42=0,Fall42=0,Sprint42=0,Yaw42=0,Stride42[2]={};
 FVector Velocity42=FVector::ZeroVector;
 float RainHold43=0.f,RainLevel43=1.f;
 void RecordMix43(bool Open);
#if !UE_BUILD_SHIPPING
 TSharedPtr<class FVoiceTrace5,ESPMode::ThreadSafe> VoiceProof5State;
 void OpenVoiceProof5();
 void CloseVoiceProof5(bool Write);
 void AttachVoiceProof5(UAudioComponent& A,const FAcoustic42& R,const FString& File,int32 Channels);
#endif
 void Score42(float D);
 void Feet42();
 void Movement42(float D);
 void Atmos42(FString Key,FString Name,FVector P,float Gain,float FadeSeconds=.5f,int Bus=3,USceneComponent* Component=nullptr);
 UAudioComponent* Audio42(FAcoustic42 R,float FadeSeconds=0);
 UAudioComponent* Cue42(FString Name,FString Sync,FVector Point=FVector::ZeroVector,float Gain=1,int Bus=2,float FadeSeconds=0);
 void Screen42(EScreen OldPage);
 void DuckMix42(bool Active);
 FRandomStream AudioRand{11973};
 int32 PeakSounds=0,RealContacts=0,Playback[int(EBreakCue::Count)]={};
 FString SoundLog;
 FDelegateHandle FilmHandle;
 TSharedPtr<struct FHudPair5> PairInk5;
 void RequestHudPair5(int32 Sample);
 bool WriteHudPair5(int32 Sample,int32 Width,int32 Height);
 bool FinishHudPairs5();
 int32 FilmFrames=0;
 void Mix(float Dt);
 void InputProof();
 void Auto(float Dt);
 bool Reel13(int32 N,int32 Count,float Dt); // The films of R13, Reels13.cpp. Development only.
 void AimAt(FVector P);
 FVector ViewGoal() const;
 int Rows() const;
 FVector Origin() const;
 FVector VelocityFor(float Force) const;
 float Gravity(int Index) const;
 AActor* Part(FString Shape,FString Finish,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator,bool Solid=false);
 UStaticMesh* MeshFor(FString Shape);
 UMaterialInterface* Mat(FString Finish);
 void Paint(UStaticMeshComponent* Comp,FString Shape,FString Finish);
 void ClearRound();
 TArray<FRunout> Runout;
 TArray<FDustFront> DustFronts;
 TArray<TWeakObjectPtr<AActor>> FlashLights;
 int SettledBlocks=0,SettledDetails=0;
 void HandOff(AActor* Piece,bool Large,const FFalling* KnownFall5=nullptr);
 void SettlePiece(AActor* Piece,bool Large,bool AtRest,float TailMass5=-1.f);
 bool Revive12(AActor* Piece); // A piece in its simple runout goes back to the solver.
 UInstancedStaticMeshComponent* RuinBatch5(UStaticMesh* Asset,UMaterialInterface* Finish,bool Solid,UStaticMeshComponent* Source);
 void StampRubble(UStaticMesh* Asset,UMaterialInterface* Finish,const FTransform& Transform,bool Solid,UStaticMeshComponent* Source=nullptr,float TailMass5=-1.f);
 void FractureAtRest(FVector Center,double Yaw,double Radius);
 double RubbleSupport(FVector Point) const;
 void RestoreCity();
 void SetSection(FBlockSection& B,bool Visible);
 void QueueSection(int Index,float Delay);
 void Collapse(int Index);
 // R10. The parts of a falling tower, for the whole building at once or storey by storey.
 int32 Courses10(int32 Index) const;
 void Course10(int32 Index,int32 J,int32 Courses,FRandomStream& Fracture,FRandomStream& Topology);
 double Spandrel10(int32 Index,int32 Bay,bool Spawn);
 void Footing10(int32 Index);
 bool Threat10(int32 Index) const; // Queued, leaning, or still coming down.
 TSharedPtr<struct FRecall13> Recall13; // SOLO, seen again from the air.
 TSharedPtr<Rigid13::FWarden> Warden13; // Watches what the solver costs.
 TSharedPtr<struct FTopples10> Topples10;
 TSharedPtr<struct FOrbit10> Flight10; // The live flight round a buried fighter.
 TSharedPtr<struct FReplay10> Tape10;  // The kill cam of a duel.
 // R11. Red paint of a fatal blow, and smoke that stays over a fallen front.
 TSharedPtr<struct FPaint11> Paint11;
 TSharedPtr<struct FPages11> Pages11; // The blueprint of the district and the help.
 // Stops of the title sign. Without the opponent the first two are missing.
 enum EStop11 {StopEcho,StopDuel,StopSolo,StopMap,StopHelp,StopSettings,StopExit,Stops11};
 int32 StopRow(int32 Stop) const {return Stop-(Rival8?0:2);}
 int32 TitleStop=0; // Where the sign was left for a page of the menu.
 bool Sheet11(EScreen Page) const {return Page==EScreen::Options||Page==EScreen::Map||Page==EScreen::Help;}
 // Paused, also while a page of the pause menu is open.
 bool Halted11() const {return Screen==EScreen::Pause||(Sheet11(Screen)&&Parent==EScreen::Pause);}
 FVector2D TitleCell(int32 Index) const; // Middle of a stop on the sign, in its own units.
 TSharedPtr<struct FEcho11> Echo11; // Phase 2: turns of time, shadows, premonitions.
 TSharedPtr<struct FPall11> Pall11;
 TSharedPtr<struct FEdge13> Edge13; // Nobody and no lens leaves the street.
 TSharedPtr<struct FBody12> Body12; // What a fallen body is made of, and what may lie on it.
 bool Cine10() const;
 void SoloFlight10(float Dt,FMinimalViewInfo& V);
 void Crush(FVector Location,FVector ImpactVelocity,FVector ImpactNormal,UPrimitiveComponent* Fragment);
 TSharedPtr<struct FRunnerImpact> ImpactState;
 float ImpactAge=0.f;
 FString JointStages41,Objects41,Actions41;
 FString CastLog40;
 int32 CastRows40=0;
 int32 ImpactSamples40=0;
 double ImpactMinimum40=10000.;
 double ImpactSpread40=0.,ImpactFace40=0.;
 bool ImpactGuard40=false;
 double ImpactDrop=0.,ImpactMotion=0.,ImpactFloorError=0.;
 int32 ImpactContacts=0,ImpactVisible=0;
 void BeginImpactPose(FVector HitPoint,FVector HitVelocity,FVector HitNormal,UPrimitiveComponent* Fragment);
 void ResetNativeImpact();
 void TickImpactPose(float Dt);
 void CaptureImpactRest(UPrimitiveComponent* Piece);
 int32 ImpactRodContacts=0;
 void ImpactCamera(float Dt,FMinimalViewInfo& View);
 bool Refracture(const FHitResult& Hit,FVector Incoming,int ToolIndex=0);
 TArray<FCluster5> GC5;
 TArray<FStrike5> GC5Hits;
 int32 ReservedLeaves5=0,ActiveRods5=0;
 UPROPERTY(Transient) TObjectPtr<UStaticMesh> GCRebarMesh5;
 void ClearGC5();
 void UpdateGC5(float Dt);
 void LimitFalls5(int32 Incoming);
 bool GC5RepeatTarget(int32 Serial,FVector& World,int32* Index=nullptr) const;
 bool Strain5(FCluster5& Cluster,int32 Item,FVector Point,FVector Normal,FVector Velocity,int32 ToolIndex);
 UFUNCTION()
 void ChaosBreak5(const FChaosBreakEvent& Event);
 UFUNCTION()
 void LandingGC5(const FChaosPhysicsCollisionInfo& Event);
 int32 Rebreaks=0,MovingBreaks=0,ReactivatedWrecks=0,SpentLarge=0,ChipsCleared=0,SplitChildren=0;
 void RegisterBreak();
 void BreakProp(class UInstancedStaticMeshComponent* Source,int32 Item,int Section,FVector Incoming=FVector::ZeroVector);
 void BreakStreet35(FName Model,FVector Centre,FQuat Rotation,FVector Velocity,FVector Spin,bool Repeat);
 void HydrantJet(FVector Ground);
 void UpdateJets(float D);
 void ClearJets();
 UInstancedStaticMeshComponent* MakeStreaks(AActor* Owner35,bool Hot);
 void FlowParticles(UInstancedStaticMeshComponent* Cloud,FVector Base,float Age,float ParcelSeed,bool Hot);
 TArray<FWater35> Jets;
 int32 AdditionalAssemblies35=0;
 double FaceBlink=0.,FaceGaze=0.,FaceSmile=0.;
 int32 DetachedLarge=0,RetainedLarge=0,LargeHandoffs=0,CrushContacts=0,RunoutContacts=0;
 FVector LastRuinRunner=FVector::ZeroVector,CrushPoint=FVector::ZeroVector;
 bool RuinRunnerSet=false,SafetyProbe=false,Crushed=false;
 int32 DirectProps=0;
 bool InDanger() const;
 FVector Corner8(int32 Section) const; // The crossing beside a corner building, if there is one.
 bool Spill10(const FVector& Here) const; // Under a building or a bridge that is coming down.
 bool Strike(const FHitResult& Hit,FVector Incoming,int ToolIndex=0);
 void Litter(FVector P,FVector Kick,int Kind);
 int BagsOpened=0,PaperBits=0,SoftBits=0,CanBits=0,HardBits=0,PlasticHits=0,GlassHits=0,MetalHits=0,RockHits=0,WoodHits=0;
 TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> BagGroups;
 int InitialBags=0;
 FVector BagSample=FVector::ZeroVector;
 int PriorRebreaks=0;
 bool ReviewImpact=false;
 FVector ReviewEye=FVector::ZeroVector,ReviewFocus=FVector::ZeroVector;
 FRandomStream PaperRandom{67319};
 void InspectStreet();
 void RebreakProof();
 int SurfaceOf(const FHitResult& Hit) const;
 void SurfaceContact(int Surface,FVector Point,FVector Normal,float Speed);
 void Debris(FString Shape,FString Finish,FVector P,FVector Size,FRotator Spin,FVector V,bool Big);
 void Burn(FVector P,bool Spill=false);
 double PavingZ(FVector P) const;
 void AnimateFire(FFireSite& Site);
 TArray<FBox> Paving;
 int GroundedLayers=0;
 double MaxFireGap=0.;
 bool AdvanceCity(float D);
 void DisplayMode();
 TArray<FBlockSection> City;
 TMap<TWeakObjectPtr<UPrimitiveComponent>,int32> Owners;
 TArray<FFalling> Masonry;
 TArray<FFireSite> Fires;
 TArray<TWeakObjectPtr<AActor>> Ruins;
 TSharedPtr<struct FRubbleIndex5> RuinIndex5;
 TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> TreadBatches5;
 int Towers=0,TowerCount=0,Spans=0,Fixtures=0,Display=0,PeakFalls=0,FloorContacts=0;
 float Rumble=0,CityGate=0,Shake=0,Drop=0,Turn=0,OrbitPitch=0,Stride=0,Recoil=0,ShowTime=0;
 bool Follow=false,FlightTest=false,BootProof=false,Clean=false;
 float Chase=0,TrailTime=0;
 FVector Track=FVector::ZeroVector;
 FRotator TrackRot=FRotator::ZeroRotator;
 FVector ChaseArm=FVector::ZeroVector;
 float ChaseVisibility=0.f;
 int32 ChaseView=0;
 int TrackingTool=0,FlightFrames=0;
 bool GripReview=false;
 bool Free=false,Inspect=false,Portrait=false,Native=false;
 FRandomStream CityRand;
 TWeakObjectPtr<class UPointLightComponent> Fill;
 void Flash(FVector Point,bool Big);
 void FX(int Kind,FVector P,float Scale=1.f,bool Ground45=false,const TCHAR* SparkSync=TEXT("vfx_spawn"));
 friend class AZeroHud;
 UPROPERTY() TMap<FString,TObjectPtr<UStaticMesh>> Shapes;
 UPROPERTY() TMap<FString,TObjectPtr<UMaterialInterface>> Finishes;
 UPROPERTY() TMap<FString,TObjectPtr<USoundWave>> Clips;
 UPROPERTY() TArray<TObjectPtr<UNiagaraSystem>> Systems;
 UPROPERTY() TObjectPtr<UNiagaraSystem> GroundDust45;
 int GroundPulses45=0,GroundSprites45=0,GroundTimeouts45=0;
 // BodyPose holds bind-space authoring data only during setup. Once live,
 // NativeBody and NovaBody6 refer to the same visible CMC character mesh.
 UPROPERTY() TObjectPtr<UPoseableMeshComponent> BodyPose;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> NativeBody;
 UPROPERTY(Transient) TObjectPtr<AActor> NovaActor6;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> NovaBody6;
 // Rest-space item transforms only. Neither view needs another animated rig.
 FTransform GripBase7[2][4];
 FVector GripSite7[4];
 bool GripReady7=false;
 FString InventoryRows7;
 int32 InventoryPhase7=INDEX_NONE;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> NovaHead6;
 UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> NovaOutfit6;
 int32 PortraitMode6=-1,LastNovaFrame6=INDEX_NONE,PonyPortraitLOD6=INDEX_NONE;
 FString FaceRows6,BodyRows6;
 TArray<FName> LowerBones6;
 bool BeginNova6();
 void UpdateNova6();
 void SampleNova6();
 void EndNova6();
 USkinnedMeshComponent* PresentedBody() const;
 bool SetupNativeComparison();
 void RecordNativePose();
 FString NativePoseTrace,NativeHeader,NativeSupportTrace;
 double HoodYaw=0.,ToeLift[2]={};
 double GripGap[4]={}, ReleaseGap[4]={}, FingerTravel[2]={};
 int GripSamples[4]={}, ReleaseSamples[4]={};
 FVector ReleaseSocket=FVector::ZeroVector;
 FString TurnTrace;
 FString JointTrace=TEXT("frame,time,model,side,release,draw,ax,ay,az,bx,by,bz,cx,cy,cz,wrist,elbow\n");
 double PeakWrist=0.,PeakFlex=0.,PeakPadGap=0.;
 int PadCount=0,PublishSamples=0;
 double PublishGap=0.;
 int MissedBoots=0,TurnSamples=0;
 TWeakObjectPtr<class UPointLightComponent> Rim;
 TWeakObjectPtr<class UPointLightComponent> Bounce6,Glint6;
 void PortraitLights6(bool Show);
 void ApplyNovaRig5(double Yaw,bool Neutral);
 void ApplyGameLights5(bool Immersive);
 bool BindNova();
 bool HasNovaMesh() const;
 UPROPERTY(Transient) TObjectPtr<UTexture2D> LookLUT5;
 UPROPERTY() TObjectPtr<UTexture2D> Logo;
 UPROPERTY() TObjectPtr<UTexture2D> Fade;
 UPROPERTY() TObjectPtr<UTexture2D> Sector;
 UPROPERTY() TObjectPtr<UTexture2D> Glyphs;
 UPROPERTY() TArray<TObjectPtr<UTexture2D>> Inventory;
 UPROPERTY() TObjectPtr<APlayerController> PC;
 UPROPERTY() TObjectPtr<AActor> Block;
 TArray<TWeakObjectPtr<AActor>> Wear;
 TWeakObjectPtr<AActor> GlowStrips[2];
 int StreetTotal=0;
 TArray<FAudioShot> Voices;
 TArray<TWeakObjectPtr<UActorComponent>> Plumes;
 TArray<FRemovedProp> RemovedProps;
 TArray<FShot> Shots;
 TArray<FBit> Bits;
 FRandomStream Rand;
 FVector Eye=FVector::ZeroVector;
 FRotator Look=FRotator(-3,0,0);
 FVector2D Dial=FVector2D::ZeroVector;
 EScreen Screen=EScreen::Title,Parent=EScreen::Title;
 int Seed=2099, Ammo=15, Budget=15, Tool=0, Hover=0, Score=0, Combo=0, Peak=0, PropsBroken=0, Row=0, Quality=2;
 int Vol[5]={80,46,84,56,73};
 bool KeyTest=false,Charging=false,Wheel=false,Zoom=false,Demo=false,Test=false,Capture=false,Muted=false;
 float Clock=0,Power=0,Shoulder=0,Release=0,Swap=0,Chain=0,Settle=0,Foot=0,Gate=0,Wind=0,Tension=0,StepGate=0;
 int Phase=0,Frame=0,TotalShots=0,PeakBits=0,Returns=0,Launches[4]={},HitMask=0,MaxCombo=0,Checks=0,Failures=0;
 double Last=0;
 float Stamp=0,Wait=0;
 FString Folder,Trace,Report;
 FString Onsets38,CostLog38;
 FString LensTrace38,FaceTrace38,PoseIndex38;
 TWeakObjectPtr<UStaticMeshComponent> TestSurface38;
 bool Quiet38=false;
 bool Marker39=false;
 FVector Home=FVector(-3350,0,97);
 TSharedPtr<struct FZeroDisplaySession> DisplaySession;
 FString DisplayNotice;
 void InitDisplay();
 void BrowseDisplay(int Dir);
 void ExitDisplay();
 void RevertDisplay(const TCHAR* Reason);
 void TickDisplay();
 bool DisplayControls();
 float ResolutionScale7() const;
 void ApplyScale7();
 void InputMode7();
 bool ScaleProbe7=false;
 bool TickScaleProbe7(float Dt);
 bool BeginScaleProbe7();
 FString DisplayLabel() const;
 FString OutputLabel7() const;
 int DisplaySeconds() const;
};
