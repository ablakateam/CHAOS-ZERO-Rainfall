// R13, inside Reels13.cpp. Development only. Pictures for the release page and the installer, from the running game.
//  -ZeroTake10=0  From behind: Nova with the bow drawn, the front comes down ahead of her.
//  -ZeroTake10=1  From the front: she walks away from it.
//  -ZeroTake10=2  Over her shoulder: he draws at her, and the front comes down behind him.
//  -ZeroTake10=3  From the front, close and low, the stone in her hand.
{
 int32 Kind13=0;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Kind13);
 static int32 Tower13=INDEX_NONE;
 if(!N){
  FParse::Value(FCommandLine::Get(),TEXT("ZeroSeed8="),Seed);
  BeginMatch8(Seed);Follow=false;Tower13=INDEX_NONE;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,FVector(-1340.,-880.,0.))<900.)Tower13=I;
  Check(Tower13!=INDEX_NONE&&Rival8&&Duel8,"Building and opponent of the picture exist");
 }
 if(City.IsValidIndex(Tower13)&&Rival8&&Duel8){
  auto& R8=*Rival8;
  Clean=true;SafetyProbe=true;R8.Puppet8=true;
  Duel8->Stage=EStage8::Fight;Duel8->Clock=FMath::Min(Duel8->Clock,5.f);Duel8->Quiet=0.f;
  const auto Put=[&](const FVector& P,float Yaw){
   SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);ResetSource5();
   Look=FRotator(0.,Yaw,0.);
   if(Controller)Controller->SetControlRotation(Look);
  };
  const FVector Start13[]={{-2700.,60.,97.},{-2050.,20.,97.},{-2500.,150.,97.},{-2750.,60.,97.}};
  const FVector P0=Start13[FMath::Clamp(Kind13,0,3)];
  if(!N){
   Put(P0,Kind13==0?-14.f:Kind13==2?0.f:180.f);
   R8.Place(Kind13==2?FVector(-1880.,165.,0.):FVector(3600.,-100.,0.),180.,7);
   Equip(Kind13==0?1:0);if(Kind13==2)R8.Select(2);
  }
  if(N==40&&Kind13!=2)QueueSection(Tower13,0.f);
  if(N==70&&Kind13==2)QueueSection(Tower13,0.f);
  if(Kind13==0&&N>=20){Charging=true;Power=FMath::Min(1.f,(N-20)/30.f);Look=FMath::RInterpTo(Look,FRotator(16.,-16.,0.),Dt,5.f);}
  if(Kind13==1&&N>=14)URunnerBridge5::Input(*this,FVector(-1.,.03,0.),0);
  if(Kind13==2){
   if(N>=20){Charging=true;Power=FMath::Min(1.f,(N-20)/30.f);}
   if(N>=26){R8.Charging=true;R8.Power=FMath::Min(1.f,(N-26)/30.f);R8.AimPoint=GetActorLocation()+FVector(0.,0.,20.);}
   Look=(R8.Chest()-GetActorLocation()).Rotation();R8.Wanted=FRotator(0.,180.,0.);
  }
  if(Controller)Controller->SetControlRotation(Look);
  const FVector Me=GetActorLocation();
  ReviewImpact=true;
  if(Kind13==0){ReviewEye=Me+FVector(-250.,95.,-12.);ReviewFocus=Me+FVector(500.,-95.,150.);}
  else if(Kind13==1){ReviewEye=FVector(-2720.,130.,70.);ReviewFocus=FVector(-1700.,-150.,330.);}
  else if(Kind13==2){ReviewEye=FVector(-2712.,222.,128.);ReviewFocus=FVector(-1880.,10.,172.);}
  else{ReviewEye=Me+FVector(-205.,-62.,-22.);ReviewFocus=Me+FVector(300.,-20.,118.);}
  if(N%30==0)Report+=FString::Printf(TEXT("Press13 take %d frame %d me %s him %s down %d\n"),Kind13,N,*Me.ToCompactString(),*R8.Centre().ToCompactString(),int(City[Tower13].Down));
  if(N==Count-1)Check(City[Tower13].Down&&!Crushed,"The building came down behind the picture");
 }
}
