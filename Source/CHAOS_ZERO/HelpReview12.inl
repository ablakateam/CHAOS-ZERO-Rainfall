// R12 films for the help, inside DuelReview8.inl. Development only. Scripts/Help12.py cuts them.
//  -ZeroPlace10= the film, -ZeroTake10= the camera.
//  0 The goal: a stone, the front, AXIOM under it. Camera 0 behind Nova, 1 across the street.
//  1 Every control once, with real keys.
//  2 Out of the zone: Nova runs along the wall, AXIOM straight away. Camera 0 across the street, 1 the game's own.
//  3 A front from the yard behind it.
//  4 The building takes the bridge over the street along.
//  5 Solo: the camera flies after a stone (key C has no effect against AXIOM).
{
 static int32 Film12=0,View12=0,Tower12=INDEX_NONE;
 static FVector Aim12=FVector::ZeroVector;
 if(!N){
  Film12=View12=0;Tower12=INDEX_NONE;
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  FParse::Value(FCommandLine::Get(),TEXT("ZeroPlace10="),Film12);FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),View12);
  if(Film12==5){Free=true;Start(2099);}else BeginMatch8(Seed);
  Follow=Film12==5;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,Film12==3?FVector(2300.,-880.,0.):FVector(-1340.,-880.,0.))<900.)Tower12=I;
  Check(Tower12!=INDEX_NONE&&(Film12==5||Rival8&&Duel8),"Building and opponent of the take exist");
 }
 if(Film12==5&&City.IsValidIndex(Tower12)){
  // The front of the building across the avenue, a long arc.
  Clean=true;
  const auto& B=City[Tower12];
  const FVector Mark12=B.P+B.R.RotateVector(FVector(-60.,0.,820.));
  if(!N){
   SetActorLocation(FVector(-3150.,330.,97.),false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
   Look=(Mark12-GetActorLocation()).Rotation();Equip(0);
  }
  if(TotalShots==0||N<56){
   const double Time12=FVector::Dist(Mark12,GetActorLocation()+FVector(0.,0.,58.))/2230.;
   AimAt(Mark12+FVector(0.,0.,.5*1110.*Time12*Time12+20.));
   if(Controller)Controller->SetControlRotation(Look);
  }
  if(N>=18&&N<52){Charging=true;Power=FMath::Min(1.f,(N-18)/30.f);}
  if(N==52&&Charging){Power=1.f;Throw();}
  if(N%15==0)Report+=FString::Printf(TEXT("Help12 film 5 frame %d me %s shots %d flight frames %d down %d\n"),N,*GetActorLocation().ToCompactString(),TotalShots,FlightFrames,int(City[Tower12].Down));
  if(N==Count-1)Check(FlightFrames>8,"The camera flew after the stone");
 }else if(City.IsValidIndex(Tower12)&&Rival8&&Duel8){
  auto& R8=*Rival8;
  const auto& B=City[Tower12];
  const auto At12=[&](const FVector& L){return B.P+B.R.RotateVector(L);};
  const auto Put=[&](const FVector& P,float Yaw){
   SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
   Look=FRotator(0.,Yaw,0.);
   if(Controller)Controller->SetControlRotation(Look);
  };
  const auto Knock12=[&]{
   // The bridge hangs in front of a third of this front.
   bool Struck12=false;
   for(double A12:{-60.,-260.,260.,-380.,380.})for(double Z12:{840.,700.,1000.,620.}){
    if(Struck12)break;
    FHitResult Hit12;FCollisionQueryParams Skip12(NAME_None,false,this);
    const FVector From=At12({A12,-330.,Z12+40.}),To=At12({A12,560.,Z12});
    if(!GetWorld()->LineTraceSingleByChannel(Hit12,From,To,ECC_Visibility,Skip12))continue;
    const auto* Whose12=Owners.Find(Hit12.GetComponent());
    if(Whose12&&*Whose12==Tower12)Struck12=Strike(Hit12,(To-From).GetSafeNormal()*2600.,1);
   }
   Check(Struck12,"The front was hit");
  };
  R8.Puppet8=true;
  if(Duel8->Stage==EStage8::Count)Duel8->Stage=EStage8::Fight;
  if(Duel8->Stage==EStage8::Fight)Duel8->Clock=FMath::Min(Duel8->Clock,5.f);
  if(Film12==0){
   Clean=true;
   if(!N){
    // Lamp posts, signs and wires stand in the way of an arc. Take the place from which it is free.
    FCollisionQueryParams Skip12(NAME_None,false,this);
    double Best12=1.e9;
    int32 Tried12=0;FString Stops12;
    FVector Stand12(-2120.,-170.,97.);
    for(double Z12:{640.,760.,900.,1040.})for(double A12:{-60.,-220.,120.,260.}){
     const FVector Goal12=At12({A12,0.,Z12});
     for(double Y12=-60.;Y12<=420.;Y12+=80.)for(double X12=-2400.;X12<=-300.;X12+=90.){
      const FVector P12(X12,Y12,97.),Hand12=P12+FVector(0.,0.,58.);
      const double Cost12=FMath::Abs(FVector::Dist(P12,Goal12)-1150.)+.3*FMath::Abs(X12+1500.)+.4*FMath::Abs(Z12-700.);
      if(Cost12>=Best12)continue;
      ++Tried12;
      const double Flight12=FVector::Dist(Hand12,Goal12)/2230.;
      const FVector Go12=(Goal12-Hand12)/Flight12+FVector(0.,0.,.5*1110.*Flight12);
      FVector Last12=Hand12+Go12*.03;
      bool Free12=!GetWorld()->OverlapAnyTestByChannel(P12+FVector(0.,0.,12.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(40.f,86.f),Skip12);
      for(int32 K12=1;K12<=20&&Free12;++K12){
       const double T12=Flight12*1.06*K12/20.;
       const FVector Next12=Hand12+Go12*T12-FVector(0.,0.,.5*1110.*T12*T12);
       FHitResult Hit12;
       if(GetWorld()->SweepSingleByChannel(Hit12,Last12,Next12,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(14.f),Skip12)){
        const auto* Whose12=Owners.Find(Hit12.GetComponent());
        Free12=Whose12&&*Whose12==Tower12&&FVector::Dist(Hit12.ImpactPoint,Goal12)<420.;
        if(!Free12&&Tried12%40==1)Stops12+=TEXT(" ")+GetNameSafe(Hit12.GetComponent());
        break;
       }
       Last12=Next12;
      }
      if(Free12){Best12=Cost12;Stand12=P12;Aim12=Goal12;}
     }
    }
    Check(Best12<1.e8,FString::Printf(TEXT("A place with a free line to the front, %d tried"),Tried12));
    Report+=FString::Printf(TEXT("Help12 stands at %s for %s, stopped by%s\n"),*Stand12.ToCompactString(),*Aim12.ToCompactString(),*Stops12.Left(400));
    Put(Stand12,(Aim12-Stand12).Rotation().Yaw);
    R8.Place(FVector(-1420.,-590.,0.),165.,7);
   }
   R8.Wanted=FRotator(0.,(GetActorLocation()-R8.Centre()).Rotation().Yaw,0.);
   const FVector Mark12=Aim12,Me12=GetActorLocation();
   const double Far12=FVector::Dist(Mark12,Me12+FVector(0.,0.,58.)),Time12=Far12/2230.;
   if(!R8.Buried&&!Crushed){
    if(N<56)AimAt(Mark12+FVector(0.,0.,.5*1110.*Time12*Time12+20.));
    if(Controller)Controller->SetControlRotation(Look);
    if(N>=18&&N<52){Charging=true;Power=FMath::Min(1.f,(N-18)/30.f);}
    if(N==52&&Charging){Power=1.f;Throw();}
   }
   ReviewImpact=!R8.Buried;
   const double Drift=double(N);
   const FVector On12=(Mark12-Me12).GetSafeNormal2D(),Side12=FVector::CrossProduct(FVector::UpVector,On12);
   if(View12==0){ReviewEye=Me12-On12*(330.-.45*Drift)+Side12*170.+FVector(0.,0.,62.);ReviewFocus=Me12+On12*520.+FVector(0.,0.,235.);}
   else{const FVector Him12(-1420.,-590.,0.);ReviewEye=Him12-On12*(1020.-.5*Drift)-Side12*470.+FVector(0.,0.,150.);ReviewFocus=Him12+FVector(0.,0.,350.);}
   if(N==Count-1)Check(R8.Buried&&City[Tower12].Down,"The front came down on AXIOM");
  }else if(Film12==1){
#if UE_BUILD_DEVELOPMENT
   const auto Key12=[&](FKey K,bool Pressed){
    PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Pressed?IE_Pressed:IE_Released,Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
   };
   const auto Slide12=[&](double X,double Y){
    if(X!=0.)PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,float(X),Dt,1,FPlatformTime::Cycles64()));
    if(Y!=0.)PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseY,float(Y),Dt,1,FPlatformTime::Cycles64()));
   };
   // Frame, key, down. The acts begin at the frames in Scripts/Help12.py.
   struct FPress {int32 At;FKey Key;bool Down;};
   static const FPress Presses[]={
    {4,EKeys::W,true},{20,EKeys::W,false},{20,EKeys::D,true},{34,EKeys::D,false},{34,EKeys::S,true},{48,EKeys::S,false},{48,EKeys::A,true},{62,EKeys::A,false},
    {70,EKeys::W,true},{70,EKeys::LeftShift,true},{122,EKeys::W,false},{122,EKeys::LeftShift,false},
    {130,EKeys::W,true},{140,EKeys::SpaceBar,true},{150,EKeys::SpaceBar,false},{176,EKeys::W,false},
    {262,EKeys::LeftMouseButton,true},{300,EKeys::LeftMouseButton,false}, // The aim act is 190 to 255.
    {420,EKeys::RightMouseButton,true},{470,EKeys::RightMouseButton,false},
    {484,EKeys::One,true},{488,EKeys::One,false},{500,EKeys::Two,true},{504,EKeys::Two,false},{518,EKeys::Three,true},{522,EKeys::Three,false},{536,EKeys::Four,true},{540,EKeys::Four,false},
    {564,EKeys::Tab,true},{612,EKeys::Tab,false},
    {634,EKeys::V,true},{638,EKeys::V,false},{672,EKeys::V,true},{676,EKeys::V,false},
    {704,EKeys::C,true},{708,EKeys::C,false},{712,EKeys::LeftMouseButton,true},{752,EKeys::LeftMouseButton,false},{820,EKeys::C,true},{824,EKeys::C,false},
    {850,EKeys::LeftAlt,true},{910,EKeys::LeftAlt,false},
    {930,EKeys::H,true},{934,EKeys::H,false},{964,EKeys::H,true},{968,EKeys::H,false},
    {990,EKeys::R,true},{994,EKeys::R,false},{1024,EKeys::N,true},{1028,EKeys::N,false},
    {1068,EKeys::Escape,true},{1072,EKeys::Escape,false},{1104,EKeys::Escape,true},{1108,EKeys::Escape,false},
    {1126,EKeys::Escape,true},{1130,EKeys::Escape,false},{1146,EKeys::M,true},{1150,EKeys::M,false},{1172,EKeys::M,true},{1176,EKeys::M,false}};
   if(!N){Put(FVector(-3300.,-40.,97.),0.f);R8.Place(FVector(-300.,140.,0.),180.,7);}
   for(const auto& P:Presses)if(P.At==N)Key12(P.Key,P.Down);
   Duel8->Quiet=0.f; // The city keeps still for this one.
   if(N>=190&&N<255){const double U=(N-190)/65.;Slide12(210.*FMath::Cos(U*2.*PI),64.*FMath::Sin(U*2.*PI)+1.2);}
   if(N>=256&&N<300){
    // A front far down the street, so that the city leaves her alone for the rest of the film.
    static FVector Far12=FVector::ZeroVector;
    if(N==256){
     double Best12=1.e9;
     for(const auto& Q12:City)if(Q12.Type==EBlockType::Tower&&Q12.P.Y<0.)if(const double Off12=FMath::Abs(Q12.P.X-GetActorLocation().X-2500.);Off12<Best12){Best12=Off12;Far12=Q12.P+Q12.R.RotateVector(FVector(0.,-300.,0.));}
     Far12.Z=560.;
    }
    const double Fly12=FVector::Dist(Far12,Eye)/2230.;
    Look=FMath::RInterpTo(Look,(Far12+FVector(0.,0.,.5*1110.*Fly12*Fly12)-Eye).Rotation(),Dt,6.f);
   }
   if(N>=575&&N<600)Slide12(6.,-6.);
   if(N>=640&&N<672)Slide12(N<656?70.:-70.,0.);
   if(N>=708&&N<752)Look=FMath::RInterpTo(Look,FRotator(9.,3.,0.),Dt,5.f);
   if(N>=852&&N<910)Slide12(260.,0.);
   Controls(Dt);
   if(N==Count-1)Check(TotalShots>=0&&Duel8->Wins[0]+Duel8->Wins[1]==0&&Screen==EScreen::Pause,"All keys were pressed, nobody fell");
