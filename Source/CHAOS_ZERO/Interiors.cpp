#include "Zero.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace Room33
{
 constexpr int LoungeFloor=1,StudyFloor=3;
 constexpr double Deck(int Floor){return 510.+Floor*370.+57.;}
 const FName Proxy(TEXT("RoomProxy33"));
 const FName Visual(TEXT("FixtureVisual33"));

 struct FDetail
 {
  FString Finish;
  FTransform Transform;
  bool Round;
  bool Printed=false;
  bool Padded=false;
 };
 struct FItem
 {
  FName Tag;
  FString Surface;
  FVector Center,Size;
  float Kg;
  TArray<FDetail> Parts;

  void Box(FString Finish,FVector P,FVector Extent,FRotator R=FRotator::ZeroRotator,bool Round=false)
  {
   // Engine unit cubes and cylinders measure one metre at unit scale.
   Parts.Add({Finish,FTransform(R,P,Extent*.01),Round});
  }
  void Bar(FString Finish,FVector A,FVector B,double Width)
  {
   Box(Finish,(A+B)*.5,{Width,Width,(B-A).Size()},FRotationMatrix::MakeFromZ(B-A).Rotator());
  }
  void Pad(FString Finish,FVector P,FVector Extent,FRotator R=FRotator::ZeroRotator)
  {
   Parts.Add({Finish,FTransform(R,P,Extent*.01),false,false,true});
  }
  void Screen(FVector P,double Width)
  {
   const auto PrintedFace=FRotator(0,0,-90).Quaternion()*FQuat(FVector::UpVector,PI);
   Parts.Add({"Terminal36",FTransform(PrintedFace,P,{Width*.01,Width*.005,1.}),false,true});
  }
 };

 // Coordinates for both standing and detached pieces come from this same
 // layout. Positive Y points into the tower, and the sill is the local floor.
 static TArray<FItem> Layout(int Section,int Floor)
 {
  TArray<FItem> Items;
  Items.Reserve(8);
  const double Hand=Section%2?1.:-1.;
  const int Style=(Section+Section/4)%4;
  const bool Lounge=Floor==LoungeFloor;
  const bool HomeOffice=Lounge||Style==0||Style==3;
  const bool Bedroom=!Lounge&&Style==3;
  const FString Accent=Style==0?"EnamelRed":Style==1?"Blue":Style==2?"Canvas03":"EnamelIvory";
  const FString Paint=Bedroom?"Stripe":HomeOffice?"EnamelIvory":"Panel32";
  const FString Light=HomeOffice?"Warm":"Window";
  const FString Metal="Frame32";
  const FString Paper="White";
  auto Add=[&](FName Tag,FString Material,FVector Center,FVector Size,float Kg)->FItem&{
   return Items.Add_GetRef(FItem{Tag,Material,Center,Size,Kg,{}});
  };
  auto& Shell=Add(NAME_None,Metal,{0,0,0},{268,126,215},0);
  Shell.Box(Metal,{0,-69,-5},{273,130,12});
  Shell.Box(Metal,{0,-69,215},{273,130,13});
  Shell.Box(Bedroom?"EnamelIvory":Paint,{0,-10,105},{267,9,211});
  for(double E:{-1.,1.}){
   Shell.Box(Paint,{E*132,-68,105},{7,120,212});
   Shell.Box(Metal,{E*130,-131,104},{9,10,213});
   Shell.Box(Metal,{E*126,-69,179},{6,126,5});
   Shell.Bar(Metal,{E*124,-121,-10},{E*124,-8,-56},5);
  }
  Shell.Box(Metal,{0,-130,178},{262,7,7});
  Shell.Box(Metal,{(Lounge?43.:66.)*Hand,-129,105},{5,8,210});
  Shell.Box(Metal,{0,-71,204},{132,24,8});
  Shell.Box(Light,{0,-73,199},{124,18,3});
  // Wall returns are visible from the pavement. Recess a blind box above
  // the glass, finish the skirting and give each flat a different sill.
  Shell.Box(Paint,{0,-125,202},{254,18,11});
  Shell.Box(Metal,{0,-138,0},{280,18,8});
  Shell.Box(Paint,{0,-139,5},{268,18,3});
  for(double E:{-1.,1.}){
   Shell.Box(Metal,{126*E,-70,6},{4,116,12});
   Shell.Box(Metal,{126*E,-70,189},{4,116,8});
   Shell.Box(Accent,{127*E,-69,86},{4,107,3});
  }
  for(int i=0;i<3;i++)Shell.Box(Paint,{0,-32.-i*38,205},{250,4,5});
  const bool Transit=!HomeOffice||(Lounge&&Style%2);
  // A pivot mirror over the vanity, a pin board, or a wall-mounted display.
  Shell.Box(Metal,{-34*Hand,-18,127},{103,7,64});
  Shell.Box(Bedroom?"Glass":Transit?Metal:Accent,{-34*Hand,-22,127},{96,2,57});
  if(Transit)Shell.Screen({-34*Hand,-23.4,127},95);
  if(Lounge){
   if(!Transit){
    // A landscape silk print with an offset sun above the sofa.
    Shell.Box("EnamelIvory",{-34*Hand,-24,127},{85,1,49});
    Shell.Box("EnamelRed",{-53*Hand,-25,134},{21,21,1},FRotator(0,0,90),true);
    for(int k=0;k<3;k++){
     Shell.Box(Accent,{-27*Hand,-26,116.+5*k},{55.-9*k,1.5,3});
     Shell.Box(Metal,{-49*Hand,-26,111.+2*k},{45.-8*k,1.5,1});
    }
   }
   Shell.Box("Twill",{0,-65,1.1},{244,100,1.4});
   for(double E:{-1.,1.})Shell.Box(Accent,{E*117,-65,1.9},{2,98,1});
   // A settee, a low record cabinet, a brass floor light and
   // a loose carry case. Keep their four collision hulls disjoint so the
   // initial break never ejects an object via penetration correction.
   const FString Cloth=Style%2?"Twill":"Canvas03";
   const FString Piping="Fabric";
   auto& Sofa=Add(TEXT("OfficeChair33"),"Fabric",{-42*Hand,-62,44},{166,84,88},56.f);
   // Tie the feet into a full-width apron. Keep the upholstered sides
   // inside the single 166 x 84 x 88 cm proxy, including the rolled tops.
   Sofa.Box(Metal,{0,0,-30},{156,71,7});
   Sofa.Box(Cloth,{0,0,-21},{162,77,20});
   Sofa.Box(Cloth,{0,33,3},{144,11,65});
   // One recessed welt and one continuous front roll. A seat join now
   // stops on the upholstery instead of splitting the front frame.
   const FRotator Across(90,0,0);
   Sofa.Box(Piping,{0,-38.3,-15},{2.6,2.6,135},Across,true);
   Sofa.Box(Cloth,{0,-33,-4.5},{17,16.5,135},Across,true);
   for(double E:{-1.,1.}){
    for(double S:{-1.,1.})Sofa.Box(Metal,{E*70,S*28,-36},{9,9,16});
    Sofa.Box(Cloth,{E*73.,0,-5},{19,80,49});
    Sofa.Box(Cloth,{E*73.,0,18},{20,82,17});
    // The padded rail nests 7 cm inside the arm. Leave the front cap
    // visible, with the same continuous fabric as the apron and seat.
    Sofa.Box(Cloth,{E*73.,0,25},{19.7,11,81},FRotator(0,0,90),true);
   }
   const int Seats=Style%2?2:3;
   const double Pitch=132./Seats;
   for(int k=0;k<Seats;++k){
    const double X=(k+.5)*Pitch-66.;
    const double Lean=7.+((k+Style)%3)*1.75;
    const double Settle=(k+Section)%3*.43;
    // Keep the shallow convex crowns buried in the continuous cores.
    // Stagger the top rolls slightly to avoid a ruled line across the back.
    Sofa.Box(Cloth,{X,-7,-4.5},{Pitch-.55,54,16});
    Sofa.Pad(Cloth,{X,-10,1.4-Settle},{Pitch+.1,59,6.8});
    Sofa.Box(Cloth,{X,21,18},{Pitch-.75,17,39},FRotator(0,0,Lean));
    Sofa.Pad(Cloth,{X,14,21-Settle},{Pitch-.5,8,37},FRotator(0,0,Lean));
    Sofa.Box(Cloth,{X,24,36-Settle},{15,17,Pitch-.6},Across,true);
   }
   // Press a loose cushion into the inside corner with a recessed welt.
   const FString Case41=Style%2?"Canvas03":"Twill";
   const FVector Corner41(45.*Hand,1.,16.);
   const FRotator Angle41(-13.*Hand,9.,12.);
   Sofa.Box(Case41,Corner41,{31.,10.,25.},Angle41);
   Sofa.Box(Case41,Corner41+Angle41.RotateVector({0.,-4.,0.}),{29.,4.,23.},Angle41);
   Sofa.Box(Piping,Corner41+Angle41.RotateVector({0.,-5.,11.}),{29.,.8,.7},Angle41);
   Sofa.Box(Piping,Corner41+Angle41.RotateVector({0.,-5.,-10.}),{29.,.9,.8},Angle41);

   auto& Radio=Add(TEXT("OfficeShelf33"),"Panel32",{87*Hand,-45,43},{74,52,86},28.f);
   Radio.Box(Metal,{0,1,-37},{65,45,12});
   Radio.Box(Accent,{0,0,2},{73,51,65});
   Radio.Box(Metal,{0,-25,2},{66,2,56});
   for(double E:{-1.,1.}){
    Radio.Box("Fabric",{E*16,-26,-6},{27,2,34});
    for(int k=-2;k<=2;++k)Radio.Box(Paint,{E*16+k*5,-27,-6},{1,1,32});
    Radio.Box("Brass",{E*24,-27,20},{8,8,4},FRotator(0,0,90),true);
   }
   Radio.Box(Light,{0,-27,20},{32,1,6});
   Radio.Box(Paint,{0,0,37},{74,52,6});
   Radio.Box(Metal,{-9,0,41},{33,33,2},FRotator::ZeroRotator,true);
   Radio.Box(Accent,{-9,0,42.5},{10,10,1},FRotator::ZeroRotator,true);
   Radio.Bar("Brass",{21,15,42},{6,-7,42},2);

   auto& FloorLight=Add(TEXT("TaskLamp33"),Metal,{95*Hand,-101,84},{39,39,168},7.f);
   FloorLight.Box(Metal,{0,0,-81},{35,35,6},FRotator::ZeroRotator,true);
   FloorLight.Box("Brass",{0,0,-10},{4,4,140},FRotator::ZeroRotator,true);
   FloorLight.Box(Paint,{0,0,64},{39,39,37},FRotator::ZeroRotator,true);
   for(double E:{-1.,1.})FloorLight.Box("Brass",{0,0,64+E*18},{39,39,3},FRotator::ZeroRotator,true);
   FloorLight.Box(Light,{0,0,43},{35,35,3},FRotator::ZeroRotator,true);

   auto& Case=Add(TEXT("OfficeChair33"),"Fabric",{11*Hand,-116,13},{45,20,26},4.f);
   Case.Box("Fabric",{0,0,-2},{45,19,22});
   for(double E:{-1.,1.}){
    Case.Box(Accent,{E*13,0,-2},{4,20,23});
    Case.Box(Metal,{E*13,-11,0},{6,3,6});
   }
   Case.Box(Metal,{0,0,11},{17,4,4});
   return Items;
  }
  if(Bedroom){
   for(double E:{-1.,1.}){
    Shell.Box(Paint,{-34*Hand+E*53,-21,127},{6,9,78});
    Shell.Box(Paint,{-34*Hand,-21,127+36*E},{112,9,7});
    for(int j=-2;j<=2;j++)Shell.Box(Light,{-34*Hand+E*53,-27,127.+j*14},{3,3,4});
   }
   Shell.Box(Paint,{-34*Hand,-26,87},{114,26,5});
   for(int j=0;j<3;j++){
    Shell.Box(Accent,{(-48.+17*j)*Hand,-27,96},{10,10,13});
    Shell.Box(Metal,{(-48.+17*j)*Hand,-27,104},{5,5,4});
   }
  }else if(HomeOffice){
   for(int k=0;k<4;k++)
    Shell.Box(Paper,{(-67.+21*k)*Hand,-23.5,132.+(k%2)*7},{17,1,23},FRotator(k*5-7,0,0));
  }else{
   Shell.Bar(Metal,{1*Hand,-20,94},{1*Hand,-20,77},2);
   Shell.Box(Light,{10*Hand,-24,99},{2,2,1});
  }
  for(int k=0;k<Style+2;k++)
   Shell.Box(Paint,{0,-132,202.-k*8},{251,9,4},FRotator(0,0,-19));

  auto& Desk=Add(TEXT("OfficeDesk33"),Metal,{-37*Hand,-50,38},{155,57,76},37.f);
  Desk.Box(Paint,{0,0,35},{155,57,6});
  Desk.Box(Metal,{0,0,31},{148,52,3});
  Desk.Box(Metal,{0,21,16},{137,4,31});
  if(Bedroom){
   Desk.Box(Paint,{-55*Hand,1,-2},{35,49,66});
   Desk.Box(Metal,{-55*Hand,1,-36},{32,44,4});
   for(int k=0;k<2;k++){
    Desk.Box("EnamelIvory",{-55*Hand,-25,-17.+32*k},{32,4,30});
    Desk.Box(Metal,{-55*Hand,-28,-9.+32*k},{9,3,3});
   }
   Desk.Box("EnamelIvory",{-3*Hand,-24,24},{63,6,12});
   Desk.Box(Metal,{-3*Hand,-28,24},{22,3,3});
  }else{
   for(double E:{-1.,1.}){
    Desk.Box(Metal,{-69*Hand,E*21,-3},{6,5,68});
    Desk.Box(Metal,{-69*Hand,E*21,-36},{9,10,4});
   }
   Desk.Box(Metal,{-69*Hand,0,-30},{6,48,4});
  }
  Desk.Box(Paint,{51*Hand,1,-2},{43,50,66});
  Desk.Box(Metal,{51*Hand,1,-36},{39,45,4});
  for(int i=0;i<3;i++){
   Desk.Box(Accent,{51*Hand,-25,-22.+i*21},{39,4,19});
   Desk.Box(Metal,{51*Hand,-28,-17.+i*21},{15,2,3});
  }
  if(!Bedroom){
   Desk.Box(Metal,{-7*Hand,-15,38},{44,17,2});
   for(int k=0;k<4;k++)Desk.Box(Paint,{-7*Hand,-20.+k*3,39.2},{k==0?21.:40.,2,.5});
   // A ceramic mug with a recessed dark top and a handle beside the keyboard.
   Desk.Box(Accent,{-29*Hand,5,43},{10,10,10},FRotator::ZeroRotator,true);
   Desk.Box(Metal,{-29*Hand,5,48.1},{8,8,.4},FRotator::ZeroRotator,true);
   Desk.Box(Accent,{-37*Hand,5,43},{2,2,7});
   for(double E:{-1.,1.})Desk.Box(Accent,{-35*Hand,5,43+E*3},{5,2,2});
  }

  const double SeatH=Bedroom?48.:104.;
  auto& Chair=Add(TEXT("OfficeChair33"),"Fabric",{-54*Hand,-103,SeatH*.5},{56,49,SeatH},Bedroom?8.f:13.f);
  if(Bedroom){
   // Upholstered stool, piped cushion and the folded end of a cloth throw.
   for(double E:{-1.,1.})for(double J:{-1.,1.})
    Chair.Bar(Paint,{E*20,J*16,6},{E*23,J*19,-23},6);
   Chair.Box(Paint,{0,0,6},{53,43,10});
   Chair.Box(Accent,{0,0,16},{54,45,12});
   Chair.Box("EnamelIvory",{0,0,12},{55,46,2});
   Chair.Box("Canvas03",{-9,0,23},{20,47,2});
   Chair.Box("Canvas03",{-9,-23,6},{20,2,33});
   for(int k=-2;k<=2;k++)Chair.Box(Accent,{-9.+4*k,-23,-13},{2,2,6});
  }else if(HomeOffice){
   for(double E:{-1.,1.}){
    for(double J:{-1.,1.})Chair.Bar(Paint,{E*18,J*15,-8},{E*21,J*19,-51},4);
    Chair.Box(Paint,{E*20,0,-35},{4,35,4});
   }
   Chair.Box(Paint,{0,-17,-35},{43,4,4});
  }else{
   Chair.Box(Metal,{0,0,-27},{7,7,34},FRotator::ZeroRotator,true);
   Chair.Box(Metal,{0,0,-16},{11,11,14},FRotator::ZeroRotator,true);
   for(int i=0;i<5;i++){
    const FVector Foot=FRotator(0,i*72.+Style*12.,0).Vector()*19.;
    Chair.Bar(Metal,{0,0,-38},Foot+FVector(0,0,-44),4);
    Chair.Box(Metal,Foot+FVector(0,0,-48),{7,7,8},FRotator(90,72*i,0),true);
   }
  }
  if(!Bedroom){
   Chair.Box(Metal,{0,0,-9},{47,43,5});
   Chair.Box(Accent,{0,0,-3},{48,42,8});
   Chair.Bar(Metal,{0,-15,-10},{0,-21,35},6);
   Chair.Box(Accent,{0,-18,27},{46,8,39},FRotator(0,0,-6));
   Chair.Box(Metal,{0,-22,28},{33,4,7});
   if(HomeOffice)for(double E:{-1.,1.})Chair.Box(Paint,{E*14,-22,28},{2,2,32});
   for(double E:{-1.,1.}){
    Chair.Bar(Metal,{E*21,0,-9},{E*25,0,13},4);
    Chair.Box(Metal,{E*25,0,14},{6,27,4});
   }
  }

  const double Height=Style==2?136.:177.;
  auto& Shelf=Add(TEXT("OfficeShelf33"),"Panel32",{91*Hand,-40,Height*.5},{67,41,Height},57.f);
  Shelf.Box(Metal,{0,18,0},{66,4,Height});
  for(double E:{-1.,1.})Shelf.Box(Paint,{31*E,0,0},{5,41,Height});
  const int Bays=Style==2?3:4;
  const double Pitch=(Height-4)/Bays;
  for(int k=0;k<=Bays;k++){
   const double Z=-Height*.5+2+k*Pitch;
   if(Bedroom&&k>1&&k<Bays)continue;
   Shelf.Box(Paint,{0,0,Z},{62,40,4});
   if(k==Bays||(HomeOffice&&k<2))continue;
   if((k+Style)%3==0){
    Shelf.Box(Accent,{0,0,Z+17},{49,35,30});
    Shelf.Box(Paper,{0,-18,Z+19},{21,2,9});
    Shelf.Box(Metal,{0,-19,Z+12},{10,2,2});
   }else{
    for(int j=0;j<5;j++){
     const double BookH=23.+((k*3+j*7+Section)%13);
     Shelf.Box(j%2?Accent:Paint,{-23.+9*j,-4,Z+2+BookH*.5},{8,27,BookH});
     Shelf.Box(Paper,{-23.+9*j,-18,Z+9},{6,1,4});
    }
    Shelf.Box(Accent,{20,0,Z+17},{7,25,30},FRotator(14,0,0));
   }
  }
  if(Bedroom){
   // A half-open rail wardrobe, with hanging coats and two low drawers.
   Shelf.Box(Metal,{0,0,76},{57,3,3});
   for(double E:{-1.,1.}){
    Shelf.Bar(Metal,{E*13,0,61},{0,0,72},2);
    Shelf.Bar(E>0?"Canvas03":Accent,{E*12,-3,59},{E*18,-3,17},11);
   }
   Shelf.Box(Accent,{0,1,19},{24,21,88});
   Shelf.Box("EnamelIvory",{-14,-18,21},{26,4,127});
   Shelf.Box(Metal,{-4,-21,19},{2,4,24});
   for(int k=0;k<2;k++){
    Shelf.Box("EnamelIvory",{0,-18,-77.+k*21},{55,5,18});
    Shelf.Box(Metal,{0,-21,-75.+k*21},{18,3,3});
   }
  }else if(HomeOffice){
   for(double E:{-1.,1.}){
    Shelf.Box(Paint,{E*15,-20,-Height*.5+Pitch},{29,3,Pitch*2-2});
    Shelf.Box(Metal,{E*4,-22,-Height*.5+Pitch+12},{2,3,13});
   }
  }

  auto& Lamp=Add(TEXT("TaskLamp33"),Metal,{-91*Hand,-55,104},{39,24,56},2.9f);
  Lamp.Box(Metal,{-3*Hand,0,-26},{20,20,4},FRotator::ZeroRotator,true);
  Lamp.Bar(Metal,{-3*Hand,0,-25},{-14*Hand,0,7},3);
  Lamp.Bar(Metal,{-14*Hand,0,7},{9*Hand,0,22},3);
  Lamp.Box(Accent,{-14*Hand,0,7},{6,6,6},FRotator(0,0,90),true);
  Lamp.Box(Accent,{10*Hand,0,17},{18,18,13},FRotator(14*Hand,0,0),true);
  Lamp.Box(Light,{11*Hand,0,10},{15,15,3},FRotator(14*Hand,0,0),true);

  for(int i=0;i<3;i++){
   auto& Stack=Add(TEXT("Papers33"),Paper,{(10.+i*1.3)*Hand,-47.+1.7*i,77.+i*2.},
                   {25.-i*1.4,33.-i*1.7,1.8},.27f);
   Stack.Box(Paper,{0,0,0},Stack.Size);
  }
  return Items;
 }

 // Each compound has one physics body. Its display pieces are local instances
 // in centimetres, independent of non-uniform scaling on the collision root.
 static void Attach(AZeroRunner& Runner,AActor* Owner,USceneComponent* Base,
                    TConstArrayView<FItem> Items,const FTransform& Local,FBlockSection* Section)
 {
  TMap<FString,UInstancedStaticMeshComponent*> Batches;
  for(const auto& Item:Items)for(const auto& Detail:Item.Parts){
   const FVector Dims38=Detail.Transform.GetScale3D()*100.;
   const bool Cloth38=Item.Tag=="OfficeChair33"&&Item.Size.X<100.&&Dims38.GetMin()>=5.&&Dims38.GetMax()>=26.;
   const bool Hard38=Item.Tag!=NAME_None&&Dims38.GetMin()>=3.&&Dims38.GetMax()>=30.;
   const FString Shape=Detail.Printed?"Plane":Detail.Round?"Cylinder":Detail.Padded?"Sphere":Cloth38?"Cushion38":Hard38?"Edge38":"Cube";
   auto*& Group=Batches.FindOrAdd(Shape+Detail.Finish);
   if(!Group){
    Group=NewObject<UInstancedStaticMeshComponent>(Owner);
    Group->SetupAttachment(Base);
    Group->SetMobility(Section?EComponentMobility::Static:EComponentMobility::Movable);
    Group->SetAbsolute(false,false,true);
    Group->SetRelativeTransform(Local);
    Group->SetCollisionProfileName(TEXT("NoCollision"));
    Group->SetGenerateOverlapEvents(false);
    Group->SetCanEverAffectNavigation(false);
    Group->SetCastShadow(false);
    Group->SetCullDistances(4650,6950);
    Group->ComponentTags.Add(Visual);
    Runner.Paint(Group,Shape,Detail.Finish);
    if(Section)Section->Sources.Add(Group);
   }
   FTransform Tx=Detail.Transform;
   if(Section)Tx.AddToTranslation(Item.Center);
   Group->AddInstance(Tx);
  }
  for(auto& Pair:Batches)Pair.Value->RegisterComponent();
 }
}

