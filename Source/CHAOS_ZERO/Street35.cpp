#include "Zero.h"
#include "Brands9.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

// The visible stampings follow one collision body per separable assembly.
// KeepFittings batches their actual world transforms when the rigid body sleeps.
namespace Street35
{
 struct FTrim
 {
  AZeroRunner& G;
  UStaticMeshComponent* Body;
  TMap<FString,UInstancedStaticMeshComponent*> Groups;
  void Part(FString Finish,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator,FString Shape="Cube")
  {
   auto*& Batch=Groups.FindOrAdd(Shape+Finish);
   if(!Batch){
    Batch=NewObject<UInstancedStaticMeshComponent>(Body->GetOwner());
    Batch->SetupAttachment(Body);
    Batch->SetMobility(EComponentMobility::Movable);
    Batch->SetAbsolute(false,false,true);
    Batch->SetCollisionProfileName("NoCollision");
    Batch->SetGenerateOverlapEvents(false);
    Batch->SetCanEverAffectNavigation(false);
    Batch->ComponentTags.Add("FixtureVisual33");
    Batch->SetCullDistances(5300,8100);
    G.Paint(Batch,Shape,Finish);
   }
   Batch->AddInstance(FTransform(R,P,Size*.01));
  }
  void Disc(FString Finish,FVector P,double Dia,double Height)
  {
   Part(Finish,P,{Dia,Dia,Height},FRotator::ZeroRotator,"Cylinder");
  }
  void Rod(FVector A,FVector B,double D,FString Finish="Trim")
  {
   Part(Finish,(A+B)*.5,{D,D,(B-A).Size()},FRotationMatrix::MakeFromZ(B-A).Rotator(),"Cylinder");
  }
  void Register(){for(auto& Pair:Groups)Pair.Value->RegisterComponent();}
 };