#endif
  }else if(Film12==2){
   Clean=View12==0;
   if(!N){Put(At12({-40.,-430.,97.}),B.R.Yaw);R8.Place(At12({-260.,-520.,0.}),B.R.Yaw-90.,7);}
   if(N==26)Knock12();
   if(N>=40&&!Crushed){
    const FVector Along=B.R.RotateVector(FVector(1.,0.,0.));
    const bool Out=B.R.UnrotateVector(GetActorLocation()-B.P).X>1500.;
    Look=FMath::RInterpTo(Look,FRotator(View12==1?4.:0.,Along.Rotation().Yaw,0.),Dt,6.f);
    URunnerBridge5::Input(*this,Out?FVector::ZeroVector:Along,2);
    if(!R8.Buried&&N>=112){R8.Gait=2;R8.Wanted=B.R.RotateVector(FVector(0.,-1.,0.)).Rotation();R8.Driver->AddMovementInput(B.R.RotateVector(FVector(.05,-1.,0.)));}
   }
   // From further down the street: she comes towards the lens, the front comes down behind her.
   ReviewImpact=View12==0;
   ReviewEye=At12({1780.,-790.,150.});ReviewFocus=At12({200.,-520.,330.});
   if(N==Count-1)Check(!Crushed&&R8.Buried&&City[Tower12].Down,"Nova got out sideways, AXIOM did not");
  }else if(Film12==4){
   Clean=true;
   if(!N){Put(FVector(-2100.,230.,97.),-42.f);R8.Place(FVector(-4700.,-100.,0.),0.,7);}
   Look=(At12({0.,-60.,900.})-GetActorLocation()).Rotation();
   if(N==26)Knock12();
   ReviewImpact=true;
   ReviewEye=FVector(-3050.+.5*N,210.,165.);ReviewFocus=FVector(-1180.,-280.,700.);
   if(N==Count-1){
    const auto* Bridge12=City.FindByPredicate([](const FBlockSection& Q){return Q.Type==EBlockType::Span&&FMath::Abs(Q.P.X+1100.)<9.;});
    Check(!Crushed&&City[Tower12].Down&&Bridge12&&Bridge12->Down,"The bridge came down with the building");
    int32 Free12=0;const FString Now12=Hanging9(Free12);
    Report+=Now12+TEXT("\n");
    Check(Now12.Contains(TEXT("perched 0 ")),"Nothing of the bridge stays on a wall");
   }
  }else{
   Clean=true;
   if(!N){Put(FVector(2330.,-3480.,97.),90.f);R8.Place(FVector(-4700.,-100.,0.),180.,7);}
   Look=(At12({0.,560.,1300.})-GetActorLocation()).Rotation();
   if(N==26)Knock12();
   ReviewImpact=true;
   ReviewEye=FVector(2560.-.25*N,-4600.,165.);ReviewFocus=FVector(2380.,-2011.,650.);
   if(N==Count-1)Check(!Crushed,"The yard behind stayed clear");
  }
  if(N%15==0)Report+=FString::Printf(TEXT("Help12 film %d frame %d stage %d me %s him %s crushed %d buried %d down %d screen %d look %s\n"),Film12,N,int(Duel8->Stage),
   *GetActorLocation().ToCompactString(),*R8.Centre().ToCompactString(),int(Crushed),int(R8.Buried),Towers,int(Screen),*Look.ToCompactString());
 }
}