bool AZeroRunner::DressRoom(int Section,int Floor,int Bay)
{
 if(Bay!=0||(Floor!=Room33::StudyFloor&&Floor!=Room33::LoungeFloor))return false;
 auto& B=City[Section];
 const FTransform Room(B.R,B.P+FVector(0,0,Room33::Deck(Floor)));
 const auto Contents=Room33::Layout(Section,Floor);
 Room33::Attach(*this,Block,Block->GetRootComponent(),Contents,Room,&B);
 // This single solid protects the full projection even on glancing traces.
 auto* Shell=NewObject<UStaticMeshComponent>(Block);
 Shell->SetupAttachment(Block->GetRootComponent());
 Shell->SetMobility(EComponentMobility::Static);
 Paint(Shell,"Cube","Glass");
 Shell->SetRelativeTransform(FTransform(B.R,Room.TransformPosition({0,-69,104}),{2.72,1.27,2.21}));
 Shell->SetCanEverAffectNavigation(false);
 Shell->SetGenerateOverlapEvents(false);
 Shell->SetCollisionProfileName(TEXT("BlockAll"));
 Shell->SetCastShadow(false);
 Shell->SetHiddenInGame(true);
 B.Solid.Add(Shell);
 Owners.Add(Shell,Section);
 Shell->RegisterComponent();
 // Light both interior bays near the first junction. Keep the distant
 // facades inexpensive and let their emissive fixtures carry the colour.
 if(FMath::Abs(B.P.Y)<900&&FMath::Abs(B.P.X)<3000&&Quality>=1){
  auto* Bulb=NewObject<UPointLightComponent>(Block);
  Bulb->SetupAttachment(Block->GetRootComponent());
  Bulb->SetMobility(EComponentMobility::Movable);
  // The lounge lamp is on the same side as its cabinet. Mirror its pool
  // with the room so the near arm keeps a grazing highlight on either wall.
  const double LampSide=Section%2?1.:-1.;
  Bulb->SetRelativeLocation(Room.TransformPosition({Floor==Room33::StudyFloor?-56.:43.*LampSide,-120,140}));
  Bulb->SetIntensityUnits(ELightUnits::Candelas);
  Bulb->SetIntensity(Floor==Room33::StudyFloor?21.f:18.f);
  Bulb->SetSourceRadius(31.f);
  Bulb->SetLightColor((Section+Floor)%3?FLinearColor(1,.64f,.33f):FLinearColor(.53f,.84f,1));
  Bulb->SetAttenuationRadius(243);
  Bulb->SetCastShadows(false);
  Bulb->SetVolumetricScatteringIntensity(0);
  B.Sources.Add(Bulb);
  Bulb->RegisterComponent();
 }
 ++FurnishedRooms;
 return true;
}

