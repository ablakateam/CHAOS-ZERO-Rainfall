// R11 films of ECHO, inside DuelReview8.inl. Development only.
//  Echo11   The scripted player and the live opponent through all three turns.
//  Fate11   The player buries themself, sees it as a premonition, and on the next turn stays away.
//  Turns11  Twenty matches in one process with short turns (-ZeroEcho11=2-2-2), most of them broken off.
{
 auto& E=*Echo11;
 static int32 Was11=0,Match11=0,Parts11=0,Street11=0;
 static double Held11=0.;
 if(!N){Was11=Match11=Parts11=Street11=0;Held11=0.;}
 if(E.Turn!=Was11){
  // The new turn begins with the street put back and one shadow each.
  Was11=E.Turn;
  Check(E.Count(*this)==E.Census,FString::Printf(TEXT("Turn %d starts on the same street, restored in %.1f ms"),E.Turn+1,E.RestoreMs));
  Check(!Crushed&&Masonry.IsEmpty()&&Shots.IsEmpty()&&FVector::Dist2D(GetActorLocation(),Home)<4.&&Ammo==FDuel8::Magazine&&Rival8->Alive(),"Both fighters stand at the start");
  Check(E.Past[0].Times.Num()>20&&E.Past[1].Times.Num()>20,FString::Printf(TEXT("Tapes %d and %d samples, throws %d and %d"),E.Past[0].Times.Num(),E.Past[1].Times.Num(),E.Past[0].Acts.Num(),E.Past[1].Acts.Num()));
 }
 if(Reel42=="Turns11"){
  // -ZeroTurnsOff11 is the control: the same restarts of a plain duel.
  static const bool Off11=FParse::Param(FCommandLine::Get(),TEXT("ZeroTurnsOff11"));
  constexpr int32 Matches=20;
  if(Off11)E.On=false;
  // Then the title and a solo round. The match is gone from here on.
  if(N==Count-40){Enter(EScreen::Title);Check(!E.On&&!E.Turning(),"The title is free of ECHO");}
  if(N==Count-30){Free=false;Start(2099);}
  if(N==Count-2)Check(Match11==Matches&&!Versus8&&!E.On&&!E.Ghosts[0].Shown&&!E.Ghosts[1].Shown,FString::Printf(TEXT("%d matches, and solo has no shadows"),Match11));
  if(N>=Count-40||!Duel8){}
  else if(Match11<Matches&&Duel8->Stage==EStage8::Count&&Duel8->Age>.12f&&(E.Census||Off11)){
   CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
   int32 Parts=0;
   for(TObjectIterator<UPrimitiveComponent> It;It;++It)if(IsValid(*It)&&It->GetWorld()==GetWorld()&&It->IsRegistered())++Parts;
   const double Held=FPlatformMemory::GetStats().UsedPhysical/1048576.;
   if(!Match11){Street11=E.Census;}
   if(Match11==2){Parts11=Parts;Held11=Held;}
   Report+=FString::Printf(TEXT("Turns11 match %d frame %d parts %d objects %d memory %.0f MB street %d\n"),Match11+1,N,Parts,GUObjectArray.GetObjectArrayNumMinusAvailable(),Held,E.Census);
   Check(E.On!=Off11&&E.Turn==0&&E.Census==Street11&&!E.Past[0].Times.Num()&&!E.Past[1].Times.Num()&&!E.Ghosts[0].Shown&&!E.Ghosts[1].Shown&&!E.Fate[0].Set&&!E.Fate[1].Set,FString::Printf(TEXT("Match %d starts clean"),Match11+1));
   if(Match11==Matches-1)Check(Parts<=Parts11+60&&Held<Held11+350.,FString::Printf(TEXT("Nothing piles up: parts %d to %d, memory %.0f to %.0f MB"),Parts11,Parts,Held11,Held));
   ++Match11;
   Duel8->Stage=EStage8::Fight;Duel8->Clock=0.f;
  }else if(Duel8->Stage==EStage8::Fight&&!Crushed){
   const float When=Duel8->Clock;
   URunnerBridge5::Input(*this,FVector(.6,FMath::Sin(When*3.f),0.).GetSafeNormal(),1);
   if(When>.2f&&When<.7f&&!Charging&&TotalShots==0){Charging=true;Power=.3f;Look=FRotator(6.,0.,0.);}
   else if(When>=.7f&&Charging)Throw();
   // One match in seven is played to its end.
   if(Off11?When>2.6f:E.Turn==1&&When>.8f&&Match11%7!=1){Was11=0;BeginMatch8(Seed);}
  }else if(Duel8->Stage==EStage8::Closed&&Duel8->Age>.4f&&Match11<Matches){
   Check(E.Turn==FEcho11::Turns-1&&E.Turned==2&&Duel8->Winner==INDEX_NONE,FString::Printf(TEXT("Match %d ends after its third turn, reason %s"),Match11,*E.Reason));
   Check(!E.Ghosts[0].Shown&&!E.Ghosts[1].Shown,"No shadow stands in the result");
   Was11=0;BeginMatch8(Seed);
  }
 }else if(Reel42=="Echo11"){
  if(Screen==EScreen::Run&&Duel8->Stage==EStage8::Fight&&!Crushed)Pilot8(Dt,N);
 }else{
  R8.Puppet8=true;
  int32 Tower=INDEX_NONE;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FVector::DistSquared2D(City[I].P,FVector(-2300.,-880.,0.))<900.)Tower=I;
  if(Tower==INDEX_NONE){if(!N)Check(false,"Building of the take exists");}
  else if(Duel8->Stage==EStage8::Fight&&!Crushed){
   const auto& B=City[Tower];
   auto At11=[&](const FVector& L){return B.P+B.R.RotateVector(L);};
   const float When=Duel8->Clock;
   const FVector Spot=E.Turn==0?At11(FVector(-120.,-690.,97.)):FVector(-3440.,260.,97.);
   // The front takes others along. Once it leans the player draws back, still facing it.
   const FVector Way=((E.Turn&&When>6.4f?FVector(-4650.,120.,97.):Spot)-GetActorLocation())*FVector(1.,1.,0.);
   URunnerBridge5::Input(*this,Way.Size()>70.?Way.GetSafeNormal():FVector::ZeroVector,E.Turn==0&&When>4.f?1:2);
   if(E.Turn==0){
    // -ZeroTool12=0 films it with a stone, as the help tells it.
    static int32 Tool12=INDEX_NONE; // The count-down has passed frame 0 by now.
    if(Tool12==INDEX_NONE){if(!FParse::Value(FCommandLine::Get(),TEXT("ZeroTool12="),Tool12))Tool12=1;Equip(Tool12);}
    if(Tool!=Tool12&&When>.2f&&!Charging)Equip(Tool12);
    if(When>3.2f&&When<4.6f&&TotalShots==0){Charging=true;Power=FMath::Min(1.f,(When-3.2f)/1.1f);AimAt(At11(FVector(-60.,-20.,Tool12==0?980.:860.)));}
    else if(Charging&&TotalShots==0)Throw();
    else if(When<3.2f)Look=(Way.IsNearlyZero()?FVector::ForwardVector:Way).Rotation();
   }else{
    // From across the avenue the player watches the shadow walk to the same place.
    const FVector To=E.Ghosts[0].At+FVector(0.,0.,40.);
    Look=FMath::RInterpTo(Look,When<1.4f?Way.Rotation():(To-Eye).Rotation(),Dt,6.f);
    // For the help: beside the shadow while it aims, then back to see what its throw brings down.
    static int32 Take11=0;
    if(!N||Take11==0)if(!FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Take11))Take11=-1;
    if(Take11==1){
     const double Out=FMath::SmoothStep(4.9,6.6,double(When));
     ReviewImpact=true;
     ReviewEye=FMath::Lerp(E.Ghosts[0].At+FVector(-340.+22.*When,300.,58.),FVector(-3560.,470.,210.),Out);
     ReviewFocus=FMath::Lerp(E.Ghosts[0].At+FVector(20.,-30.,48.+40.*FMath::SmoothStep(3.,4.6,double(When))),At11(FVector(-60.,-420.,430.)),Out);
    }
   }
  }
  if(N==Count-1){
   Check(E.Turned>=1&&!E.Sight[0]&&E.Changed>=1&&!Crushed,FString::Printf(TEXT("The death became a premonition and did not come true, futures %d"),E.Changed));
   Check(E.Thrown[0]>=1,FString::Printf(TEXT("The shadow threw again %d times, skipped %d"),E.Thrown[0],E.Skipped));
  }
 }
 if(N==Count-1&&Duel8){
  Check(E.Turned>=1&&E.WorstAct<.0005,FString::Printf(TEXT("Shadow throws come at their moment, worst %.4f s, thrown %d %d skipped %d"),E.WorstAct,E.Thrown[0],E.Thrown[1],E.Skipped));
  Report+=FString::Printf(TEXT("Echo11 tape %.3f ms shadow %.3f ms restore %.1f ms\n"),E.TapeMs,E.ShowMs,E.RestoreMs);
 }
 if(N%15==0&&Duel8)Report+=FString::Printf(TEXT("%s %d turn %d stage %d clock %.2f left %.2f time %.2f me %s him %s shadows %s %.2f / %s %.2f crushed %d down %d\n"),*Reel42,N,E.Turn+1,int(Duel8->Stage),Duel8->Clock,E.Left(*this),E.T,
  *GetActorLocation().ToCompactString(),*R8.Centre().ToCompactString(),*E.Ghosts[0].At.ToCompactString(),E.Ghosts[0].Fade,*E.Ghosts[1].At.ToCompactString(),E.Ghosts[1].Fade,int(Crushed),Towers);
}
