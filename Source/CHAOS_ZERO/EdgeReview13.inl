// R13, inside Reels13.cpp. Development only. Nobody leaves the street, whatever pushes. -ZeroOldEdge13 is the control.
//  -ZeroTake10=0  Both fighters at corners and long walls. Eight slabs that stand there at once with the fighter inside,
//                 then eight that come from the street and press the fighter against the wall. Every second time they jump.
//  -ZeroTake10=1  Alone, between the wall and each of the eight houses that stand in it, while the house comes down.
//  -ZeroTake10=2  The same without the safety net: whoever is hit dies there.
//  -ZeroTake10=4  As 1, but once the house is down the player looks for a way out as a person does.
//  -ZeroTake10=3  Alone, knocked down against the wall by a light panel, and up again on the street.
{
 static TWeakObjectPtr<AStaticMeshActor> Slabs13[2];
 static double Peak13=0.;
 static int32 Lost13=0,Dead13=0;
 int32 Kind13=0;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Kind13);
 const int32 Long13=Kind13==4?420:Kind13?260:70,Take=N/Long13,Mark=N%Long13;
 const double Ex=FEdge13::X,Ey=FEdge13::Y;
 if(!Edge13||!Rival8){if(!N)Check(false,"Edge and opponent are ready");}
 else if(!Kind13){
  static const FVector2D Spots[]={{1,1},{1,.5},{1,-1},{-.5,-1},{-1,-1},{-1,-.5},{-1,1},{.5,1}};
  if(!N){BeginMatch8(Seed);Follow=false;Rival8->Puppet8=true;Peak13=-1.e6;Lost13=0;}
  Duel8->Stage=EStage8::Fight;Duel8->Clock=FMath::Min(Duel8->Clock,5.f);Duel8->Quiet=0.f;Rival8->Puppet8=true;
  if(Take<16){
   const bool Press13=Take>=8;
   for(int32 Who=0;Who<2;++Who){
    const FVector2D Way=Spots[(Take+4*Who)%8];
    const FVector Push13=FVector(Way.X*double(FMath::Abs(Way.X)>.9),Way.Y*double(FMath::Abs(Way.Y)>.9),0.);
    const FVector Feet(Way.X*(FMath::Abs(Way.X)>.9?Ex-40.:Ex),Way.Y*(FMath::Abs(Way.Y)>.9?Ey-40.:Ey),0.);
    ACharacter* Body=Who?Rival8->Driver.Get():Source5.Get();
    if(Mark==0){
     if(Who)Rival8->Place(Feet,0.,7);
     else{SetActorLocation(Feet+FVector(0.,0.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();Look=FRotator(-6.,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),0.);}
     Edge13->Forget();
    }
    if(Mark==20){
     // Its near edge is six metres inside, its far edge a little behind the wall: the short way out is outwards.
     const double Thick13=Press13?300.:860.;
     const FVector Size(FMath::Abs(Way.X)>.9?Thick13:1500.,FMath::Abs(Way.Y)>.9?Thick13:1500.,900.);
     const FVector At=Press13?FVector(Feet.X,Feet.Y,470.)-Push13*(150.+80.):FVector(Way.X*(FMath::Abs(Way.X)>.9?Ex+230.-430.:Ex),Way.Y*(FMath::Abs(Way.Y)>.9?Ey+200.-430.:Ey),470.);
     auto* Cube=MeshFor("Cube");
     if(auto* Slab=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator)){
      auto* C=Slab->GetStaticMeshComponent();
      C->SetMobility(EComponentMobility::Movable);
      C->SetStaticMesh(Cube);C->SetMaterial(0,Mat("Concrete"));
      C->SetWorldScale3D(Size/(2.*Cube->GetBounds().BoxExtent).ComponentMax(FVector(1.)));
      C->SetCollisionProfileName("BlockAllDynamic");
      Slabs13[Who]=Slab;
     }
    }
    // A person in a tight place pushes, and the engine only resolves the overlap of a body that moves.
    if(Press13&&Mark>20&&Mark<=62&&Slabs13[Who].IsValid())Slabs13[Who]->SetActorLocation(Slabs13[Who]->GetActorLocation()+Push13*13.);
    if(Take%2&&Mark>20){if(Mark%12==4)Body->Jump();if(Mark%12==8)Body->StopJumping();}
    if(Mark>20)Body->AddMovementInput(FVector(Way,0.).GetSafeNormal());
    if(Mark>20)Peak13=FMath::Max(Peak13,FEdge13::Beyond(Body->GetActorLocation()));
    if(Mark==Long13-1){
     const FVector P=Body->GetActorLocation();
     FCollisionQueryParams Skip(NAME_None,false,this);Skip.AddIgnoredActor(Body);Skip.AddIgnoredActor(Source5.Get());Skip.AddIgnoredActor(Rival8->Driver.Get());Skip.AddIgnoredActor(Rival8.Get());
     const bool Shut=GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(27.f,80.f),Skip);
     const bool Good=FEdge13::Beyond(P)<-20.&&P.Z>80.&&!Shut;
     if(!Good)++Lost13;
     Check(Good,FString::Printf(TEXT("Slab %d side %d: at %s, %.0f cm past the wall, %s"),Take,Who,*P.ToCompactString(),FEdge13::Beyond(P),Shut?TEXT("stuck in the slab"):TEXT("free")));
     if(Slabs13[Who].IsValid())Slabs13[Who]->Destroy();
    }
   }
  }
 }else if(Kind13==3){
  static const FVector2D Spots[]={{1,.5},{1,1},{-.5,-1},{1,-1},{-1,-.5},{-1,-1},{.5,1},{-1,1}};
  if(!N){Peak13=-1.e6;Lost13=0;}
  if(Take<8){
   const FVector2D Way=Spots[Take];
   const FVector Push13(FMath::Abs(Way.X)>.9?Way.X:0.,FMath::Abs(Way.Y)>.9?Way.Y:0.,0.);
   const FVector Aim13=Push13.GetSafeNormal();
   if(Mark==0){
    Start(Seed+Take);Follow=false;SafetyProbe=false;
    const double Gap13=Take%2?45.:75.;
    FVector P(Way.X*(FMath::Abs(Way.X)>.9?Ex-Gap13:Ex),Way.Y*(FMath::Abs(Way.Y)>.9?Ey-Gap13:Ey),97.);
    // The first free place along the wall, towards its middle.
    FCollisionQueryParams Skip(NAME_None,false,this);Skip.AddIgnoredActor(Source5.Get());
    const FVector Along13=FMath::Abs(Way.X)>.9?FVector(0.,-FMath::Sign(Way.Y),0.):FVector(-FMath::Sign(Way.X),0.,0.);
    for(int32 K=0;K<90&&GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34.f,88.f),Skip);++K)P+=Along13*10.;
    SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();Edge13->Forget();
    // Hit from behind, from the front and from both sides.
    Look=FRotator(-4.,Aim13.Rotation().Yaw+90.*(Take%4),0.);
   }
   if(Controller)Controller->SetControlRotation(Look);
   if(Mark==24){
    const FVector At=GetActorLocation()-Aim13*70.+FVector(0.,0.,38.);
    if(auto* Panel13=GetWorld()->SpawnActor<AStaticMeshActor>(At,Aim13.Rotation())){
     auto* Cube=MeshFor("Cube");
     auto* C=Panel13->GetStaticMeshComponent();
     C->SetMobility(EComponentMobility::Movable);
     C->SetStaticMesh(Cube);C->SetMaterial(0,Mat("Concrete"));
     C->SetWorldScale3D(FVector(20.,90.,60.)/(2.*Cube->GetBounds().BoxExtent).ComponentMax(FVector(1.)));
     C->SetCollisionProfileName("PhysicsActor");C->SetSimulatePhysics(true);
     C->SetPhysicsLinearVelocity(Aim13*900.);
     Slabs13[0]=Panel13;
     Crush(GetActorLocation()-Aim13*30.+FVector(0.,0.,38.),Aim13*900.,-Aim13,C);
     Check(Crushed&&Finale5.Nonlethal,FString::Printf(TEXT("Fall %d can be survived"),Take));
    }
   }
   const FVector Hip13=NativeBody?NativeBody->GetBoneLocation(TEXT("pelvis")):GetActorLocation();
   const FVector P=GetActorLocation();
   Peak13=FMath::Max(Peak13,FEdge13::Beyond(P));
   if(Mark%20==0)Report+=FString::Printf(TEXT("Edge13 %d take %d at %s hip %s past %.0f hip past %.0f lens %.0f rising %d down %d\n"),N,Take,*P.ToCompactString(),*Hip13.ToCompactString(),
     FEdge13::Beyond(P),FEdge13::Beyond(Hip13),FEdge13::Beyond(Eye),int(Finale5.Recovering),int(Crushed));
   if(Mark==Long13-1){
    const bool Good=!Crushed&&FEdge13::Beyond(P)<-20.&&P.Z>80.;
    if(!Good)++Lost13;
    Check(Good,FString::Printf(TEXT("Fall %d: at %s, %.0f cm past the wall, %s"),Take,*P.ToCompactString(),FEdge13::Beyond(P),Crushed?TEXT("still down"):TEXT("on their feet")));
    if(Slabs13[0].IsValid())Slabs13[0]->Destroy();
   }
  }
 }else{
  TArray<int32,TInlineAllocator<8>> Houses13;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FMath::Max(FMath::Abs(City[I].P.X),FMath::Abs(City[I].P.Y))>5000.)Houses13.Add(I);
  if(!N){Peak13=-1.e6;Lost13=Dead13=0;Check(Houses13.Num()==8,FString::Printf(TEXT("%d houses stand in the wall"),Houses13.Num()));}
  if(Houses13.IsValidIndex(Take)){
   const auto& B=City[Houses13[Take]];
   const bool AlongX=FMath::Abs(B.P.X)>5000.;
   const FVector Out=AlongX?FVector(FMath::Sign(B.P.X),0.,0.):FVector(0.,FMath::Sign(B.P.Y),0.);
   const FVector Into=B.R.RotateVector(FVector(0.,1.,0.));
   if(Mark==0){
    Start(Seed+Take);Follow=false;SafetyProbe=Kind13!=2;
    FVector P=B.P-Into*70.;
    (AlongX?P.X:P.Y)=(AlongX?Ex:Ey)*(AlongX?Out.X:Out.Y);
    P-=Out*42.;P.Z=97.;
    // The first free place in front of the house, still between it and the wall.
    FCollisionQueryParams Skip(NAME_None,false,this);Skip.AddIgnoredActor(Source5.Get());if(Rival8->Driver)Skip.AddIgnoredActor(Rival8->Driver.Get());Skip.AddIgnoredActor(Rival8.Get());
    for(int32 K=0;K<60&&GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34.f,88.f),Skip);++K)P-=Into*10.;
    SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();Edge13->Forget();
    Look=FRotator(-3.,(-Out-.7*Into).Rotation().Yaw,0.);
   }
   if(Mark==12)QueueSection(Houses13[Take],0.f);
   static FVector Pocket13,Last13;
   static int32 Turn13=0;
   if(Mark<=150)Pocket13=Last13=GetActorLocation(),Turn13=0;
   if(Kind13==4&&Mark>150&&!Crushed){
    // To the street, and another way every time that does not lead on.
    if(Mark%24==0){if(FVector::Dist2D(GetActorLocation(),Last13)<60.)++Turn13;Last13=GetActorLocation();}
    const FVector Way13=(-Out).RotateAngleAxis((Turn13%2?1.:-1.)*45.*((Turn13%8+1)/2),FVector::UpVector);
    AddMovementInput(Way13);if(Mark%37==0)Jump();
    Look=FRotator(-3.,Way13.Rotation().Yaw,0.);
   }else if(Mark>12&&!Crushed){AddMovementInput(Out+.35*Into);if(Mark%47==0)Jump();}
   if(Controller)Controller->SetControlRotation(Look);
   const FVector P=Crushed&&NativeBody?NativeBody->GetBoneLocation(TEXT("pelvis")):GetActorLocation();
   const double Past=FEdge13::Beyond(P);
   Peak13=FMath::Max(Peak13,Past);
   if(Mark%20==0)Report+=FString::Printf(TEXT("Edge13 %d take %d at %s past %.0f lens %.0f kept %d freed %d dug %d down %d\n"),N,Take,*P.ToCompactString(),Past,FEdge13::Beyond(Eye),Edge13->Who[0].Kept,Edge13->Who[0].Freed,Edge13->Who[0].Dug,int(Crushed));
   if(Mark==Long13-1){
    Dead13+=int(Crushed);
    const bool Good=Past<(Crushed?0.:-20.)&&P.Z>(Crushed?-5.:80.);
    if(!Good)++Lost13;
    Check(Good&&B.Down,FString::Printf(TEXT("House %d: at %s, %.0f cm past the wall, %s"),Take,*P.ToCompactString(),Past,Crushed?TEXT("down"):TEXT("on their feet")));
    if(Kind13==4&&!Crushed){const double Way13=FVector::Dist2D(P,Pocket13);Check(Way13>300.,FString::Printf(TEXT("House %d: found a way out of the rubble, %.0f cm"),Take,Way13));}
   }
  }
 }
 if(N==Count-1&&Edge13){
  Check(Peak13<0.,FString::Printf(TEXT("Nobody was behind the wall: furthest %.0f cm, lost %d, down %d"),Peak13,Lost13,Dead13));
  Check(Edge13->Lens<0.,FString::Printf(TEXT("The lens stayed on the street, furthest %.0f cm"),Edge13->Lens));
  Report+=FString::Printf(TEXT("Edge13 kept %d/%d freed %d/%d dug %d/%d\n"),Edge13->Who[0].Kept,Edge13->Who[1].Kept,Edge13->Who[0].Freed,Edge13->Who[1].Freed,Edge13->Who[0].Dug,Edge13->Who[1].Dug);
 }
}