void AZeroRunner::SpillRoom(int Section)
{
 const auto& B=City[Section];
 FRandomStream Stream(31807+Section*331);
 // Separate fan-shaped trajectories in facade space. Heavier items clear
 // the rolling wall panels, then settle on opposite sides of the street.
 const FVector Study[]={{0,0,0},{-132,-422,39},{-236,-477,102},{207,-435,4},{-311,-513,177},
                        {102,-519,163},{-135,-487,234},{46,-590,289}};
 const FVector Lounge[]={{0,0,0},{-92,-516,111},{272,-435,75},{360,-497,158},{197,-579,63}};
 auto ReleaseRoom=[&](int Floor,TConstArrayView<FVector> Paths){
  const FTransform Room(B.R,B.P+FVector(0,0,Room33::Deck(Floor)));
  const auto Items=Room33::Layout(Section,Floor);
  check(Items.Num()==Paths.Num());
  for(int i=1;i<Items.Num();++i){
   const auto& Item=Items[i];
   const FVector P=Room.TransformPosition(Item.Center);
   FVector Launch=Paths[i];
   if(Section%2==0)Launch.X=-Launch.X;
   const FVector V=B.R.RotateVector(Launch+Stream.VRand()*23.);
   const bool Heavy=Item.Kg>=8.f;
   Debris("Cube",Item.Surface,P,Item.Size,B.R,V,Heavy);
   auto* Piece=Masonry.Last().Model.Get();
   if(!Piece)continue;
   auto* Body=CastChecked<UStaticMeshComponent>(Piece->GetRootComponent());
   Body->ComponentTags.Add(Item.Tag);
   Body->SetMassOverrideInKg(NAME_None,Item.Kg,true);
   Body->SetPhysicsAngularVelocityInDegrees(Stream.VRand()*(Heavy?102.:186.));
   if(auto* Info=AudioBodies.Find(Body)){
    Info->Mass=Item.Kg;
    if(Item.Tag=="TaskLamp33")Info->Surface=EBreakCue::Girder;
    else Info->Heard=true;
   }
   if(FVector::DistSquared(P,Eye)<2600.*2600.){
    if(Item.Tag=="OfficeDesk33")Sound("Desk",P,.54f);
    if(Item.Tag=="TaskLamp33")Sound("Lamp",P,.4f);
    if(Item.Tag=="OfficeChair33")Sound("Chair",P,.43f);
   }
   if(Item.Tag=="Papers33"){
    Body->SetLinearDamping(.56f+.16f*(i-5));
    Body->SetAngularDamping(.19f);
    Body->SetUseCCD(true);
    if(i==5&&FVector::DistSquared(P,Eye)<2600.*2600.)Sound("Paper",P,.47f);
    continue;
   }
   Body->ComponentTags.Add(Room33::Proxy);
   Body->SetVisibility(false,false);
   Body->SetCastShadow(false);
   Room33::Attach(*this,Piece,Body,MakeArrayView(&Item,1),FTransform::Identity,nullptr);
   // The adjacent intact window rows light the falling desk and settee.
   // Keep an absolute position on the departing assembly. Retirement of
   // that assembly retires its spill, even during a reset or early handoff.
   if(i==1&&Quality>=1&&FVector::Dist2D(B.P,Eye)<3300.){
    auto* Spill=NewObject<UPointLightComponent>(Piece);
    Spill->SetMobility(EComponentMobility::Movable);
    Spill->SetupAttachment(Body);
    Spill->SetAbsolute(true,true,true);
    Spill->SetRelativeLocation(Room.TransformPosition({Floor==Room33::LoungeFloor?212.:-197.,-393,181}));
    Spill->SetIntensityUnits(ELightUnits::Candelas);
    Spill->SetIntensity(Floor==Room33::LoungeFloor?231.f:232.f);
    Spill->SetLightColor(Floor==Room33::LoungeFloor?FLinearColor(.48f,.78f,1):FLinearColor(1,.65f,.39f));
    Spill->SetSourceRadius(72);
    Spill->SetAttenuationRadius(914);
    Spill->SetCastShadows(false);
    Spill->SetVolumetricScatteringIntensity(.17f);
    Spill->RegisterComponent();
   }
   // Cord and battery lamps leave a short moving pool of light until the
   // body settles. Attach in world space to avoid scaling by the proxy.
   if(Item.Tag=="TaskLamp33"&&Quality>=1&&FVector::Dist2D(B.P,Eye)<2820.){
    auto* MovingLamp=NewObject<UPointLightComponent>(Piece);
    MovingLamp->SetMobility(EComponentMobility::Movable);
    MovingLamp->SetupAttachment(Body);
    MovingLamp->SetAbsolute(false,false,true);
    MovingLamp->SetIntensityUnits(ELightUnits::Candelas);
    MovingLamp->SetIntensity(Floor==Room33::LoungeFloor?46.f:39.f);
    MovingLamp->SetLightColor(Floor==Room33::LoungeFloor?FLinearColor(1,.68f,.35f):FLinearColor(.64f,.89f,1));
    MovingLamp->SetSourceRadius(24.f);
    MovingLamp->SetAttenuationRadius(524);
    MovingLamp->SetCastShadows(false);MovingLamp->SetVolumetricScatteringIntensity(0);
    MovingLamp->RegisterComponent();
    MovingLamp->SetWorldLocation(P+FVector(0,0,Floor==Room33::LoungeFloor?38.:7.));
   }
   ++FurnitureReleased;
  }
 };
 ReleaseRoom(Room33::LoungeFloor,Lounge);
 ReleaseRoom(Room33::StudyFloor,Study);
 // Salvage a glazed sash and a bolted I-section from opposite side bays.
 // The proxy preserves its own material on a secondary contact. Its trim
 // follows the identical persistence/removal path as the street assemblies.
 for(int Side:{-1,1}){
  const bool Sash=(Section%2?1:-1)==Side;
  const FVector Size=Sash?FVector(252,14,187):FVector(283,44,43);
  const FVector P=B.P+B.R.RotateVector({Side*292.,-42,Sash?674.:823.});
  Room33::FItem BayFrame{NAME_None,Sash?"Glass":"Frame32",FVector::ZeroVector,Size,0.f,{}};
  if(Sash){
   for(double E:{-1.,1.}){
    BayFrame.Box("Frame32",{E*122,0,0},{8,14,187});
    BayFrame.Box("Frame32",{0,0,E*90},{239,14,7});
   }
   BayFrame.Box("Panel32",{26,0,0},{7,12,173});
   BayFrame.Box("Frame32",{0,0,34},{238,11,6});
   BayFrame.Box("Glass",{-48,0,0},{139,4,171});
   BayFrame.Box("Glass",{74,0,-27},{86,4,114});
   BayFrame.Box("Brass",{34,-6,4},{5,4,23});
  }else{
   BayFrame.Box("Rust",{0,0,0},{280,7,38});
   for(double E:{-1.,1.}){
    BayFrame.Box("Frame32",{0,0,E*19},{283,44,5});
    BayFrame.Box("Panel32",{E*118,0,0},{5,43,35});
    for(double S:{-1.,1.})BayFrame.Box("Brass",{E*105,S*4,0},{8,8,5},FRotator(0,0,90),true);
   }
  }
  Debris("Cube",BayFrame.Surface,P,Size,B.R,B.R.RotateVector({Side*79.,Sash?-375.:-283.,35}),true);
  auto* Piece=Masonry.Last().Model.Get();
  if(!Piece)continue;
  auto* Body=CastChecked<UStaticMeshComponent>(Piece->GetRootComponent());
  Body->ComponentTags.Add(Room33::Proxy);
  Body->ComponentTags.Add("StreetAssembly35");
  Body->SetMassOverrideInKg(NAME_None,Sash?48.f:185.f,true);
  if(auto* Info=AudioBodies.Find(Body))Info->Mass=Body->GetMass();
  Body->SetPhysicsAngularVelocityInDegrees(B.R.RotateVector({Side*109.,58,21}));
  Body->SetVisibility(false,false);
  Body->SetCastShadow(false);
  Room33::Attach(*this,Piece,Body,MakeArrayView(&BayFrame,1),FTransform::Identity,nullptr);
 }
}

