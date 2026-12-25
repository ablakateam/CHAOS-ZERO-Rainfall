#include "Zero.h"
#include "Brands9.h"
#include "Components/DecalComponent.h"
#include "City37.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMesh* AZeroRunner::MeshFor(FString Name)
{
 if(!Shapes.Contains(Name)){
  FString Root=(Name==TEXT("Cube")||Name==TEXT("Cylinder")||Name==TEXT("Plane")||Name==TEXT("Sphere"))?TEXT("/Engine/BasicShapes/"):TEXT("/Game/Zero/Kit/");
  if(Name.Len()==7&&Name.StartsWith(TEXT("Cell38"))&&Name[6]>=TEXT('0')&&Name[6]<=TEXT('5')){
   // Select one all-or-none family, shared by active bodies and ISM batches.
   // The cooked duplicate keeps the original material slots and simple hull.
   static const bool Complete6=[](){
#if UE_BUILD_DEVELOPMENT
    if(FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousEdges6")))return false;
#endif
    for(int32 I=0;I<6;++I)
     if(!FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Zero/Spall6/Cell38%d"),I)))return false;
    return true;
   }();
   if(Complete6)Root=TEXT("/Game/Zero/Spall6/");
  }
  if(Name==TEXT("Cell379")||Name==TEXT("Cell3710")||Name==TEXT("Cell3711")){
   // An incomplete derivative set cannot mix two kinds of steel in a span.
   static const FString Steel7=[](){
    for(const TCHAR* SteelFolder7:{TEXT("/Game/Zero/Flange7B/"),TEXT("/Game/Zero/Flange7/")}){
     bool Complete7=true;
     for(int32 I=9;I<=11;++I)
      Complete7&=FPackageName::DoesPackageExist(FString::Printf(TEXT("%sCell37%d"),SteelFolder7,I));
     if(Complete7)return FString(SteelFolder7);
    }
    return FString(TEXT("/Game/Zero/Kit/"));
   }();
   Root=Steel7;
  }
  Shapes.Add(Name,LoadObject<UStaticMesh>(nullptr,*(Root+Name+"."+Name)));
 }
 return Shapes[Name];
}
UMaterialInterface* AZeroRunner::Mat(FString Name)
{
 if(!Finishes.Contains(Name)){
  const FString Root=Name.StartsWith(TEXT("GC5_"))?TEXT("/Game/Zero/GC5/M_"):TEXT("/Game/Zero/M_");
  Finishes.Add(Name,LoadObject<UMaterialInterface>(nullptr,*(Root+Name+".M_"+Name)));
 }
 return Finishes[Name];
}
void AZeroRunner::Paint(UStaticMeshComponent* Comp,FString Shape,FString Finish)
{
 auto* M=MeshFor(Shape);
 Comp->SetStaticMesh(M);
 for(int i=0;i<M->GetStaticMaterials().Num();i++){
  FString S=Finish;
  if(S==TEXT("Kit")){
   FString Slot=M->GetStaticMaterials()[i].MaterialSlotName.ToString();
   S=Slot=="Signal"?"Gold":Slot=="Trim"?"Cyan":Slot=="Edge"?"Trim":Slot=="Ink"?"Ink":"Fabric";
  }
  if(Finish=="Kit"){
   const FString Slot=M->GetStaticMaterials()[i].MaterialSlotName.ToString();
   if(Slot!="Graphite"&&Slot!="Edge"&&Slot!="Ink"&&Slot!="Trim"&&Slot!="Signal"&&Slot!="WorldGridMaterial")S=Slot;
  }
  const bool Flexible=Finish=="Kit"&&(Shape=="Fork09"||Shape=="Pulse09");
  auto* Surface=Mat(Flexible?TEXT("Carry43_")+S:S);
  if(!Surface)UE_LOG(LogTemp,Error,TEXT("Missing surface %s on %s slot %d"),*S,*Shape,i);
  Comp->SetMaterial(i,Surface?Surface:Mat("Fabric"));
 }
}

void AZeroRunner::BuildDistrict()
{
 // Load all three edge treatments together. The district, small chunks
 // and Geometry Collections retain the original materials. Shared names
 // keep material-family identification intact on the moving slabs.
 bool Edges6=true;
#if UE_BUILD_DEVELOPMENT
 Edges6=!FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousEdges6"));
#endif
 const TCHAR* Grades6[]={TEXT("Cast32"),TEXT("Pier"),TEXT("Masonry")};
 // R8 adds close-up detail to the same three finishes. All or none.
 FString Slabs8=TEXT("/Game/Zero/Slab8/");
 for(const TCHAR* Grade:Grades6)if(!FPackageName::DoesPackageExist(Slabs8+TEXT("M_")+Grade))Slabs8.Reset();
#if UE_BUILD_DEVELOPMENT
 if(FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousSlab8")))Slabs8.Reset();
#endif
 for(const TCHAR* Grade:Grades6){
  const FString Material6=FString(TEXT("M_"))+Grade;
  const FString Path6=(Slabs8.IsEmpty()?FString(TEXT("/Game/Zero/Spall6/")):Slabs8)+Material6;
  UMaterialInterface* Surface6=Edges6&&FPackageName::DoesPackageExist(Path6)
    ?LoadObject<UMaterialInterface>(nullptr,*(Path6+TEXT(".")+Material6)):nullptr;
  Edges6=Edges6&&Surface6;
  Finishes.Add(FString(TEXT("Spall6_"))+Grade,Surface6);
 }
 if(!Edges6)for(const TCHAR* Grade:Grades6)Finishes.Remove(FString(TEXT("Spall6_"))+Grade);
 if(Capture||Test)Report+=Edges6?TEXT("Spall6 active\n"):TEXT("Spall6 original materials\n");
 if((Capture||Test)&&Edges6)Report+=Slabs8.IsEmpty()?TEXT("Slab8 off\n"):TEXT("Slab8 active\n");
 // One pair or neither. Keep the original labels, batching and collider.
 if(SceneOptics5){
  auto RoadMat5=[](const FString& Name5)->UMaterialInterface*{
   const FString Package5=TEXT("/Game/Zero/Look5/")+Name5;
   return FPackageName::DoesPackageExist(Package5)
    ?LoadObject<UMaterialInterface>(nullptr,*(Package5+TEXT(".")+Name5)):nullptr;
  };
  auto* Road5=RoadMat5(TEXT("M_Asphalt"));
  auto* Rain5=RoadMat5(TEXT("M_Rain09"));
  if(Road5&&Rain5){
   Finishes.Add(TEXT("Asphalt"),Road5);
   Finishes.Add(TEXT("Rain09"),Rain5);
  }else{
   SceneOptics5=false;
   UE_LOG(LogTemp,Warning,TEXT("Missing WO5 road film pair. Using previous optics."));
   if(Capture&&Reel42=="Look5"){++Failures;Report+=TEXT("FAIL Look5 missing road materials\n");}
  }
 }
 bool WetStreet6=SceneOptics5;
#if UE_BUILD_DEVELOPMENT
 if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("ZeroPreviousStreet6")))WetStreet6=false;
#endif
 UWorld* W=GetWorld();
 Block=W->SpawnActor<AActor>();
 auto* Anchor=NewObject<USceneComponent>(Block);
 Block->SetRootComponent(Anchor);
 Anchor->SetMobility(EComponentMobility::Static);
 Anchor->RegisterComponent();
 FRandomStream Random(8174),Weathering(98562);
 auto R=[&](int A,int B){return Random.RandRange(A,B);};
 TMap<FString,UInstancedStaticMeshComponent*> Batches;
 int Section=INDEX_NONE;
 FName Appliance=NAME_None;
 Life37=MakeShared<FCityLife37>();
 int32 Pendulum=INDEX_NONE;
 auto Suspend=[&](FVector Pivot,FCityLife37::ELoad Kind){
  Pendulum=Life37->Swings.AddDefaulted();
  auto& Arm=Life37->Swings[Pendulum];
  Arm.Pivot=Pivot;Arm.Section=Section;Arm.Load=Kind;
  Arm.Tilt=Arm.Velocity=FVector2D::ZeroVector;
 };
 auto Group=[&](EBlockType Type,FVector P,FRotator R,double H){
  Section=City.AddDefaulted();
  auto& B=City[Section];B.Type=Type;B.P=P;B.R=R;B.H=H;
  if(Type==EBlockType::Tower)TowerCount++;
 };
 auto Put=[&](FString Shape,FString Finish,FVector P,FVector Size,FRotator Rot=FRotator::ZeroRotator,bool Solid=false){
  FString K=FString::FromInt(Section)+"/"+Shape+Finish+(Solid?"_body":"");
  if(!Appliance.IsNone())K+=Appliance.ToString();
  if(Pendulum!=INDEX_NONE)K+="/s"+FString::FromInt(Pendulum);
  auto*& C=Batches.FindOrAdd(K);
  if(!C){
   C=NewObject<UInstancedStaticMeshComponent>(Block);
   C->SetupAttachment(Anchor);
   const bool Cable=Section!=INDEX_NONE&&City[Section].Type==EBlockType::Cable;
   C->SetMobility(Cable||Pendulum!=INDEX_NONE?EComponentMobility::Movable:EComponentMobility::Static);
   if(Pendulum!=INDEX_NONE)Life37->Swings[Pendulum].Parts.Add(C);
   if(Cable)Life37->Lines.Last().Cord=C;
   if(!Solid&&Shape=="Cylinder"&&Finish=="Ink")Wires8.Add(C);
   // Stable room occupancy across resets and independent of collision RNG.
   C->InstancingRandomSeed=7157+349*(Section+1)+11*Batches.Num();
   if(Section!=INDEX_NONE){
    City[Section].Sources.Add(C);
    if(Solid){City[Section].Solid.Add(C);Owners.Add(C,Section);}
   }
   if(!Appliance.IsNone()){
    if(Solid)C->ComponentTags.AddUnique("Furniture");
    C->ComponentTags.AddUnique(Appliance);
   }
   Paint(C,Shape,Finish);C->SetCanEverAffectNavigation(false);
   C->SetCollisionProfileName(Solid?"BlockAll":"NoCollision"); C->SetGenerateOverlapEvents(false);
   if(Solid){
    const int Physical42=Section==INDEX_NONE&&Finish=="Ink"?1:
     Finish=="Pane"||Finish=="Lite32"||Finish=="Glass"||Finish=="Window"?8:
     Finish=="Rust"||Finish=="Trim"||Finish=="Frame32"||Shape=="Kei03"||Shape=="Pole03"?7:
     Finish=="Patina03"||Appliance=="OfficeDesk33"||Appliance=="OfficeShelf33"?9:6;
    C->SetPhysMaterialOverride(Material42(Physical42));
   }
   const bool Detail=!Solid&&(Shape=="Fan"||Shape=="Cylinder"||Shape.StartsWith("Chip")||
                    Finish=="Brass"||Finish=="Stripe"||Finish=="Slate"||Finish=="Rust");
   const bool Glazing=Finish=="Lite32"||Finish=="Skyline32";
   const bool Slender=Finish=="Frame32"&&!Solid;
   C->SetCastShadow(!Detail&&!Slender&&!Glazing&&Shape!="Plane"&&Shape!="Sheet9"&&!Shape.StartsWith("Mark9")&&!Shape.StartsWith("Word9")&&!Shape.StartsWith("Neon10")&&Finish!="Warm"&&Finish!="Window"&&Finish!="Tar");
   if(Detail)C->SetCullDistances(3850,5450);
   else if(Slender)C->SetCullDistances(7300,9300);
   else if(!Solid&&!Glazing&&Finish!="Window"&&Finish!="Warm"&&Finish!="Wall")C->SetCullDistances(10500,14500);
  }
  FVector Ext=MeshFor(Shape)->GetBounds().BoxExtent*2;
  // BasicShapes/Plane maps the lower-right corner to UV zero. Rotate the
  // printed surface around its own normal, preserving the powered face.
  if((Shape=="Plane"||Shape=="Sheet9")&&(Finish.StartsWith("Blade36")||Finish.StartsWith("Shop36")||
       Finish.StartsWith("Route36")||Finish=="Terminal36"||Brands9::Print(Finish)))
   Rot=(Rot.Quaternion()*FQuat(FVector::UpVector,PI)).Rotator();
  C->AddInstance(FTransform(Rot,P,Size/Ext.ComponentMax(FVector(1))));
  return C;
 };
 auto Box=[&](FString M,FVector P,FVector Size,bool Solid=false){Put("Cube",M,P,Size,FRotator::ZeroRotator,Solid);};
#if UE_BUILD_DEVELOPMENT
 if(W->GetMapName().EndsWith(TEXT("MotionLab"))){
  // A continuous collider. Distance marks stay outside the contact lane.
  Box("Slate",{0,0,-15},{18000,12000,30},true);
  for(int i=-75;i<=75;i++)for(int Side:{-1,1})
   Box(i%5 ? "Trim":"Gold",{100.*i,Side*155.,.05},{2.,i%5?20.:48.,.1});
  for(auto& Batch:Batches)Batch.Value->RegisterComponent();
  BuildAtmosphere();
  UE_LOG(LogTemp,Display,TEXT("MotionLab surface Z=0 cm, markers every metre, no district actors"));
  return;
 }
#endif
 auto Wire=[&](FVector A,FVector B,float D,FString M){
  Put("Cylinder",M,(A+B)*.5,FVector(D,D,(A-B).Size()+1),FRotationMatrix::MakeFromZ(B-A).Rotator());
 };
 auto Light=[&](FVector P,FLinearColor Col,float Watt,float Range,bool Shadow=false){
  auto* L=NewObject<UPointLightComponent>(Block);L->SetupAttachment(Anchor);
  if(Section!=INDEX_NONE)City[Section].Sources.Add(L);
  L->SetMobility(EComponentMobility::Movable);L->SetRelativeLocation(P);L->SetIntensityUnits(ELightUnits::Candelas);
  L->SetIntensity(Watt);L->SetLightColor(Col); L->SetAttenuationRadius(Range); L->SetSourceRadius(13);
  L->SetCastShadows(Shadow);L->SetVolumetricScatteringIntensity(.73f);L->RegisterComponent();
  return L;
 };
 auto Circuit=[&](UStaticMeshComponent* Panel,FVector Centre,FVector Socket,FVector Normal,
                  UPointLightComponent* Spill,bool DoubleSided=false){
  auto& C=Circuits.AddDefaulted_GetRef();
  C.Section=Section;C.Centre=Centre;C.Socket=Socket;C.Normal=Normal;
  C.bDoubleSided=DoubleSided;
  C.Face=Panel->CreateDynamicMaterialInstance(0);
  C.Spill=Spill;
  C.SpillWatts=Spill?Spill->Intensity:0.f;
  C.Rated=GridNoise.FRandRange(.68f,1.035f);
  SetSignLevel(C,1.f);
 };
 const FLinearColor Amber(1,.408f,.146f),Ice(.152f,.70f,1);
 // Imported street props use surveyed bottom centres in centimetres. Resolve the
 // actual pivot as part of the transform so recentered and ground-origin FBXs agree.
 auto Sack=[&](FVector SackBase,int Variant,double Yaw){
  static const FVector Size[]={{44,47,70},{51,45,53},{42,38,57}};
  const FString Shape=FString::Printf(TEXT("Bag33%d"),Variant);
  const auto Bounds=MeshFor(Shape)->GetBounds();
  const FRotator Rotation(0,Yaw,0);
  const auto P=SackBase+FVector(0,0,Size[Variant].Z*.5)-Rotation.RotateVector(Bounds.Origin*Size[Variant]/(2.*Bounds.BoxExtent));
  const int Old=Section;Section=INDEX_NONE;
  auto* C=Put(Shape,"Kit",P,Size[Variant],Rotation,true);
  C->ComponentTags.AddUnique("RefuseBag");
  BagGroups.AddUnique(C);
  ++InitialBags;
  Section=Old;
 };
 auto StreetAsset=[&](const FString& Asset,FVector Ground,double Yaw){
  auto* Model=MeshFor(Asset);
  if(!Model||!Mat(Asset))return;
  const auto Bounds=Model->GetBounds();
  if(Bounds.BoxExtent.GetMin()<.5)return;
  const bool Stall=Asset=="Yatai03";
  const FVector Size=Asset=="Kei03"?FVector(350,157,186):Stall?FVector(145,232,230):FVector(104,167,136);
  const FRotator Facing(0,Yaw,0);
  const FVector Offset=Bounds.Origin*(Size/(Bounds.BoxExtent*2.));
  const FVector Centre=Ground+FVector(0,0,Size.Z*.5);
  Put(Asset,Asset,Centre-Facing.RotateVector(Offset),Size,Facing,true)->ComponentTags.AddUnique(TEXT("StreetProp"));
  // The warm counter bulb belongs to the same collapse group as its cart.
  if(Stall)Light(Ground+Facing.RotateVector({84,-51,164}),{1.f,.46f,.17f},19.f,265.f);
 };
 // The street surface over the blocker is at Z=0. Keep the actual kerb
 // and paving footprints for effects. Bodies and props can move away.
 Paving.Reset();
 auto Surface=[&](FVector Centre,FVector Size){
  Paving.Add(FBox(Centre-Size*.5,Centre+Size*.5));
  Box("Pier",Centre,Size,true);
 };
 // Cross-shaped carriageway and four service lanes. Pavement pieces share a single blocker.
 // Keep the shared collision plane just under the road skin to avoid z-fighting.
 Box("Ink",{0,0,-62.05},{11800,11800,124},true);
 for(int x=-6;x<6;x++)for(int y=-6;y<6;y++){
  // Rotate square patches in quarter turns to break up repeating rain stains.
  Put("Cube",(x+2*y)%4?"Asphalt":"Rain09",{x*960.+480,y*960.+480,-4},{960,960,8},
      FRotator(0,90*Weathering.RandRange(0,3),0));
 }
 for(int s:{-1,1}){
  for(int x=-5100;x<5100;x+=300){
   if(abs(x)>750){
    const double Crack=Weathering.RandRange(-94,90);
    Box("Paint",{x-75.+Crack*.5,s*485.,.54},{140+Crack,6,.55});
    Box("Paint",{x+75.+Crack*.5,s*485.,.54},{140-Crack,6,.55});
    Box("White",{double(x),s*19.,.63},{163,5,.5});
    Box("White",{s*14.,double(x),.61},{5,164,.5});
    Surface({double(x),s*553.,6},{297,31,12});
    Surface({double(x),s*713.,5},{298,287,10});
    Box("Trim",{double(x),s*529.,1},{74,16,1});
    for(int n=0;n<8;n++)Box("Ink",{x-32.+9*n,s*529.,1.8},{4,14,1});
    if((x/300)%2==0){
     Box("Trim",{x+111.,s*24.,1},{11,7,1.4});
     Box("White",{x+108.,s*24.,1.72},{3,6,.35});
     Box("Paint",{x+114.,s*24.,1.72},{3,6,.35});
    }
    // Tactile ribbed tiles either side of the tram crossings.
    if(abs(x)<1580||abs(x+2850)<330){
     for(int n=-2;n<=2;n++)Box("Paint",{double(x),s*(592.+6*n),10.5},{289,3,1});
     for(int edge:{-1,1})Box("Ink",{x+edge*147.,s*592.,10.27},{2,31,.48});
    }
   }
   if(x%600==0){
    for(int j=0;j<3;j++)Box("Paint",{double(x+j*48),s*465.,.7},{22,13,.6});
   }
  }
  for(int z=-6;z<=6;z++){
   Box("White",{s*775.,z*78.,.85},{228,45,.8});
   Box("White",{z*78.,s*743.,.85},{43,210,.8});
   if(s==1){
    double Gap=Weathering.RandRange(-60,62);
    Box("White",{-2914.+.5*Gap,z*78.,.85},{102+Gap,43,.8});
    Box("White",{-2806.+.5*Gap,z*78.,.85},{102-Gap,43,.8});
    for(int k=0;k<4;k++)Box("White",{-2860.+Gap,z*78.+k*10.-15,.85},
      {Weathering.FRandRange(1.f,5.f),8,.8});
   }
  }
 }
 // Loading aprons in the four cross lanes. Only painted relief sits above
 // the existing asphalt. Stagger inspection covers away from booth doors.
 for(int s:{-1,1})for(int end:{-1,1}){
  const double X=3260.*s,Side=end*s;
  for(int k=0;k<8;k++){
   const double Y=end*(989.+124*k);
   Box("Paint",{X+Side*276,Y,.59},{7,k%3?119.:95.,.58});
   Put("Cube","Paint",{X+Side*342,Y,.67},{13,151,.62},FRotator(0,47*s,0));
   if(k%2==0)Box("White",{X-Side*305,Y,.67},{6,79,.57});
  }
  const double CoverX=X-Side*173,CoverY=end*(s>0?1290.:1684.);
  Put("Cylinder","Frame32",{CoverX,CoverY,.45},{91,91,.84});
  Put("Cylinder","Ink",{CoverX,CoverY,1.01},{83,83,.48});
  for(int k=-4;k<=4;k++){
   const double Width=2*FMath::Sqrt(1420.-64*k*k);
   Box("Trim",{CoverX,CoverY+k*8.,1.38},{Width,3,.46});
  }
  for(int k=-1;k<=1;k++)Box("White",{X+74*k,end*2124.,.77},{54,8,.44});
 }
 // Elevations in facade-local coordinates. Local X runs along each street, Y into the building.
 auto Front=[&](FVector O,double Yaw,int Variant,bool Detailed){
  FRotator Y(0,Yaw,0);
  auto At=[&](double x,double y,double z){return O+Y.RotateVector(FVector(x,y,z));};
  auto B=[&](FString M,double x,double y,double z,double a,double b,double c,bool Body=false){
   Put("Cube",M,At(x,y,z),{a,b,c},Y,Body);
  };
  int Floors=R(5,13);double H=Floors*370+510;
  Group(EBlockType::Tower,O,Y,H);
  // Near and far streets share a kit, but the stalls sit on different sides of
  // the route. The raised pavement only runs along the central avenue.
  if(O.Equals({-2300,-880,0}))StreetAsset("Yatai03",At(-184,-215,10),100.);
  if(O.Equals({1340,-880,0}))StreetAsset("Yatai03",At(-158,-211,10),84.);
  if(O.Equals({-3260,3260,0}))StreetAsset("Yatai03",At(-175,-211,0),-93.);
  if(O.Equals({4220,-880,0}))StreetAsset("Salvage03",At(-214,-181,10),95.);
  if(O.Equals({-880,4220,0}))StreetAsset("Salvage03",At(-230,-195,0),-11.);
  if(O.Equals({-880,-2520,0}))StreetAsset("Kei03",{-434,-2522,0},87.);
  if(O.Equals({3260,3260,0}))StreetAsset("Kei03",{3670,2450,0},-7.);
  const int Shop=(Variant+Section)%6;
  // A shop has one identity across its canopy, perpendicular sign and awning.
  // The diner and sushi shop face the two existing food carts.
  const int N=O.Equals({-3260,-3260,0})?2:O.Equals({-4220,-3260,0})?7:
              O.Equals({3260,-3260,0})?0:O.Equals({4220,-3260,0})?3:
              O.Equals({-3260,3260,0})?5:O.Equals({-4220,3260,0})?4:
              O.Equals({3260,3260,0})?6:O.Equals({4220,3260,0})?1:
              // R9. The four corners of the crossing: Ablaka, ForkTag, EboxLab, Salonity.
              O.Equals({-2300,-880,0})?5:O.Equals({1340,-880,0})?1:
              O.Equals({-1340,-880,0})?2:O.Equals({-2300,880,0})?7:
              O.Equals({1340,880,0})?6:
              O.Equals({-1340,880,0})?0:(Section*5+Section/3+Variant%3)%8;
  const bool Hot=N%2!=0;
  const FString Tenant9=Brands9::Tenant(N);
  const bool Cafe=N==1||N==5||N==7;
  const auto FaceFront=FRotationMatrix::MakeFromXZ(Y.RotateVector(FVector(1,0,0)),Y.RotateVector(FVector(0,-1,0))).Rotator();
  const auto FaceBack=FRotationMatrix::MakeFromXZ(Y.RotateVector(FVector(-1,0,0)),Y.RotateVector(FVector(0,1,0))).Rotator();
  const int Style32=(Variant+Section*3)%4;
  City[Section].ElevationStyle=Style32;
  const bool ConcreteCore=Style32==0||Style32==2;
  const FString Clad=ConcreteCore?"Cast32":"Panel32";
  const FString Infill=ConcreteCore?"Panel32":"Cast32";
  // A single continuous blocker sits 4 cm behind the front glazing and
  // 1 cm behind the flank glazing. Both report the same section on contact.
  B(Clad,0,564,H*.5,952,1134,H,true);
  FRandomStream Shopfit(69731+Section*53);
  for(int side:{-1,1}){
   const auto SideFace=FRotationMatrix::MakeFromXZ(Y.RotateVector({0,double(side),0}),
                         Y.RotateVector({double(side),0,0})).Rotator();
   // Keep both side walls inside the 960 cm party-wall spacing. They can
   // become exposed when the next block goes down.
   for(int col=0;col<=3;col++){
    const double y=90+col*306.;
    B(Infill,side*477,y,H*.5,4.8,44,H);
   }
   for(int j=0;j<Floors;j++){
    const double z=674.+j*370;
    B("Frame32",side*477.5,544,z-99,4.6,968,15);
    B(Infill,side*477,544,z+129,4,974,47);
    for(int col=0;col<3;col++){
     const double y=243+col*306.;
     if(col==Style32&&j%4==1){
      Put("Plane","Fret03",At(side*477,y,z),{117,134,1},SideFace);
      continue;
     }
     Put("Plane","Lite32",At(side*477,y,z),{252,185,1},SideFace);
     B("Frame32",side*478,y,z,3.5,6,188);
     if(j<4)B("Frame32",side*478,y,z+40,3.2,258,5);
    }
   }
   for(int k=0;k<3;k++)
    Put("Plane","Fret03",At(side*477,257+244*k,247),{148,124,1},SideFace);
   // Only the exposed ends of a row have public service entrances. Keep
   // dressing on the owning wall so a collapse takes every fitting with it.
   const double Edge=FMath::Abs(At(side*480.,0,0).X);
   if(Detailed&&FMath::Abs(O.Y)<900&&(Edge<900||FMath::Abs(Edge-3260)<500)){
    const double Door=Section%2?766.:244.;
    const double Duct=Door>500?288.:785.;
    const bool WarmEnd=(O.X>0)!=(O.Y>0);
    auto SideBox=[&](FString M,double d,double y,double z,double a,double b,double c){
     B(M,side*(476+d),y,z,a,b,c);
    };
    SideBox("Ink",6,Door,128,12,182,256);
    SideBox("Panel32",13,Door,121,6,148,236);
    for(int e:{-1,1}){
     SideBox("Frame32",17,Door+e*81,129,28,11,258);
     SideBox("Paint",21,Door+e*81,99,24,12,19);
    }
    SideBox("Trim",20,Door-47,108,12,4,51);
    SideBox("Ink",18,Door,180,7,98,49);
    Put("Plane","Terminal36",At(500*side,Door,180),{94,47,1},SideFace);
    SideBox("Frame32",42,Door,281,99,212,13);
    SideBox(WarmEnd?"Warm":"Window",69,Door,271,15,132,8);
    for(int j=0;j<3;j++){
     double d=Duct-103.+25*j;
     Wire(At(510*side,d,9),At(510*side,d,1300+105*j),j?13:19,j?"Trim":"Rust");
     for(int h=0;h<7;h++)SideBox("Rust",34,d,45+192*h,25,25,11);
     Wire(At(510*side,d,1300+105*j),At(474*side,d,1300+105*j),j?13:19,"Trim");
    }
    SideBox("Frame32",26,Duct+52,148,62,151,168);
    Put("Plane","Fret03",At(side*535,Duct+52,148),{141,152,1},SideFace);
    for(int k=0;k<6;k++)SideBox("Trim",63,Duct+52,91+k*23,14,144,5);
    for(int k=0;k<3;k++)SideBox("Frame32",27,555,379+k*34,52,1105,9);
    for(int k=0;k<8;k++)SideBox("Rust",27,69+k*137,414,58,12,96);
    for(int j=1;j<Floors;j+=3){
     double Z=548.+370*j;
     SideBox("Cast32",39,Duct,Z,91,294,24);
     SideBox("Frame32",84,Duct,Z+96,6,292,7);
     for(int k=-2;k<=2;k++)SideBox("Frame32",84,Duct+k*71,Z+50,6,6,92);
     SideBox("Frame32",40,Duct,Z-18,17,168,11);
     SideBox(WarmEnd?"Warm":"Window",40,Duct,Z-25,12,144,4);
    }
    if(Quality>0){
     auto* Sconce=Light(At(609*side,Door,242),WarmEnd?FLinearColor(1,.57f,.24f):FLinearColor(.27f,.69f,1),76,562);
     Sconce->SetSourceRadius(28);
     Sconce->SetVolumetricScatteringIntensity(.19f);
    }
   }
  }
  for(int a=-2;a<=2;a++)B("Frame32",a*208,1142,H/2,19,28,H);
  for(int j=0;j<Floors;j++){
   for(int k=0;k<4;k++)
    Put("Plane","Lite32",At(-312+208*k,1135,674+j*370),{197,182,1},FaceBack);
   B(Infill,0,1142,548+j*370,904,46,40);
  }
  B("Panel32",0,-9,229,949,29,458,true);
  B("Ink",0,-28,183,861,20,348);
  for(int i=-1;i<=1;i++){
   B("Cast32",i*426,-43,211,54,94,422,true);
   for(int side:{-1,1})B("Frame32",i*426+side*23,-91,230,4,5,368);
   B("Ink",i*426,-92,95,35,8,158);
   B("Paint",i*426,-98,149,38,3,17);
  }
  for(int i:{-1,1}){
   const double Mid=205*i;
   if((i<0&&Shop%3!=0)||(i>0&&Shop==0)){
    // Recessed ticket windows alternate with closed shutters. The jambs, mullions
    // and handles sit at different depths, keeping the grazing reflections apart.
    B("Glass",Mid,-46,159,354,14,279,true);
    Put("Plane","Lite32",At(Mid,-54,165),{346,240,1},FaceFront);
    B("Ink",Mid,-57,58,347,8,83);
    for(int bar=-2;bar<=2;bar++)B("Trim",Mid+bar*86,-64,159,8,23,282);
    for(int side:{-1,1}){
     B("Brass",Mid+side*12,-76,131,3,4,64);
     for(int end:{-1,1})B("Trim",Mid+side*12,-69,131+end*30,4,17,4);
     B("Blue",Mid+side*131,-57,144,72,6,72);
     B("Trim",Mid+side*131,-61,147,62,4,56);
     for(int n=0;n<4;n++)B(n==3?"Paint":"White",Mid+side*130,-64,131+11*n,
                             11+Weathering.RandRange(0,36),1.8,3);
    }
    B("Trim",Mid,-69,227,355,29,9);
    B("Ink",Mid,-62,284,353,25,82);
    for(int k=0;k<6;k++)B("Slate",Mid,-76,254+k*12,349,8,6);
    B("Pier",Mid,-73,16,357,48,12);
    B(Hot?"Warm":"Window",Mid,-79,239,319,7,5);
   }else{
    B(Variant%3?"Panel32":"Frame32",Mid,-50,170,361,17,315,true);
    for(int j=0;j<24;j++){
     const double z=23+j*12.6;
     B("Frame32",Mid,-61,z,356,7,2.8);
     if(Detailed&&j%6==3){
      B("Rust",Mid+117*i,-65,z,75,2,4);
      for(int e:{-1,1})B("Brass",Mid+117*i+e*31,-67,z,3,2,3);
     }
    }
    B("Rust",Mid,-64,24,360,6,11);
    for(int edge:{-1,1})B("Trim",Mid+edge*174,-69,168,13,19,311);
    B("Ink",Mid,-70,96,43,16,17);
    B("Brass",Mid,-82,94,21,10,6);
    if((Shop+i)%2){
     B("Ink",Mid-74,-68,172,69,7,48);
     Put("Plane","Caution03",At(Mid-74,-72,172),{65,39,1},FaceFront);
     for(int end:{-1,1})B("Brass",Mid-74+end*32,-73,172,3,3,4);
    }
   }
   B("Ink",Mid,-80,360,380,110,30);
   B(Hot?"Warm":"Cyan",Mid,-133,352,Shop==2?150:260,5,6);
   for(int rail:{-1,1})B("Trim",Mid+rail*150,-135,361,5,9,28);
  }
  if(Detailed){
   // Surface-mounted lockbox and bell wiring on the centre pier.
   // Give the projecting housing its own blocking face so the camera and hands respect it.
   B("Frame32",0,-104,185,31,22,51,true);
   B("Panel32",0,-116,186,27,4,46);
   for(int n=0;n<5;n++)B("Ink",0,-119,193+n*2.8,18,2,1.2);
   for(int n=0;n<3;n++)for(int m=-1;m<=1;m++)
    B("Frame32",m*6,-120,168+n*6,4,4,4);
   B(Hot?"Gold":"Cyan",0,-120,187,11,2,1.6);
   Wire(At(-8,-104,211),At(-8,-104,353),4,"Trim");
   for(int n=0;n<3;n++)B("Rust",-8,-99,235+49*n,13,16,6);
  }
  B("Cast32",0,-80,462,958,210,36,true);
  B("Ink",0,-172,419,905,27,71);
  if(Detailed)Life37->Drips.Add({Section,At(337,-189,441)});
  if(Cafe){
   // Divided noren, stitched hems, hanging brass rings and ribbed paper lanterns.
   const FString Dye=N==5?"EnamelRed":N==7?"Canvas03":"Blue";
   Wire(At(-431,-199,432),At(431,-199,432),6,"Brass");
   for(int k=-4;k<=4;k++){
    const double X=k*75.,Drop=91+3*((k*k+N)%4);
    const double Fold=FMath::Sin(k*3.5+Section)*5.;
    if(Detailed)Suspend(At(X,-199,432),FCityLife37::ELoad::Cloth);
    Put("Cube",Dye,At(X,-201-Fold,424-Drop*.5),{71,3,Drop},FRotator(0,Yaw,Fold));
    B("EnamelIvory",X,-205-2*Fold,431-Drop,70,2,2);
    Pendulum=INDEX_NONE;
    for(int e:{-1,1})B("Canvas03",X+e*24,-199,427,9,9,18);
   }
   for(int e:{-1,1}){
    const double X=e*392.;
    Suspend(At(X,-197,433),FCityLife37::ELoad::Lantern);
    Wire(At(X,-197,433),At(X,-197,385),3,"Ink");
    Put("Sphere",N==5?"Ruby":"Warm",At(X,-197,347),{48,48,81},Y);
    for(int k=-3;k<=3;k++){
     double D=49.*FMath::Sqrt(1.-k*k*.056);
     Put("Cylinder","Rust",At(X,-197,347+9*k),{D,D,1.4},Y);
    }
    for(int z:{307,387})Put("Cylinder","Ink",At(X,-197,z),{23,23,9},Y);
    if(Detailed){
     auto& Arm=Life37->Swings[Pendulum];
     Arm.LightOrigin=At(X,-209,296);
     Arm.Light=Light(Arm.LightOrigin,N==5?FLinearColor(1,.11f,.035f):FLinearColor(1,.48f,.19f),37,422);
     Arm.Light->SetShadowBias(.38f);
     Arm.Light->ContactShadowLength=.026f;
    }
    Pendulum=INDEX_NONE;
   }
  }else{
   B(Hot?"Gold":"Cyan",0,-190,404,833,4,5);
   for(int i=0;i<4;i++)B(Hot?"Warm":"Window",i*193-292,-190,430,157,5,9);
   if(Detailed){
    Put("Plane","Terminal36",At(-95,-86,170),{80,40,1},FaceFront);
    B("Ink",-95,-80,170,86,10,45);
   }
  }
  // Piers form deep returns beside three independent bays. The continuous
  // perimeter beams and a projecting sill cast a shadow above each opening.
  for(int k=-3;k<=3;k+=2){
   const bool Corner=FMath::Abs(k)==3;
   const double X=Corner?double(k)*151.5:k*146.;
   const double Depth=Corner?81.:Style32==1?75.:42.;
   B(Corner?Clad:Infill,X,2-Depth*.5,(H+480)*.5,Corner?42.:22.,Depth,H-480,Corner);
   B("Frame32",X,1-Depth,(H+480)*.5,Corner?17.:6.,5,H-480);
  }
  for(int j=0;j<Floors;j++){
   const double Level=510+370*j;
   // Draw in the original order so the appearance of one shop never moves
   // the towers, rooftop masts or signage farther along the seeded street.
   int Shades[7];
   for(int& Shade:Shades)Shade=R(0,9)<3?R(0,3):4;
   B(Clad,0,-16,Level+16,950,51,31);
   B("Frame32",0,-31,Level+258,877,69,14);
   for(int bay=-1;bay<=1;bay++){
    const double X=bay*292.,Z=Level+164;
    const bool Mechanical=Style32==3&&bay==1&&j%3==2;
    const int Shade=Shades[bay+1];
    Put("Cube",Infill,At(X,-14,Level+313),{286,32,86},Y)->ComponentTags.AddUnique(TEXT("Spandrel32"));
    B("Frame32",X,-26,Level+54,283,61,13);
    if(Mechanical){
     B("Frame32",X,-11,Z,263,27,201);
     Put("Plane","Fret03",At(X,-26,Z),{247,180,1},FaceFront);
     for(int n=-3;n<=3;n++)B("Panel32",X,-34,Z+n*25,258,26,5);
    }else{
     if(DressRoom(Section,j,bay))continue;
     Put("Plane","Lite32",At(X,-7,Z),{268,206,1},FaceFront);
     const double Split=Style32==0?0.:Style32==1?41.:-42.;
     B("Frame32",X+Split,-15,Z,6.6,24,205);
     B("Frame32",X,-16,Z+(Style32==2?-53.:54.),269,23,6);
     if(Detailed&&j<5){
      for(int Edge:{-1,1}){
       B("Frame32",X+Edge*132,-11,Z,6,18,204);
       B("Frame32",X+Edge*132,-32,Level+313,4,6,82);
      }
      // Fixed light and opening sash have different depths and handles.
      B("Frame32",X+Split+10,-24,Z-8,4,13,25);
      if(Shade==0){
       B("Rust",X,-31,Z+76,269,46,9);
       for(int n=0;n<4;n++)B("Panel32",X,-32,Z+66-14*n,261,31,4);
      }
     }
    }
    if(Detailed&&j<4&&Shades[bay+4]<2){
     // Spalled corner, exposed aggregate and short sections of reinforcing bar.
     const double X0=X+Shopfit.RandRange(-78,78);
     B("Ink",X0,-31,Level+301,81,5,34);
     for(int bar:{-1,1})B("Rust",X0,-35,Level+301+bar*7,89,4,4);
     for(int n=0;n<4;n++){
      const double DX=X0+Shopfit.RandRange(-39,39);
      Put("Chip1","Cast32",At(DX,-34,Level+302+(n%2?17.:-18.)),{30,12,21},
          FRotator(Shopfit.RandRange(-27,27),Yaw,0));
     }
    }
   }
   const bool Landing=Style32==1?j%4==1:(j+Style32)%3==1&&j>0;
   if(Landing){
    const double Width=Style32==0?893.:572.;
    const double X=Style32==0?0.:(Style32==3?139.:-139.);
    B("Cast32",X,-61,Level,Width,143,31,true);
    B("Frame32",X,-126,Level+107,Width,8,8);
    B("Frame32",X,-126,Level+57,Width,5,4);
    for(int k=-4;k<=4;k++)B("Frame32",X+k*(Width-18)/8,-126,Level+59,5,6,97);
    for(int edge:{-1,1})B("Frame32",X+edge*(Width*.5-9),-78,Level+107,5,96,7);
   }
   if(j<7&&(j+Variant)%3==0){
    const double UnitX=(j==3||j==1)?248.:Detailed&&j<3?-124.:Shades[6]<3?248.:-92.;
    B("Frame32",UnitX,-55,Level+39,155,105,12);
    Put("Fan","Kit",At(UnitX,-66,Level+96),{74,133,100},FRotator(0,Yaw-90,0));
    for(int end:{-1,1}){
     B("Ink",UnitX+end*55,-65,Level+28,11,111,10);
     Wire(At(UnitX+end*55,-110,Level+28),At(UnitX+end*55,-12,Level-17),5,"Trim");
    }
    if(Detailed&&j<4){
     Wire(At(UnitX-64,-70,Level+69),At(UnitX-89,-70,Level+69),5,"Rust");
     Wire(At(UnitX-89,-70,Level+69),At(UnitX-89,-70,Level-31),5,"Rust");
     Wire(At(UnitX-89,-70,Level-31),At(UnitX-89,0,Level-31),5,"Rust");
    }
   }
  }
  for(int i=0;i<5;i++){
   B("Ink",i*190-380,-77,384,123,18,22);
   B("Trim",i*190-380,-127,493,9,89,54);
  }
  for(int a:{-1,1})for(int j=0;j<6;j++){
   const double x=a*421,y=-107,z=229+43*j;
   B(j%2?"Stripe":"Rust",x,y,z,32,5,11);
   B("Trim",x,y-4,z,8,4,7);
  }
  B("Frame32",0,560,H+32,959,1200,64,true);
  B("Cast32",0,2,H+103,950,47,87);
  B("Panel32",0,1,H+150,954,57,9);
  const double PentX=Style32%2?214.:-174.;
  const double PentH=Style32==0?402.:258.;
  B(Infill,PentX,290,H+64+PentH*.5,345,381,PentH,true);
  B("Frame32",PentX,290,H+PentH+69,364,399,16);
  for(int k:{-1,1})Put("Plane","Fret03",At(PentX+k*76,98,H+207),{121,134,1},FaceFront);
  for(int k=0;k<5;k++){
   const double Mast=R(451,830);
   if(k>Style32+1)continue;
   const double X=PentX+(k-2)*53;
   B("Panel32",X,160,H+PentH+Mast*.32+64,k?8:15,10,Mast*.64);
   if(!k){
    B("Frame32",X,160,H+PentH+Mast*.55,137,8,10);
    B("Ruby",X,160,H+PentH+Mast*.64+73,12,12,19);
   }
  }
  for(int k=0;k<3;k++){
   double t=-395+k*31;
   Wire(At(t,-117,20),At(t,-117,H),k==1?24:15,k?"Trim":"Rust");
   for(int j=0;272*j+45<H;j++){
    B("Ink",t,-117,272*j+45,31,32,10);
    if(k==1&&j%2==0)B("Frame32",t,-59,272*j+45,98,118,7);
   }
  }
  double High=R(720,1095),Wide=R(97,169);
  // Double sided enamel blade, conduit and luminous typography.
  const FLinearColor Wash=N==5?FLinearColor(1,.173f,.105f):N==2?FLinearColor(.18f,1,.67f):
                         N==6?FLinearColor(1,.17f,.58f):Hot?Amber:Ice;
  auto* Pool=Detailed?Light(At(Cafe?115.:40.,-260,312),Wash,Cafe?86.f:70.f,703):nullptr;
  // The four aisle-facing shop circuits share the existing spill, voltage
  // and collapse group. Let their vertical sources reach the wet lanes.
  // Local Z is the UE point-light line axis. The undeformed light frame
  // is world upright even where the shop model has a half turn.
  if(Pool){
   const bool Arcade5=SceneOptics5&&FMath::Abs(O.X)==2300.&&FMath::Abs(O.Y)==880.;
   Pool->SetSourceRadius(Arcade5?19.f:34.f);
   if(Arcade5){
    Pool->SetSourceLength(164.f);
    Pool->SetAttenuationRadius(1470.f);
    Pool->SetVolumetricScatteringIntensity(.19f);
    // H534 F302 already reached the road highlight target, but vertical
    // streaks ran long. Spread the same spill across a shorter, wider
    // source at the awning lip. Keep the live flicker and collapse circuit.
    if(WetStreet6){
     Pool->SetRelativeLocation(At(Cafe?115.:40.,-278,312));
     Pool->SetSourceRadius(25.f);
     Pool->SetSourceLength(139.f);
     // Shield the long reflection of these four shop lights on the
     // carriageway. Keep their diffuse spill, fog and voltage unchanged.
     Pool->SetSpecularScale(.71f);
    }
   }
  }
  B("Ink",-283,-199,High,39,Wide+19,Wide*4+53,true);
  B(Hot?"Gold":"Cyan",-283,-214-Wide*.5,High,17,7,Wide*4);
  for(int a:{-1,1}){
   B("Trim",-283,-90,High+a*Wide*1.8,32,257,22);
   FRotator Face=FRotationMatrix::MakeFromXZ(Y.RotateVector(FVector(0,a,0)),Y.RotateVector(FVector(a,0,0))).Rotator();
   auto* Blade=Put("Plane","Blade"+Tenant9,At(-283+a*21,-199,High),{Wide,Wide*4,1},Face);
   // Both directions use the same instanced mesh batch and one electrical circuit.
   if(a==1)Circuit(Blade,At(-283,-199,High),At(-283,-219-Wide*.5,High-Wide*2.),
                    Y.Vector(),Pool,true);
  }
  for(int j=0;j<4;j++){
   B("Rust",-283,-199,High+Wide*(j-1.5),38,Wide+14,4);
   B("Trim",-283,-105,High+Wide*(j-1.5),18,183,6);
  }
  for(int side:{-1,1})Wire(At(-283,-196+side*Wide*.55,High-Wide*2.1),At(-283,-196+side*Wide*.55,High+Wide*2.1),9,"Trim");
  B("Ink",0,-154,542,644,49,131,true);
  const FString Header="Shop"+Tenant9;
  auto* Fascia=Put("Plane",Header,At(0,-181,542),{513,125,1},FaceFront);
  Circuit(Fascia,At(0,-181,542),At(266,-192,498),Y.RotateVector({0,-1,0}),Pool);
  for(int End:{-1,1}){
   B("Trim",End*270,-180,540,11,14,128);
   for(int j=0;j<3;j++)B("Brass",End*269,-189,494+j*46,5,6,5);
  }
  for(int level=0;level<3;level++){
   B("Trim",368,-115,606+203*level,107,81,155);
   B("Ink",367,-162,606+203*level,95,14,143);
   if(level==0)Put("Plane","Fret03",At(367,-171,606),{92,126,1},FaceFront);
   else for(int k=-5;k<=5;k++)B("Slate",367,-173,606+203*level+k*11,92,9,3);
  }
  if(!Detailed){Section=INDEX_NONE;return;}
  // Upper tenant leases the right-hand return. Avoid both projecting furnished bays.
  const double BoardZ=1570.+(Section%3)*185.;
  B("Trim",221,-124,BoardZ,156,35,635,true);
  for(int e:{-1,1})B("Frame32",221,-59,BoardZ+266*e,126,116,18);
  const FString Panel="Blade"+Brands9::Tenant((N+3)%8);
  auto* Board=Put("Plane",Panel,At(221,-144,BoardZ),{150,600,1},FaceFront);
  Circuit(Board,At(221,-144,BoardZ),At(151,-149,BoardZ-299),Y.RotateVector({0,-1,0}),Pool);
  // Separate power drops, inspection ladders and suspended service platforms.
  for(int Line=0;Line<2;Line++){
   auto ServiceWire=[&](double T){
    return At(-338+705*T,-195-5*Line-42*sin(PI*T),
              763+(139+17*Line)*T-(87+62*Line)*sin(PI*T));
   };
   for(int k=0;k<9;k++)Wire(ServiceWire(k/9.),ServiceWire((k+1.)/9.),Line?1.8:3.8,"Ink");
  }
  if(Shop==2||Shop==5){
   const double Top=H+163;
   for(int Side:{-1,1}){
    const double Rail=378+Side*27;
    B("Trim",Rail,-205,(Top+482)*.5,5,6,Top-482);
    for(int j=0;j<=Floors;j++)B("Rust",Rail,-108,508+j*370,6,201,8);
    Wire(At(Rail,-205,Top),At(Rail,14,Top),5,"Trim");
    Wire(At(Rail,14,Top),At(Rail,14,H+60),5,"Trim");
   }
   for(double Z=505;Z<Top;Z+=32)B("Trim",378,-205,Z,55,5,5);
   for(int j=1;j<Floors;j+=3){
    const double Z=567+370*j;
    B("Slate",372,-135,Z,181,270,22);
    for(int k=-2;k<=2;k++)B("Ink",372+43*k,-267,Z+55,5,5,101);
    for(int k=0;k<=1;k++)B(k?"Rust":"Trim",372,-267,Z+58+k*47,179,6,5);
    for(int Side:{-1,1})Wire(At(372+Side*69,-236,Z-10),At(372+Side*69,-10,Z-142),11,"Trim");
   }
  }
  // Narrow second-hand vending bays have raised frames, service flaps and an inset
  // illuminated panel mapped straight from the supplied street reference.
  const bool Avenue=FMath::Abs(O.Y)<1000;
  const double Walk=Avenue?10.:0.;
  const bool Occupied=O.Equals({-2300,-880,0})||O.Equals({1340,-880,0})||
                      O.Equals({-3260,3260,0})||O.Equals({4220,-880,0});
  if(!Occupied){
   const int Style=(Section+Variant)%3;
   const FString Coat=Style==0?"Blue":Style==1?"EnamelRed":"EnamelIvory";
   const double X=-188, Z=Walk+100;
   Appliance="Drink33";
   B(Coat,X,-133,Z,106,82,188,true);
   for(int End:{-1,1}){
    B("Ink",X+End*38,-143,Walk+5,21,46,10);
    B("Trim",X+End*50,-176,Z,5,6,181);
    B("Rust",X+End*51,-137,Z+90,6,85,6);
   }
   B("Ink",X,-176,Z,96,5,179);
   Put("Plane",Style==0?"VendFront03A":Style==1?"VendFront03B":"VendFront03C",At(X,-179,Z+3),{88,167,1},FaceFront);
   B(Coat,X,-148,Z+94,111,112,7);
   B("Warm",X,-195,Z+89,83,5,2);
   B("Ink",X-13,-181,Z-58,43,6,13);
   B("Trim",X-13,-185,Z-52,47,6,3);
   B("Gold",X+33,-180,Z+7,6,3,3);
   Wire(At(X+42,-124,Z+94),At(X+42,-124,Z+135),3,"Ink");
   Wire(At(X+42,-124,Z+135),At(X+44,-32,Z+161),3,"Ink");
   Appliance=NAME_None;
  }
  if((Shop==1||Shop==4)&&MeshFor("Substation03")){
   B("Pier",278,-143,14,169,104,8,true);
   Put("Substation03","Kit",At(278,-147,110),{70,148,184},FRotator(0,Yaw-90,0),true)->ComponentTags.AddUnique(TEXT("Furniture"));
   for(int k=0;k<3;k++){
    Wire(At(243+21*k,-135,202),At(243+21*k,-135,300+12*k),9,k?"Trim":"Rust");
    Wire(At(243+21*k,-135,300+12*k),At(414,-135,300+12*k),9,k?"Trim":"Rust");
    B("Ink",243+21*k,-135,212,14,14,13);
   }
  }else if(Variant%3==0){
   Put("Vend09","Kit",At(265,-180,118),{86,125,209},FRotator(0,Yaw-90,0),true)->ComponentTags.AddUnique(TEXT("Furniture"));
  }else{
   Appliance="Utility33";
   B("Blue",319,-162,76,171,115,118,true); B("Ink",319,-162,139,179,122,12);
   for(int j=0;j<4;j++)B("Trim",260+j*38,-221,73,6,7,100);
   Put("Plane","Patina03",At(319,-226,75),{148,59,1},FaceFront);
   Put("Plane","Caution03",At(272,-227,98),{43,24,1},FaceFront);
   Appliance=NAME_None;
  }
  Section=INDEX_NONE;
 };
 for(int s:{-1,1})for(int side:{-1,1})for(int i=0;i<5;i++){
  double X=side*(1340+960*i);
  if(i!=2){
   Front({X,880.*s,0},s==1?0:180,R(0,43),true);
   if(i>=1)Front({880.*s,X+(i==1?side*220.:0.),0},s==1?-90:90,R(1,44),false);
  }
  if(i==2||i==3)Front({X,s*3260.,0},s==1?0:180,R(1,44),true);
  Section=INDEX_NONE;
 }


 // Elevated transit spans, utility bridges and bundled conductors.
 for(int s:{-1,1}){
  for(int j=0;j<3;j++){
   double X=s*(1100.+j*1680),Z=930+j*430;
   Group(EBlockType::Span,{X,0,Z},FRotator::ZeroRotator,335);
   Box("Panel32",{X,0,Z},{399,1740,105},true);
   Box("Ink",{X,0,Z-58},{422,2250,38});
   Box("Glass",{X,0,Z+162},{346,1740,248},true);
   if(j==0&&s<0){
    Box("Ink",{X,0,Z-199},{31,457,115});
    for(int e:{-1,1}){
     Box("Trim",{X,189.*e,Z-138},{12,14,62});
     Put("Plane",e<0?"Route361":"Route360",{X+17*e,0,Z-199},{436,109,1},
         FRotationMatrix::MakeFromXZ({0,double(e),0},{double(e),0,0}).Rotator());
    }
   }
   for(int a:{-1,1}){
    Box("Cast32",{X,0,Z+172*a+95},{443,2350,43},true);
    const auto WalkFace=FRotationMatrix::MakeFromXZ({0,double(a),0},{double(a),0,0}).Rotator();
    for(int k=-8;k<=8;k++){
     Put("Plane","Lite32",{X+176*a,k*100.,Z+154},{96,142,1},WalkFace);
     Box("Frame32",{X+184*a,k*100.+49,Z+154},{14,7,161});
     Box("Frame32",{X+184*a,k*100.,Z+188},{9,95,6});
    }
    // The steel lattice sits in front of the enclosed walkway, with bolted nodes
    // and an inspection conduit below. It disappears with its owning span.
    for(int k=0;k<10;k++){
     FVector A(X+198*a,-860.+k*172,Z+(k%2?229.:75.));
     FVector B(X+198*a,A.Y+172,Z+(k%2?75.:229.));
     Put("Cube","Trim",(A+B)*.5,{15,16,(A-B).Size()},
         FRotationMatrix::MakeFromZX(B-A,FVector::ForwardVector).Rotator());
     Box("Slate",A+FVector(9*a,0,0),{7,57,42});
     for(int Bolt:{-1,1})Box("Brass",A+FVector(14*a,19*Bolt,0),{5,7,7});
    }
    for(int Edge:{-1,1}){
     Box("Trim",{X+201*a,0,Z+152+Edge*87},{20,1790,19});
     Box("Rust",{X+205*a,Edge*785.,Z+151},{21,37,185});
     Box("Ink",{X+213*a,Edge*746.,Z-6},{23,198,54});
     for(int n=-2;n<=2;n++)Put("Cube","Paint",{X+226*a,Edge*746.+n*33,Z-6},{4,15,51},
                               FRotator(0,0,28*Edge));
    }
    Box("Gold",{X+a*201,0,Z-15},{3,1277,4});
   }
   for(int k=0;k<6;k++)Wire({X-165+61*k,-989,Z-102},{X-165+61*k,989,Z-102},24,k%3?"Trim":"Rust");
   for(int e:{-1,1}){
    Box("Panel32",{X+e*193,0,Z-111},{28,1731,39});
    for(int k=-3;k<=3;k++){
     Box("Frame32",{X+e*193,k*228.,Z-112},{34,19,48});
     Box("Brass",{X+e*193,k*228.,Z-139},{9,9,6});
    }
   }
   for(int k=-3;k<=3;k++){
    Box("Slate",{X,k*248.,Z-121},{398,27,15});
    for(int End:{-1,1})Box("Ink",{X+End*193,k*248.,Z-101},{14,29,52});
    if(k!=0&&k%2==0)Box(j==1?"Warm":"Window",{X,k*248.,Z-130},{135,17,4});
   }
  }
  for(int i=0;i<10;i++){
   double X=i*1060.-4700;
   if(abs(X)<800)continue;
   Group(EBlockType::Street,{X,s*581.,0},FRotator::ZeroRotator,630);
   // Leave the first crossing and the walkway beside the loading bay clear.
   if(s==1&&i==2){
    StreetAsset("Kei03",{-2518,416,0},173.);
    StreetAsset("Salvage03",{-2864,688,10},-107.);
   }
   const FRotator ToStreet(0,-90*s,0);
   auto Furniture=[&](FString Name,FVector Position,FVector Size){
    Put(Name,"Kit",Position,Size,ToStreet,true)->ComponentTags.AddUnique(TEXT("Furniture"));
   };
   if(i%2){
    Furniture("Pole03",{X,s*595.,265},{96,142,510});
    Appliance=TEXT("PoleDressing35");
    Wire({X,s*618.,492},{X,s*581.,630},12,"Trim");
    const FRotator Along=FRotationMatrix::MakeFromXZ({double(s),0,0},{0,double(-s),0}).Rotator();
    Wire({X,s*606.,369},{X+108,s*606.,369},4,"Rust");
    Suspend({X+79,s*606.,369},FCityLife37::ELoad::Board);
    Box("Trim",{X+79,s*606.,303},{51,7,127});
    Put("Sheet9",Brands9::Flag({X,s*601.,303}),{X+79,s*601.,303},{45,122,1},Along);
    Pendulum=INDEX_NONE;
    // A separate pasted notice only hangs from its two top staples.
    Wire({X-13,s*587.,203},{X+39,s*587.,203},2,"Trim");
    Suspend({X+24,s*587.,203},FCityLife37::ELoad::Cloth);
    Put("Plane","Caution03",{X+24,s*587.,181},{27,44,1},Along);
    Pendulum=INDEX_NONE;
    Appliance=NAME_None;
    Furniture("Hydrant03",{X-132,s*603.,57},{42,60,94});
   }else{
    Box("Trim",{X,s*581.,359},{14,14,526},true);
    Wire({X,s*581.,12},{X,s*581.,630},14,"Trim");
    Box("Ink",{X,s*581.,83},{21,21,153},true);
    Wire({X,s*581.,9},{X,s*581.,157},29,"Ink");
   }
   if(i==1||i==7||i==8||(i==2&&s==-1)){
    Furniture("Bin33",{X-232,s*694.,62.5},{59,65,105});
    for(int k=0;k<3;++k)Sack({X-170.+48.*k,s*(683.+(k%2)*38.),10.},(i+k)%3,39.*k+i*58);
   }
   // The standing signs have a dark back rail, an outboard hood, two faces
   // on a single circuit, a slack return cable and a light under the cap.
   if(i==3||i==6||i==8){
    const double Post=X+(i==3?-322:263);
    const double Edge=s*651.;
    Box("Slate",{Post,Edge,23},{59,91,25},true);
    Box("Rust",{Post,Edge+38*s,184},{18,14,347},true);
    Box("Ink",{Post,Edge-17*s,194},{24,84,296},true);
    Box("Trim",{Post,Edge-16*s,353},{59,106,15});
    Box(i==6?"Gold":"Cyan",{Post,Edge-16*s,344},{46,79,4});
    for(int Face:{-1,1}){
     const FRotator Rota=FRotationMatrix::MakeFromXZ({0,double(Face),0},{double(Face),0,0}).Rotator();
     const int V=i==3?(s>0?0:1):(i+(s>0?2:0))%8;
     auto* FrontPanel=Put("Plane","Blade"+Brands9::Tenant(V),{Post+Face*13,Edge-17*s,194},{70,274,1},Rota);
     if(Face==1)Circuit(FrontPanel,{Post,Edge,194},{Post-16,Edge-55*s,311},{1,0,0},nullptr,true);
     for(double Z:{61.,173.,328.})Box("Rust",{Post+Face*15,Edge+23*s,Z},{8,16,9});
     Wire({Post+Face*10,Edge-58*s,48},{Post+Face*10,Edge-58*s,340},5,"Trim");
    }
    for(int k=0;k<6;k++){
     auto Lead=[&](double T){return FVector(Post+16*sin(PI*T),Edge+s*(40+35*sin(PI*T)),302-168*T);};
     Wire(Lead(k/6.),Lead((k+1.)/6.),3,"Ink");
    }
   }
   Wire({X,s*581.,550},{X,s*424.,622},12,"Trim");
   Box("Ink",{X,s*392.,622},{42,123,24});
   Box(i%2?"Warm":"Cyan",{X,s*393.,607},{34,95,10});
   auto* Lamp=Light({X,s*393.,554},i%2?FLinearColor(1,.58f,.32f):FLinearColor(.32f,.80f,1),239,901,abs(X+2800)<380);
   Lamp->SetSourceRadius(27.f);
   // The two lamps flanking each terminal blew out the shutter behind Nova.
   if(WetStreet6&&FMath::Abs(X)>4550.)Lamp->SetIntensity(101.f);
   // Terminate conductors at the final post and cross the junction at full height.
   for(int k=0;k<5&&i<9;k++){
    double Z=473+22*k;
    for(int j=0;j<9;j++){
     auto C=[&](int h){return FVector(X+h*(i==3?3180.:1060.)/9,s*581.+k*5,Z-(51+6*k)*sin(PI*h/9));};
     Wire(C(j),C(j+1),2.4f,"Ink");
    }
   }
   if(i%2==0&&!(i==2&&s==1))Furniture("Barrier03",{X,s*531.,56},{58,193,111});
   for(int k=0;k<12;k++){
    Put("Chip1",k%4?"Pier":"White",{X+R(-440,440),s*double(R(374,530)),2.},{double(R(4,23)),double(R(3,16)),double(R(2,7))},FRotator(0,R(0,359),0));
   }
  }
  Section=INDEX_NONE;
  // Perimeter and distant silhouettes.
  Box("Wall",{s*5410.,0,400},{160,11500,800},true);
  Box("Trim",{0,s*5340.,420},{11100,128,840},true);
  // Recessed station shutters frame the district boundary on both axes.
  for(int q=0;q<2;q++){
   Group(EBlockType::Gate,q?FVector(0,s*5090.,0):FVector(s*5090.,0,0),FRotator(0,q?0:90,0),798);
   auto Station=[&](FString M,double along,double side,double z,double a,double b,double h,bool Hit=false){
    if(q)Box(M,{side,s*along,z},{b,a,h},Hit);else Box(M,{s*along,side,z},{a,b,h},Hit);
   };
   Station("Pier",5140,0,609,264,1778,132,true);
   Station("Ink",5200,0,258,82,1680,516,true);
   for(int k=-2;k<=2;k++){
    Station("Trim",5085,385*k,269,170,69,550,true);
    Station("Paint",4996,k*385,155,6,70,49);
    Station("Ruby",4994,k*385,475,7,48,10);
    Station("Window",5031,k*333,614,9,309,WetStreet6?15:34);
   }
   for(int k=1;k<24;k++)Station("Trim",5141,0,21*k,28,1531,6);
   for(int k=-4;k<=4;k++){
    Station("Trim",5090,k*181,805,50,37,315);
    Station(k%2?"Blue":"Glass",5104,k*181+90,748,17,130,105);
    Station("Ink",5090,0,684+k*7,24,1681,4);
   }
   Station("Gold",4997,0,542,14,1775,WetStreet6?4:9);
   const FVector Facing=q?FVector(0,-s,0):FVector(-s,0,0);
   const FVector GateSign=q?FVector(0,4982*s,729):FVector(4982*s,0,729);
   Station("Ink",5001,0,729,31,815,214);
   auto* Route5=Put("Plane","Route36"+FString::FromInt(2*q+(s>0?1:0)),GateSign,{794,198,1},
       FRotationMatrix::MakeFromXZ(FVector::UpVector^Facing,Facing).Rotator());
   // Dim the outer terminal faces and their own amber lamps. Leave the
   // direction signs over the active street and all shop faults alone.
   if(SceneOptics5){
    if(auto* Screen5=Route5->CreateDynamicMaterialInstance(0))
     Screen5->SetScalarParameterValue(TEXT("Voltage"),WetStreet6?.39f:.66f);
   }
   auto* GateGlow5=Light(q?FVector(0,s*4730.,350):FVector(s*4730.,0,350),Amber,SceneOptics5?109.f:175.f,910);
   if(SceneOptics5)GateGlow5->SetVolumetricScatteringIntensity(.27f);
   if(WetStreet6)GateGlow5->SetIntensity(49.f);
  }
  Section=INDEX_NONE;
  for(int i=-9;i<=9;i++){
   double H=R(4200,12100),X=R(6040,11300)*s,Y=i*1390.;
   for(int k:{0,1}){
    FVector P(k?Y:X,k?X:Y,H*.5);
    const double Breadth=1120.+(i+10+k)%3*77.;
    Box("Skyline32",P,{Breadth,1250,H});
    // Service crowns, lift housings and staggered ribs break the silhouette.
    const FVector Roof=P+FVector(0,0,H*.5);
    const double Crown=295.+(i+11+k)%4*135.;
    Box("Panel32",Roof+FVector(0,0,Crown*.5),{Breadth*.74,905,Crown});
    for(int q:{-1,1}){
     Box("Trim",P+FVector(q*(Breadth*.5-58),0,0),{45,1271,H});
     Box("Trim",P+FVector(0,564*q,0),{Breadth+17,34,H});
    }
    if((i+10+k)%3){
     Box("Trim",Roof+FVector(-338,70,Crown+236),{24,25,490});
     Box("Ruby",Roof+FVector(-338,70,Crown+486),{21,21,28});
    }
   }
  }
 }
 for(int i=-4;i<=4;i++){
  const double X=FCityLife37::FLine::Along(i);
  Group(EBlockType::Cable,{X,0,1040},FRotator::ZeroRotator,1);
  auto& Line=Life37->Lines.AddDefaulted_GetRef();
  Line.Section=Section;Line.Row=i;
  for(int k=0;k<6;k++){
   auto C=[&](int j){return FVector(X+23*k+j*17.,j*170.,1290.+85*i+21*k-(190+16*k)*cos(j*PI/12));};
   for(int j=-6;j<6;j++)Wire(C(j),C(j+1),k==3?7:3,"Ink");
  }
 }
 Section=INDEX_NONE;
 // Dashed loading stripes, storm covers and shoulder clutter.
 for(int i=0;i<34;i++){
  double X=-4860.+290*i;
  for(int side:{-1,1}){
   if(abs(X)<800)continue;
   for(int k=0;k<5;k++)Put("Cube","Paint",{X+k*47,side*419.,1.2},{16,87,.9},FRotator(0,32*side,0));
   if(i%4==1){
    Put("Cylinder","Trim",{X,side*316.,.45},{104,104,1});
    Put("Cylinder","Ink",{X,side*316.,1.3},{92,92,1});
    for(int n=-4;n<=4;n++)Box("Trim",{X+8*n,side*316.,2},{4,61,1});
   }
   if(i%5==0){
    for(int n=0;n<4;++n){
     const FVector SackBase(X+50.*n,side*(665.+(n%2)*28.),10.);
     Sack(SackBase,(i+n)%3,n*74.+side*22.);
     if(i==5&&side==-1&&n==0)BagSample=SackBase+FVector(0,0,30);
    }
   }
  }
 }
#include "Brands9.inl"
#include "Alley10.inl"
 for(auto& It:Batches) It.Value->RegisterComponent();
 if(Test||Capture||Demo)InspectStreet();
 BuildAtmosphere();
}