 // All measurements are local to the floor pan. The interior remains a
 // single rigid assembly, including its cargo tied to the runners.
 static void Cabin(FTrim& T)
 {
  const auto Pad=[&](FString Fabric,FVector P,FVector Size,double Tilt=0.){
   T.Part(Fabric,P,Size,FRotator(Tilt,0,0),"Sphere");
  };
  // Corrugations, bare metal runners, scalloped inner wheel wells and
  // individual seat slides. Nothing here is attached to the doors.
  for(int i=-6;i<=6;++i)
   T.Part("Frame32",{-52,5.8*i,26.9},{185,3.7,1.2});
  for(double Side:{-1.,1.}){
   T.Part("Trim",{-52,35*Side,27.6},{188,2,2});
   for(double X:{-136.,-45.,147.}){
    T.Rod({X,40*Side,19},{X,54*Side,19},43,"Patina03");
    T.Rod({X,39*Side,19},{X,41*Side,19},41,"Frame32");
    T.Part("Trim",{X,46*Side,40.4},{14,13,1.4});
   }

   // Rounded cloth squabs, side bolsters and worn piping over a steel base.
   const double Y=26*Side;
   for(double E:{-1.,1.}){
    T.Part("Trim",{75,Y+13*E,30.5},{48,3,7});
    T.Part("Frame32",{76,Y+13*E,34},{40,4.8,2.5});
   }
   T.Part("Ink",{74,Y,36},{38,36,6});
   Pad("Twill",{76,Y,40},{47,40,13},-3.);
   Pad("Fabric",{54,Y,60},{14,42,55},11.);
   Pad("Twill",{58,Y,62},{10,31,44},11.);
   for(double E:{-1.,1.}){
    Pad("Fabric",{74,Y+16*E,43},{45,8,12},-4.);
    Pad("Fabric",{58,Y+16*E,61},{13,9,45},11.);
    T.Rod({64,Y+12*E,45},{56.7,Y+12*E,79},.8,"Canvas03");
    T.Rod({49,Y+6*E,81},{49,Y+6*E,93},1.55,"Trim");
   }
   Pad("Fabric",{49,Y,95},{14,27,17},8.);
   T.Part("Ink",{63,Y-18*Side,43},{6,3,10},FRotator(-12,0,0));
   T.Part("EnamelRed",{64,Y-18*Side,48},{4,2,1.5});
   // Paired rectangular vents recessed in the soft dashboard.
   T.Part("Ink",{116,42*Side,70},{3,12,7});
   for(int i=-1;i<=1;++i)
    T.Part("Trim",{114.5,42*Side,70.+i*1.8},{1,10,.55});
  }
  T.Part("Frame32",{128,0,49},{18,99,43},FRotator(4,0,0));
  T.Part("Ink",{127,0,70},{21,103,12},FRotator(-5,0,0));
  T.Rod({119,-48,75},{119,48,75},6,"Fabric");
  T.Part("Trim",{118,-23,59},{2,35,1.8});
  T.Part("Ink",{118,-23,63},{2,9,3});
  T.Part("Panel32",{115,0,62},{9,22,21},FRotator(-9,0,0));
  T.Part("Ink",{110,0,65},{2,18,7});
  for(int i=-1;i<=1;++i)T.Rod({108,6.*i,57},{112,6.*i,57},4,"Trim");
  T.Part("Frame32",{89,0,38},{46,12,19},FRotator(7,0,0));
  T.Part("Ink",{91,0,48},{14,11,3});
  T.Rod({91,0,48},{86,0,61},2.2);
  Pad("Ink",{86,0,62},{6,5,6});

  // Right-hand drive, a canted wheel with three spokes and a twin binnacle.
  const FVector Hub(94,25,73),Rake(.55,0,.835);
  T.Rod({120,25,56},Hub,8,"Frame32");
  T.Part("Ink",{118,25,76},{13,26,9});
  for(double Y:{19.,31.}){
   T.Rod({110,Y,75},{113,Y,75},10,"Trim");
   T.Rod({109,Y,75},{111,Y,75},8,"Ink");
   T.Rod({108.7,Y,75},{108.7,Y+2,77.5},.65,"EnamelRed");
  }
  auto Rim=[&](int I){
   const double A=I*UE_PI/8.;
   return Hub+FVector::RightVector*(15.5*cos(A))+Rake*(15.5*sin(A));
  };
  for(int i=0;i<16;++i)T.Rod(Rim(i),Rim(i+1),2.85,"Ink");
  for(int i:{0,8,12})T.Rod(Hub,Rim(i),3.5,"Frame32");
  Pad("Ink",Hub,{7,14,10},-32.);

  // A pair of mismatched strapped service cases. Return the webbing down
  // both flanks to the anchor rails so the cases stay put if the van rolls.
  const auto Case=[&](double X,double Y,FVector Size,FString Paint){
   const double Top=28.+Size.Z;
   T.Part(Paint,{X,Y,28.+Size.Z*.5},Size);
   T.Part("Ink",{X,Y,Top-4},{Size.X+1,Size.Y+1,1.75});
   T.Part(Paint,{X,Y,Top-1.4},{Size.X+1,Size.Y+1,3.5});
   for(double E:{-1.,1.}){
    const double Run=X+Size.X*.31*E;
    T.Part("Harness",{Run,Y,Top+1},{4,Size.Y+1,1.35});
    for(double S:{-1.,1.}){
     const double Edge=Y+S*(Size.Y*.5+.65);
     T.Part("Harness",{Run,Edge,28.+Size.Z*.5},{4,1.35,Size.Z+1.5});
     const FVector Strap(0,35*S-Edge,-1);
     T.Part("Harness",{Run,(35*S+Edge)*.5,28.2},{4,Strap.Size(),1.35},
            FRotationMatrix::MakeFromXY(FVector::ForwardVector,Strap).Rotator());
    }
    T.Part("Trim",{Run,Y-6,Top+2},{6,6,1.4});
    T.Part("Ink",{Run,Y-6,Top+2.8},{3.5,3,1});
   }
   T.Part("Ink",{X,Y,Top+.6},{17,7,1.2});
   T.Part("Trim",{X,Y,Top+1.4},{13,2.5,1.7});
   T.Part("Stripe",{X,Y+9,Top+.6},{10,5,.6});
  };
  Case(-91,4,{59,49,31},"Panel32");
  Case(-27,-6,{43,36,22},"Patina03");
 }
}