void AZeroRunner::KeepFittings(UStaticMeshComponent* Body)
{
 if(!Body->ComponentHasTag(Room33::Proxy))return;
 const int ParentIndex=FurniturePoses.Add(Body->GetComponentTransform());
 // Shared visual batches may hold fittings from both a vehicle and a chair.
 // Keep the owner category in the index, never on a shared material batch.
 const bool Extra=Body->ComponentHasTag("StreetAssembly35");
 if(Extra)++AdditionalAssemblies35;
 else ++FurnitureKept;
 TArray<FTransform> Poses5;
 for(USceneComponent* Child:Body->GetAttachChildren()){
  auto* PartGroup=Cast<UInstancedStaticMeshComponent>(Child);
  if(!PartGroup||!PartGroup->ComponentHasTag(Room33::Visual))continue;
  UStaticMesh* Asset=PartGroup->GetStaticMesh();
  auto* Finish=PartGroup->GetMaterial(0);
  Poses5.Reset(PartGroup->GetInstanceCount());
  for(int k=0;k<PartGroup->GetInstanceCount();++k){
   FTransform Tx;
   if(PartGroup->GetInstanceTransform(k,Tx,true))Poses5.Add(Tx);
  }
  if(Poses5.IsEmpty())continue;
  // These visual-only instances all share one source component. Preserve
  // order and owner records, but dirty the ISM only once per group. Its
  // collider remains the RoomProxy33 hull, just as for individual stamps.
  auto* Saved=RuinBatch5(Asset,Finish,false,PartGroup);
  Saved->AddInstances(Poses5,false,true,false);
  const int32 Owner5=Extra?~ParentIndex:ParentIndex;
  for(const FTransform& Tx:Poses5)StoredFittings.Add(FRemovedProp{Saved,Tx,Owner5});
  FixtureDetails+=Poses5.Num();
  SettledDetails+=Poses5.Num();
 }
}

