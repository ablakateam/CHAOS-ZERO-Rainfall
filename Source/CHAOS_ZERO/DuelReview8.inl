// R8 capture reels, Development only by construction of the caller.
//  Rival8   AXIOM alone: face, wardrobe, each grip at rest, drawn, released.
//  Burial8  One bow shot at the front above him, then the burial lens.
//  Duel8    A scripted player against the live opponent for ninety seconds.
//  Kill10   The player is buried in a duel: the flight round them, then the kill cam. Death10 is the same alone.
//  Fall10   Six buildings, one after another: the hit, the lean, the break-up, from the street, close by and from behind.
//  Alley10  Eight fixed views of each of the four yards behind the avenue.
//  Lens11   A slab right against the head of the player: a small one, a whole wall, one all round. -ZeroOldLens11 is the control.
//  Help12   Shots for the films of the help, HelpReview12.inl.
//  Signs9   Thirty fixed views of the company signs, paint and paper, then a run through garbage bags.
if(Reel42=="Help12")
#include "HelpReview12.inl"
else if(Reel13(N,Count,Dt)){}
else if(Reel42=="Blow12"){
 // R12. One weapon after another until the health is gone. -ZeroPlace10= the weapon, -ZeroTake10=1 the player is the target.
 static int32 Thrown12=0,Next12=0,Down12=0;
 int32 Kind12=0,Turned12=0;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroPlace10="),Kind12);FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Turned12);
 Kind12=FMath::Clamp(Kind12,0,3);
 const int32 Loser=Turned12?0:1;
 if(!N){
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  Thrown12=Down12=0;Next12=40;
  BeginMatch8(Seed);Follow=false;
  Duel8->Stage=EStage8::Fight;
  SetActorLocation(FVector(-2350.,-90.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
  Look=FRotator(-1.,0.,0.);
  Rival8->Place(FVector(-1500.,60.,0.),180.,7);
  Rival8->Puppet8=true;
  Check(Duel8->Life[0]==FDuel8::Whole&&Duel8->Life[1]==FDuel8::Whole,"Both start whole");
 }
 auto& R8=*Rival8;
 auto& D=*Duel8;
 if(D.Stage==EStage8::Fight&&!Crushed){
  D.Clock=FMath::Min(D.Clock,5.f);D.Quiet=0.f; // Nothing else comes down.
  const FVector Him=R8.Chest(),Me=GetActorLocation()+FVector(0.,0.,14.);
  R8.Wanted=FRotator(0.,(Me-Him).Rotation().Yaw,0.);
  if(Turned12){
   if(N==4)R8.Select(Kind12);
   if(N>=Next12&&N<Next12+30){R8.Charging=true;R8.Power=FMath::Min(1.f,(N-Next12)/26.f);}
   if(N==Next12+30&&R8.Charging){
    R8.Power=1.f;R8.AimPoint=Me+FVector(0.,0.,Kind12==1?6.:Kind12==2?22.:38.);
    R8.Launch();++Thrown12;Next12=N+(Kind12==3?100:62);
   }
   Look=(Him-Me).Rotation();
  }else{
   if(N==4)Equip(Kind12);
   AimAt(Him+FVector(0.,0.,Kind12==1?0.:Kind12==2?18.:Kind12==3?4.:84.));
   Ammo=FDuel8::Magazine;
   if(N>=Next12&&N<Next12+30){Charging=true;Power=FMath::Min(1.f,(N-Next12)/26.f);}
   if(N==Next12+30&&Charging){Power=1.f;Throw();++Thrown12;Next12=N+(Kind12==3?100:62);}
  }
  if(Controller)Controller->SetControlRotation(Look);
 }else if(!Down12)Down12=N;
 if(N%10==0)Report+=FString::Printf(TEXT("Blow12 %d kind %d thrown %d hits %d/%d life %.1f/%.1f stage %d felled %d\n"),N,Kind12,Thrown12,D.Landed,D.Taken,D.Life[0],D.Life[1],int(D.Stage),D.Felled);
 if(N==Count-1){
  static constexpr int32 Full12[]={2,4,3,6};
  const int32 Met12=Loser?D.Landed:D.Taken;
  Check(Down12>0&&D.Felled==Kind12&&D.Life[Loser]<=0.f&&(Loser?R8.Buried:Crushed),FString::Printf(TEXT("Weapon %d took side %d down after %d hits of %d throws"),Kind12,Loser,Met12,Thrown12));
  Check(Met12<=Full12[Kind12]&&Met12>=FMath::CeilToInt(Full12[Kind12]/FDuel8::HeadMore),FString::Printf(TEXT("%d full throws are enough, fewer if the head was hit"),Full12[Kind12]));
  Check(D.Wins[1-Loser]==1&&(!Tape10||Tape10->Run>0.f),"The round was scored and the kill cam shown");
 }
}else if(Reel42=="Lens11"){
 static TWeakObjectPtr<AStaticMeshActor> Slab11;
 static int32 Began11=0;
 if(!N){Slab11=nullptr;Began11=0;Start(2099);Follow=false;}
 const int32 Take=N/90,Mark=N%90;
 Look=FRotator(-4.,0.,0.);
 if(Controller)Controller->SetControlRotation(Look);
 if(Take<3){
  if(Mark==20){
   static const FVector Sizes[]={{40.,110.,120.},{40.,700.,700.},{420.,420.,420.}};
   const FVector At=GetActorLocation()+FVector(0.,0.,22.)+FVector(Take==2?0.:-25.,0.,Take==1?120.:0.);
   Began11=Inside11;
   auto* Cube11=MeshFor("Cube");
   if(auto* Slab=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator)){
    Slab->SetMobility(EComponentMobility::Movable);
    auto* C=Slab->GetStaticMeshComponent();
    C->SetStaticMesh(Cube11);C->SetMaterial(0,Mat("Concrete"));
    C->SetWorldScale3D(Sizes[Take]/(2.*Cube11->GetBounds().BoxExtent).ComponentMax(FVector(1.)));
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    C->SetCollisionResponseToAllChannels(ECR_Ignore);
    C->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Slab11=Slab;
   }
   Check(Slab11.IsValid(),FString::Printf(TEXT("Slab %d stands against the head"),Take+1));
  }
  if(Mark==65){
   const double Away=FVector::Dist(Eye,GetActorLocation()+FVector(0.,0.,22.));
   Report+=FString::Printf(TEXT("Lens11 take %d arm %.0f away %.0f tucked %d inside %d\n"),Take+1,BoomLength36,Away,int(Tucked8),Inside11-Began11);
   Check(Take==0?!Tucked8&&Away>150.:Tucked8,Take==0?TEXT("The lens found a way past the slab"):TEXT("No way out, so the body is left out of the picture"));
   if(Slab11.IsValid())Slab11->Destroy();
  }
  if(Mark==89)Check(!Tucked8&&BoomLength36>200.f,TEXT("With the slab gone the view is the old one"));
 }
}else if(Reel42=="Kill10"||Reel42=="Death10"){
 // The front beside the player comes down on them, in a duel and alone.
 const bool Match10=Reel42=="Kill10";
 if(!N){
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  if(Match10)BeginMatch8(Seed);else Start(Seed);
  Follow=false;
  Check(Versus8==Match10&&(!Match10||Rival8),"The round is open");
 }
 int32 Place10=0;FParse::Value(FCommandLine::Get(),TEXT("ZeroPlace10="),Place10);
 static const FVector Sites[]={{1340,-880,0},{-1340,880,0},{-2300,-880,0}};
 int32 Tower=INDEX_NONE;
 for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,Sites[FMath::Clamp(Place10,0,2)])<900.)Tower=I;
 if(Tower==INDEX_NONE){if(!N)Check(false,"Building of the take exists");}
 else{
  const auto& B=City[Tower];
  auto At10=[&](const FVector& L){return B.P+B.R.RotateVector(L);};
  if(!N){
   SetActorLocation(At10({-380.,-330.,97.}),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
   Look=FRotator(-4.,B.R.Yaw,0.);
   if(Match10)Rival8->Place(At10({900.,-1300.,0.}),B.R.Yaw+150.,7);
  }
  if(Match10&&!Crushed&&N<150){Duel8->Stage=EStage8::Fight;Rival8->Puppet8=true;}
  if(N==12){
   FHitResult Hit10;FCollisionQueryParams Skip10(NAME_None,false,this);
   const FVector From=At10({-60.,-1500.,900.}),To=At10({-60.,560.,840.});
   const bool Met=GetWorld()->LineTraceSingleByChannel(Hit10,From,To,ECC_Visibility,Skip10);
   Check(Met&&Strike(Hit10,(To-From).GetSafeNormal()*2600.,1),"The front above was hit");
  }
  // Up and down the pavement under it until it lands.
  if(!Crushed&&N>=64){
   const double Along=B.R.UnrotateVector(GetActorLocation()-B.P).X;
   if(N==64)Turn=1.f;
   if(Along>330.)Turn=-1.f;else if(Along<-330.)Turn=1.f;
   Look.Yaw=FMath::FixedTurn(Look.Yaw,B.R.Yaw+(Turn>0.f?0.:180.),14.);
   if(Controller)Controller->SetControlRotation(Look);
   AddMovementInput(B.R.RotateVector(FVector(Turn,0,0)));
  }
  if(N%10==0)Report+=FString::Printf(TEXT("%s frame %d crushed %d nonlethal %d finale %.2f flight %.2f tape %d at %s lens %s\n"),*Reel42,N,int(Crushed),int(Finale5.Nonlethal),Finale5.Age,
    Flight10?Flight10->Age:0.f,Tape10?int(Tape10->Playing)*2+int(Tape10->Done):0,*GetActorLocation().ToCompactString(),*Eye.ToCompactString());
  if(N==Count-1){
   Check(Crushed&&Flight10&&Flight10->On&&Flight10->Age>FOrbit10::Length-.2f,"The camera flew round the fallen player");
   if(Match10)Check(Tape10&&Tape10->Done&&Tape10->Run>Tape10->Total-.3f&&Tape10->Total>3.f,FString::Printf(TEXT("Kill cam shown in full, %.2f s, worst step %.2f ms"),Tape10?Tape10->Run:0.f,Tape10?Tape10->WorstPlay:0.));
  }
 }
}else if(!Rival8){
 if(!N)Check(false,"Opponent assets installed");
}else{
 if(!N){
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  const bool Film11=Reel42=="Echo11"||Reel42=="Turns11"||Reel42=="Fate11";
  Echo11->On=Film11;
  BeginMatch8(Seed);
  Follow=false;
  Check(Versus8&&Duel8&&Duel8->Stage==EStage8::Count&&Rival8->Alive(),"Duel opened with a live opponent");
 }
 auto& R8=*Rival8;
 if(Reel42=="Rival8"){
  Clean=true;
  if(!N){
   Duel8->Stage=EStage8::Fight;
   R8.Place(FVector(-2380.,-120.,0.),180.,7);
   R8.Puppet8=true;
  }
  Duel8->Clock=Duel8->Quiet=0.f; // No sudden collapse while the wardrobe is reviewed, and no tremor of a quiet city.
  R8.Wanted=FRotator(0.,180.,0.);
  const FVector Feet=R8.Centre()-FVector(0.,0.,97.);
  const auto Shoot8=[&](double Angle,double Range,double Height,double Focus){
   ReviewImpact=true;
   ReviewFocus=Feet+FVector(0.,0.,Focus);
   ReviewEye=Feet+FRotator(0.,180.+Angle,0.).Vector()*Range+FVector(0.,0.,Height);
  };
  const FVector Face=R8.Body->GetBoneLocation(TEXT("head"));
  const double Brow=Face.Z-Feet.Z+7.;
  if(N<150)Shoot8(N<90?0.:N<120?38.:88.,72.,Brow+1.,Brow);
  else if(N<300)Shoot8(N<190?0.:N<220?42.:N<250?90.:N<275?180.:225.,275.,118.,96.);
  else if(N<660){
   const int32 Kind=(N-300)/90,Tick=(N-300)%90;
   if(!Tick)R8.Select(Kind);
   if(Tick==26)R8.Charging=true;
   if(R8.Charging)R8.Power=FMath::Min(.92f,(Tick-26)/32.f);
   if(Tick==66&&R8.Charging){R8.AimPoint=R8.HandPoint(Kind)+FVector(-5200.,900.,1500.);R8.Launch();}
   // The item is only shown leaving the hand. It must not reach a front.
   if(Tick==80)for(int32 J=Shots.Num()-1;J>=0;--J)if(Shots[J].Side){
    if(Shots[J].Model.IsValid())Shots[J].Model->Destroy();
    if(Shots[J].Sound.IsValid())Shots[J].Sound->Stop();
    Shots.RemoveAtSwap(J);
   }
   Shoot8(Kind==0||Kind==3?-52.:47.,232.,152.,128.);
  }else{
   // His own locomotion under the leader-pose coat.
   const FVector Way=N<720?FVector(0.,1.,0.):FVector(-1.,-.4,0.).GetSafeNormal();
   R8.Gait=N<720?1:2;
   R8.Driver->AddMovementInput(Way);
   Shoot8(N<720?24.:70.,330.,128.,92.);
  }
  if(N%30==0)Report+=FString::Printf(TEXT("Rival8 frame %d feet %s head %s lod %d face %d outfit %d\n"),N,*Feet.ToCompactString(),
   *Face.ToCompactString(),R8.Body->GetPredictedLODLevel(),R8.Head->GetPredictedLODLevel(),R8.Outfit?R8.Outfit->GetPredictedLODLevel():-1);
 }else if(Reel42=="Signs9"){
  Duel8->Stage=EStage8::Fight;Duel8->Clock=0.f;
  if(!N){
   Clean=true;
   R8.Place(FVector(-4700.,-100.,0.),180.,7);
   R8.Puppet8=true;
   SetActorLocation({-4400.,300.,98.},false,nullptr,ETeleportType::TeleportPhysics);
   ResetSource5(); // The body that drives her goes along.
  }
  constexpr int32 Hold=14,Views=30;
  if(N<Hold*Views){
   const int32 K=N/Hold;
   const double Sx=K%2?1.:-1.,Sy=K%4<2?-1.:1.;
   ReviewImpact=true;
   if(K<4){ReviewEye={-Sx*200.,Sy*1000.,170.};ReviewFocus={Sx*863.,Sy*1420.,560.};}
   // Even views face the wall, the odd ones look along it, over the pipes.
   else if(K<8){ReviewEye={Sx*(K<6?330.:640.),Sy*(K<6?1392.:1880.),165.};ReviewFocus={Sx*863.,Sy*1420.,185.};}
   else if(K<12){ReviewEye={Sx*3130.,Sy*160.,170.};ReviewFocus={Sx*3260.,Sy*900.,420.};}
   else if(K<20){
    const bool Far=K>=16;
    ReviewEye={Sx*(Far?3010.:3510.),Sy*1240.,165.};ReviewFocus={Sx*(Far?3738.:2782.),Sy*1420.,185.};
   }else if(K<24){
    const FVector Way=K==20?FVector(-1,0,0):K==21?FVector(1,0,0):K==22?FVector(0,-1,0):FVector(0,1,0);
    ReviewEye=Way*2950.+FVector(0,0,170.);ReviewFocus=Way*5090.+FVector(0,0,1010.);
   }else{
    static const FVector From[]={{120,60,170},{-2050,90,170},{-2420,-160,170},{160,-1500,170},{-1210,-250,84},{-1330,-400,235}};
    static const FVector To[]={{-1100,0,960},{-1100,0,960},{-1340,-760,330},{-260,-5000,900},{-1500,-380,4},{-1441,-601,300}};
    ReviewEye=From[K-24];ReviewFocus=To[K-24];
   }
  }else{
   // Straight through the bags at a full run, seen from behind.
   ReviewImpact=false;Clean=false;Follow=true;
   const FVector Bag=BagSample*FVector(1.,1.,0.);
   if(N==Hold*Views){
    SetActorLocation(Bag+FVector(-290.,8.,108.),false,nullptr,ETeleportType::TeleportPhysics);
    ResetSource5();
    if(Controller)Controller->SetControlRotation(FRotator(-9.,0.,0.));
   }
   if(N>Hold*Views+12&&N<Hold*Views+60)AddMovementInput(FVector::ForwardVector);
   if(N%10==0)Report+=FString::Printf(TEXT("Bags9 frame %d at %.0f of %.0f speed %.0f shoved %d\n"),N,GetActorLocation().X,Bag.X,GetVelocity().Size2D(),Bags9.Num());
   if(N==Count-1)Check(GetActorLocation().X>Bag.X+150.&&Bags9.Num()>0,FString::Printf(TEXT("Runner went through the bags, %d pushed"),Bags9.Num()));
  }
 }else if(Reel42=="Alley10"){
  Duel8->Stage=EStage8::Fight;Duel8->Clock=0.f;Clean=true;R8.Puppet8=true;
  if(!N){
   R8.Place(FVector(-4700.,-100.,0.),180.,7);
   SetActorLocation({-4400.,300.,98.},false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
  }
  // From the avenue into the lane, then wall after wall. Mirrored for each yard.
  static const FVector From[]={{3260,420,165},{2700,4480,165},{3900,2960,165},{2620,2940,165},{2960,2560,165},{2390,2760,165},{2070,3560,165},{2250,4900,165}};
  static const FVector To[]={{3260,2300,330},{2011,4990,330},{4040,2011,270},{2400,2011,300},{2011,2760,280},{2420,5200,270},{2784,3860,265},{4400,4391,250}};
  const int32 K=FMath::Min(N/14,31),Yard=K/8,View=K%8;
  const FVector Side(Yard<2?-1.:1.,Yard%2?1.:-1.,1.);
  ReviewImpact=true;ReviewEye=From[View]*Side;ReviewFocus=To[View]*Side;
 }else if(Reel42=="Fall10"){
  // Building, tool, hit on its front (x, height, 1 = rear wall), lens and focus in facade space.
  struct FTake10 {FVector At;int32 Tool;FVector Hit;FVector Lens,Look;double Drift;};
  static const FTake10 Takes[]={
   {{1340,-880,0},1,{-130,820,0},{-2500,-1000,1750},{0,100,1650},0.},
   {{-1340,880,0},0,{60,690,0},{420,-700,640},{40,-10,760},-.35},
   {{-2300,-880,0},2,{90,1240,0},{620,-1350,150},{0,0,1650},0.},
   {{4220,880,0},3,{-60,760,0},{-1250,-1280,240},{60,-120,780},0.},
   {{2300,-880,0},1,{140,1000,1},{-1150,1420,300},{120,1131,1050},0.},
   {{880,-2520,0},0,{-70,650,0},{-900,-950,170},{0,0,1150},0.}};
  constexpr int32 Long10=190;
  int32 First10=0;FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),First10);
  const int32 Which=FMath::Min(First10+N/Long10,int32(UE_ARRAY_COUNT(Takes))-1),Tick=N%Long10;
  const auto& Take=Takes[Which];
  Duel8->Stage=EStage8::Fight;Duel8->Clock=0.f;Clean=true;R8.Puppet8=true;
  int32 Tower=INDEX_NONE;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,Take.At)<900.)Tower=I;
  if(Tower==INDEX_NONE){if(!Tick)Check(false,"Building of the take exists");}
  else{
   const auto& B=City[Tower];
   auto At10=[&](const FVector& L){return B.P+B.R.RotateVector(L);};
   if(!Tick){
    // Both stand far off, at the end of the cross street, for the whole film. A jump between takes would sweep them through falling slabs.
    if(!N){SetActorLocation(FVector(-120.,4700.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();R8.Place(FVector(160.,4700.,0.),0.,7);}
    Report+=FString::Printf(TEXT("Fall10 take %d section %d style %d height %.0f\n"),Which,Tower,B.ElevationStyle,B.H);
   }
   ReviewImpact=true;
   ReviewEye=At10(Take.Lens+FVector(Take.Drift*Tick,0,0));ReviewFocus=At10(Take.Look);
   if(Tick==14){
    const bool Back=Take.Hit.Z>0.;
    const FVector From=At10({Take.Hit.X,Back?2600.:-1500.,Take.Hit.Y+60.}),To=At10({Take.Hit.X,Back?600.:560.,Take.Hit.Y});
    FHitResult Hit10;
    FCollisionQueryParams Skip10(NAME_None,false,this);
    const bool Met=GetWorld()->LineTraceSingleByChannel(Hit10,From,To,ECC_Visibility,Skip10);
    const bool Taken=Met&&Strike(Hit10,(To-From).GetSafeNormal()*2600.,Take.Tool);
    Check(Taken&&B.Delay>=0.f,FString::Printf(TEXT("Take %d was hit at %s"),Which,*Hit10.ImpactPoint.ToCompactString()));
   }
   if(Tick==Long10-1){
    int32 Bars11=0;const FString Now11=Rods11(Bars11);Report+=Now11+TEXT("\n");
    Check(Bars11==0,FString::Printf(TEXT("Take %d leaves no bar in the air, %d found"),Which,Bars11));
    Check(B.Down&&Topples10&&!Topples10->Falling(Tower),FString::Printf(TEXT("Take %d came down, worst step %.2f ms (hit %.1f copy %.1f release %.1f crumble %.1f pose %.1f; signs %.1f slabs %.1f dust %.1f wall %.1f loose %.1f), loose parts %d, peak in flight %d"),
     Which,Topples10?Topples10->WorstMs:0.,Topples10?Topples10->PartMs[0]:0.,Topples10?Topples10->PartMs[1]:0.,Topples10?Topples10->PartMs[2]:0.,Topples10?Topples10->PartMs[3]:0.,Topples10?Topples10->PartMs[4]:0.,Topples10?Topples10->PartMs[5]:0.,Topples10?Topples10->PartMs[6]:0.,Topples10?Topples10->PartMs[7]:0.,Topples10?Topples10->PartMs[8]:0.,Topples10?Topples10->PartMs[9]:0.,Topples10?Topples10->Scatter.Laid:0,Topples10?Topples10->Scatter.Peak:0));
    if(Topples10){Topples10->WorstMs=0.;for(double& Worst10:Topples10->PartMs)Worst10=0.;}
   }
  }
 }else if(Reel42=="Smoke11"){
  // R11. One front comes down, then forty seconds of its smoke from the crossing.
  Duel8->Stage=EStage8::Fight;Duel8->Clock=0.f;Clean=true;R8.Puppet8=true;
  if(!N){SetActorLocation(FVector(-120.,4700.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();R8.Place(FVector(160.,4700.,0.),0.,7);}
  int32 Tower=INDEX_NONE;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,FVector(1340.,-880.,0.))<900.)Tower=I;
  if(Tower==INDEX_NONE){if(!N)Check(false,"Building of the take exists");}
  else{
   const auto& B=City[Tower];
   const double Slow=FMath::SmoothStep(150.,900.,double(N));
   ReviewImpact=true;ReviewEye=FVector(-1250.+260.*Slow,560.,175.);ReviewFocus=FVector(1180.,-900.,1150.+260.*Slow);
   if(N==10){
    const FVector From=B.P+B.R.RotateVector(FVector(-130.,-1500.,880.)),To=B.P+B.R.RotateVector(FVector(-130.,560.,820.));
    FHitResult Hit11;FCollisionQueryParams Skip11(NAME_None,false,this);
    Check(GetWorld()->LineTraceSingleByChannel(Hit11,From,To,ECC_Visibility,Skip11)&&Strike(Hit11,(To-From).GetSafeNormal()*2600.,1),"The front was hit");
   }
   if(N%60==0&&Pall11)Report+=FString::Printf(TEXT("Pall11 frame %d puffs %d peak %d released %d oldest %.1f s worst %.3f ms\n"),N,Pall11->Puffs.Num(),Pall11->Peak,Pall11->Released,Pall11->Longest,Pall11->WorstMs);
   if(N==Count-1){
    Check(Pall11&&Pall11->Longest>22.f&&Pall11->Peak>=12,FString::Printf(TEXT("Smoke stayed %.1f s, %d clouds at once"),Pall11?Pall11->Longest:0.f,Pall11?Pall11->Peak:0));
    int32 Bars11=0;const FString Now11=Rods11(Bars11);Report+=Now11+TEXT("\n");Check(Bars11==0,"No bar hangs in the air");
   }
  }
 }else if(Reel42=="Echo11"||Reel42=="Turns11"||Reel42=="Fate11"){
#include "EchoReview11.inl"
 }else if(Reel42=="Burial8"){
  if(!N){
   R8.Place(FVector(-1420.,-600.,0.),180.,7);
   R8.Puppet8=true;
   Equip(1);
  }
  R8.Wanted=FRotator(0.,170.,0.);
  if(Duel8->Stage==EStage8::Fight){
   const int32 Tick=int32(Duel8->Clock*30.f);
   if(Tick>18&&Tick<66){Charging=true;Power=FMath::Min(1.f,(Tick-18)/40.f);AimAt(FVector(-1240.,-877.,760.));} // Past the neighbour's sign, into the front above him.
   if(Tick>=66&&Charging)Throw();
  }
  if(N==Count-1){
   Check(R8.Buried&&Duel8->Wins[0]==1,"The front buried the opponent and scored the round");
   Check(Tape10&&Tape10->Done&&Tape10->Run>0.f,FString::Printf(TEXT("Kill cam %.2f of %.2f s, worst step %.2f ms"),Tape10?Tape10->Run:0.f,Tape10?Tape10->Total:0.f,Tape10?Tape10->WorstPlay:0.));
  }
 }else{
  // R9. Count what hangs, and catch a frame where the face is not drawn with the body.
  if(N%20==0){
   int32 Bad=0;
   const FString Found=Hanging9(Bad);
   UE_LOG(LogTemp,Display,TEXT("%s frame %d round %d stage %d"),*Found,N,Duel8->Round,int32(Duel8->Stage));
   Ledger9(N);
   int32 Bars11=0;const FString Rods=Rods11(Bars11);
   if(Bars11||N%200==0)UE_LOG(LogTemp,Display,TEXT("%s frame %d"),*Rods,N);
  }
  if(N>30&&R8.Body->GetLastRenderTimeOnScreen()>GetWorld()->GetTimeSeconds()-.05&&R8.Head->GetLastRenderTimeOnScreen()<GetWorld()->GetTimeSeconds()-.1)
   UE_LOG(LogTemp,Display,TEXT("Headless9 frame %d range %.0f at %s"),N,FVector::Dist(Eye,R8.Centre()),*R8.Centre().ToCompactString());
  if(Screen==EScreen::Results){
   if(++Hold8>110){Hold8=0;NextRound8();}
  }else if(Screen==EScreen::Run&&Duel8->Stage==EStage8::Fight&&!Crushed){
   Pilot8(Dt,N);
  }
  if(N%15==0)Report+=FString::Printf(TEXT("Duel8 %d stage %d clock %.2f me %s him %s speed %.0f ammo %d shots %d throws %d dodges %d hits %d/%d down %d score %d:%d crushed %d\n"),
   N,int(Duel8->Stage),Duel8->Clock,*GetActorLocation().ToCompactString(),*R8.Centre().ToCompactString(),R8.Speed().Size2D(),Ammo,Shots.Num(),
   R8.Throws,R8.Dodges,Duel8->Landed,Duel8->Taken,Towers,Duel8->Wins[0],Duel8->Wins[1],int(Crushed));
 }
}