void AZeroRunner::BreakStreet35(FName Model,FVector Centre,FQuat Rotation,FVector Velocity,FVector Spin,bool Repeat)
{
 // Retain exactly one StreetWreck identity per original instance. The other
 // pieces are also tracked as solids and can break again without scoring.
 FString Panel35;
 auto Emit=[&](FVector Offset,FVector Ext,FVector ThrowV,FVector Omega,float Kg,
               bool Main,bool Round,FQuat Attitude,auto Dress){
  const FVector Arm=Rotation.RotateVector(Offset);
  const FVector V=Velocity+(Spin^Arm).GetClampedToMaxSize(268.)+Rotation.RotateVector(ThrowV);
  Debris(Round?"Cylinder":"Cube","Frame32",Centre+Arm,Ext,(Rotation*Attitude).Rotator(),V,true);
  auto* C=CastChecked<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent());
  C->ComponentTags.Add("RoomProxy33");
  C->ComponentTags.Add("StreetAssembly35");
  C->ComponentTags.Add("Girder33");
  C->ComponentTags.Add(Main?"Split33":"Final33");
  if(Main)C->ComponentTags.Add("StreetWreck");
  C->SetVisibility(false,false);C->SetCastShadow(false);
  C->SetMassOverrideInKg(NAME_None,Kg,true);
  C->SetPhysicsAngularVelocityInRadians(Spin+Rotation.RotateVector(Omega));
  if(auto* Info=AudioBodies.Find(C)){Info->Surface=EBreakCue::Girder;Info->Mass=Kg;}
  Street35::FTrim Trim{*this,C,{}};
  // Every panel was exported in the *same* GLB coordinates, with its
  // actual paint UVs. Undo the local physics pivot, including the axle
  // rotation, so no panel changes its pose at the instant of separation.
  if(!Panel35.IsEmpty()){
   const FQuat Inverse35=Attitude.Inverse();
   Trim.Part("Kei03",Inverse35.RotateVector(-Offset),{100,100,100},Inverse35.Rotator(),Panel35);
  }
  Dress(Trim);Trim.Register();
  if(Repeat)++SplitChildren;
 };
 const FQuat Flat=FQuat::Identity;
 if(Model=="Kei03"){
  Cue42(Repeat?"Vehicle_Split":"Van","prop_break",Centre,.92f);
  // Ivory-over-teal Kei. Its ribbed undertray, seats and rear pillars stay
  // with the heavy floor pan. The door apertures and roof separate outwards.
  Panel35="KeiBody35";
  Emit({-4,0,-47},{320,83,50},{-24,0,127},{.57,-.35,.39},421,true,false,Flat,[](auto& T){
   T.Part("Frame32",{0,0,-12},{302,108,22});
   T.Part("Frame32",{0,0,11},{304,103,24});
   T.Part("Ink",{0,0,24},{295,104,5});
   Street35::Cabin(T);
   for(double s:{-1.,1.}){
    T.Part("Trim",{0,52*s,-12},{277,6,19});
    T.Part("EnamelIvory",{-145,54*s,40},{16,7,42},FRotator(12,0,0));
    T.Part("EnamelRed",{-153,47*s,11},{5,13,14});
    for(double x:{-137.,-45.,148.})
     T.Rod({x,47*s,-6},{x,62*s,-6},11,"Rust");
   }
   T.Part("Panel32",{-151,0,-2},{10,118,10});
   for(double y:{-41.,41.})T.Part("Rust",{0,y,-28},{291,8,10});
   for(int i=0;i<5;++i)T.Part("Rust",{-108.+48*i,0,-24},{9,108,4});
  });
  Panel35="KeiRoof35";
  Emit({-28,0,84},{285,118,13},{-167,26,323},{1.4,-2.7,.96},29,false,false,Flat,[](auto& T){
   T.Part("Frame32",{0,0,-1},{268,99,3});
   for(double s:{-1.,1.})T.Part("Trim",{0,s*53,-4},{276,3,7});
   for(double x:{-107.,-32.,47.,119.})T.Part("Frame32",{x,0,-5},{6,106,4});
  });
  Panel35="KeiNose35";
  Emit({150,0,21},{38,115,110},{236,-21,152},{.58,3.3,1.13},46,false,false,Flat,[](auto& T){
   T.Part("Frame32",{4,0,-31},{8,102,38});
   T.Part("Ink",{-1,0,-34},{8,65,24});
   for(int i=0;i<6;++i)T.Part("Trim",{-6,0,-44.+i*4},{3,69,1.2});
   for(double s:{-1.,1.})T.Rod({-4,53*s,-52},{-35,52*s,51},3,"Trim");
  });
  for(double s:{-1.,1.}){
   Panel35=s>0?"KeiDoorB35":"KeiDoorA35";
   Emit({2,s*62,31},{256,8,88},{s*73,s*266,232},{s*4.2,.7,-s*2.5},36,false,false,Flat,[s](auto& T){
    T.Part("Frame32",{0,-5*s,-23},{246,3,32});
    T.Part("Trim",{0,-7*s,-40},{253,3,4});
    for(double x:{-109.,-39.,36.,97.}){
     T.Part("Ink",{x,-8*s,-24},{31,2,10});
     T.Part("Trim",{x,-10*s,-18},{20,3,2});
    }
   });
   for(int i=0;i<3;++i){
    Panel35=FString::Printf(TEXT("KeiTyre%c%d35"),s>0?'B':'A',i);
    const double x=i==0?-141.:i==1?-49.:144.;
    Emit({x,s*53,-63},{54,54,19},{(i-1)*155.+s*86,s*(111.+i*35),72.+45*i},
         {1.8*s,5.6*i-3.6,s*.58},15,false,true,FRotationMatrix::MakeFromZ({0,s,0}).ToQuat(),[](auto& T){
     T.Disc("Ink",{0,0,0},33,14);
     T.Disc("Frame32",{0,0,-8},28,4);
     T.Disc("Rust",{0,0,-11},17,3);
     T.Disc("Trim",{0,0,-12},8,2);
     for(int j=0;j<6;j++){
      const double a=2*PI*j/6.;
      T.Disc("Trim",{9*cos(a),9*sin(a),-10},2,2);
     }
    });
   }
  }
  const FVector ScreenPoint=Centre+Rotation.RotateVector({115,0,47});
  FX(2,ScreenPoint,1.08f);
  BreakCue(EBreakCue::Pane,ScreenPoint,.21f,4.f);
  return;
 }

 // A snapped lower collar, the upper mast and both horn assemblies have
 // distinct inertia. The mast tips along the impact, the bells fan apart.
 const FVector Tilt=Rotation.UnrotateVector(Velocity).GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector);
 const double Side=Rotation.GetAxisY().X<0?-1.:1.;
 Emit({-11,79*Side,38},{7,51,127},{-48,Side*155,76},{2.,-1.25,3.2},6,false,false,Flat,[Side,Centre](auto& T){
  T.Part("Frame32",{0,0,0},{6,51,127});
  T.Part(Brands9::Flag(Centre),{4,0,0},{45,122,1},(FRotationMatrix::MakeFromXZ(FVector::RightVector,FVector::ForwardVector).ToQuat()*FQuat(FVector::UpVector,PI)).Rotator(),"Sheet9");
  T.Rod({0,Side*28,65},{0,-Side*64,65},4,"Rust");
 });
 Emit({-25,0,-201},{26,26,104},{-12,13,39},{.5,-1.3,1.},37,false,true,Flat,[](auto& T){
  T.Disc("Panel32",{0,0,0},24,104);
  T.Disc("Rust",{0,0,-49},38,6);
  for(double z:{-19.,0.})T.Disc("Stripe",{0,0,z},25,8);
  T.Disc("Trim",{0,0,39},26,5);
  T.Disc("Ink",{0,0,51},20,4);
 });
 Emit({-25,0,48},{20,20,380},Tilt*108.+FVector(0,0,57),(FVector::UpVector^Tilt)*2.45,91,true,true,Flat,[](auto& T){
  T.Disc("Panel32",{0,0,0},17,380);
  for(double z:{-158.,-106.,-40.,23.,64.,119.,167.})T.Disc("Trim",{0,0,z},20,4);
  for(double s:{-1.,1.}){
   T.Part("Panel32",{2,23*s,-7},{20,23,51});
   T.Part("Frame32",{13,23*s,-7},{3,21,48});
   T.Part("Stripe",{15,23*s,4},{1,13,7});
   T.Rod({4,24*s,-32},{3,17*s,-60},2.5,"Ink");
   T.Rod({3,17*s,-60},{0,8*s,-39},2.5,"Ink");
  }
  T.Rod({0,0,127},{52,0,166},6);
  T.Part("Frame32",{61,0,166},{34,23,11});
  T.Part("EnamelIvory",{61,0,159},{29,19,4});
 });
 Emit({-44,0,166},{13,142,20},{-117,13,94},{1.7,-1.8,4.},16,false,false,Flat,[](auto& T){
  T.Part("Rust",{0,0,-5},{12,142,9});
  for(double s:{-1.,1.})for(double y:{32.,47.,62.}){
   T.Disc("Trim",{0,s*y,4},4,17);
   T.Disc("EnamelIvory",{0,s*y,7},9,5);
  }
 });
 for(double s:{-1.,1.}){
  Emit({-6,39*s,124},{40,40,42},{145,195*s,40+57*s},{s*4.,-3.6,1.4*s},8,false,true,
       FRotationMatrix::MakeFromZ({.76,.62*s,-.19}).ToQuat(),[](auto& T){
   T.Disc("Frame32",{0,0,-12},15,17);
   T.Disc("Trim",{0,0,-5},16,4);
   // Open flared bell with a dark throat and central phase plug.
   T.Disc("Ink",{0,0,-2},14,3);
   T.Disc("Trim",{0,0,4},5,13);
   for(int i=0;i<16;++i){
    const double a=i*UE_PI/8.;
    T.Part("EnamelIvory",{13*cos(a),13*sin(a),9},{24,8,1.7},FRotator(54,i*22.5,0));
    T.Part("Trim",{20*cos(a),20*sin(a),19},{2.8,8.2,2},FRotator(0,i*22.5,0));
   }
  });
 }
 const FVector Live=Centre+Rotation.RotateVector({-25,0,46});
 FX(3,Live,1.14f);FX(3,Centre+Rotation.RotateVector({-25,0,-149}),.87f);
 Sound("Pole",Live,.84f);
}