void AZeroRunner::RemoveFittings(FTransform ProxyTransform)
{
 // Match poses rather than caching mutable ISM indices. Removing an earlier
 // object may have swapped the slot occupied by any later desk or chair.
 const int ParentIndex=FurniturePoses.IndexOfByPredicate([&](const FTransform& T){
  return T.Equals(ProxyTransform,.01);
 });
 if(ParentIndex==INDEX_NONE)return;
 const int OldLast=FurniturePoses.Num()-1;
 bool Extra=false;
 for(int i=StoredFittings.Num()-1;i>=0;--i){
  auto& Ref=StoredFittings[i];
  const bool Other=Ref.Section<0;
  const int OwnerIndex=Other?~Ref.Section:Ref.Section;
  if(OwnerIndex==ParentIndex){
   Extra=Other;
   if(auto* Batch=Ref.Batch.Get()){
    for(int k=Batch->GetInstanceCount()-1;k>=0;--k){
     FTransform Tx;
     if(Batch->GetInstanceTransform(k,Tx,true)&&Tx.Equals(Ref.Tx,.01)){
      if(Batch->RemoveInstance(k)){--SettledDetails;--FixtureDetails;}
      break;
     }
    }
   }
   StoredFittings.RemoveAtSwap(i,1,EAllowShrinking::No);
  }else if(OwnerIndex==OldLast)Ref.Section=Other?~ParentIndex:ParentIndex;
 }
 FurniturePoses.RemoveAtSwap(ParentIndex,1,EAllowShrinking::No);
 if(Extra)--AdditionalAssemblies35;
 else --FurnitureKept;
}
