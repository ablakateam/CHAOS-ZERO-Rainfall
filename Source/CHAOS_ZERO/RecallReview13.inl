// R13, inside Reels13.cpp. Development only. A short round alone, and the flight over it afterwards.
// -ZeroTake10=1: buried in the middle of the round, the flight is chosen on the page of results.
{
 static TArray<int32> Goal13;
 static int32 Began=0,Ended=0,Take=0,Asked=0,Most13=0;
 if(!N){
  Take=0;FParse::Value(FCommandLine::Get(),TEXT("ZeroTake10="),Take);
  Free=false;Start(2099);Follow=false;Goal13.Reset();Began=Ended=Asked=Most13=0;
  for(int32 I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&FMath::Abs(City[I].P.Y)<1100.&&City[I].P.X>-3000.&&City[I].P.X<3200.)Goal13.Add(I);
  Goal13.Sort([this](int32 A,int32 B){return City[A].P.X<City[B].P.X;});
  Check(Goal13.Num()>=4&&Recall13.IsValid(),"A round alone with houses to hit");
 }
 const int32 Each=95,I=N/Each,M=N%Each;
 if(!Recall13->On&&!Began&&!Crushed&&I<4&&Goal13.IsValidIndex(I)){
  SafetyProbe=Take==0;
  const auto& B=City[Goal13[I]];
  const FVector Aim=B.P+B.R.RotateVector(FVector(-60.+50.*I,-6.,620.+170.*(I%3)));
  if(M<50)URunnerBridge5::Input(*this,FVector(1.,FMath::Sin(N*.05)*.4,0.).GetSafeNormal(),1);
  if(M==46)Equip(I%4);
  if(M>=54&&M<82){Charging=true;Power=FMath::Min(1.f,(M-54)/24.f);Look=(Aim-Eye).Rotation();}
  if(M==82){Look=(Aim-Eye).Rotation();Throw();}
  if(Controller)Controller->SetControlRotation(Look);
 }
 if(N==4*Each&&Take==0){Ammo=0;Check(Recall13->Tape.Acts.Num()>=3,FString::Printf(TEXT("%d throws are on the tape, %d falls, %d samples"),Recall13->Tape.Acts.Num(),Recall13->Falls.Num(),Recall13->Tape.Times.Num()));}
 if(Take==1&&!Asked&&Crushed&&Screen==EScreen::Results&&ImpactAge>4.6f){
  Asked=N;
  Check(Rows()==4&&!Recall13->Done,"The page of results offers the flight after a burial");
  Row=2;Change(1);
 }
 if(Recall13->On&&!Began){Began=N;Check(Towers==0&&!Crushed,"The city stands again");}
 if(Recall13->On)Most13=FMath::Max(Most13,int32(Towers));
 if(Began&&!Ended&&!Recall13->On){
  Ended=N;
  Check(Most13==Recall13->Told.Towers,FString::Printf(TEXT("The flight fells the houses of the round and no other, %d of %d"),Most13,Recall13->Told.Towers));
  Check(Screen==EScreen::Results&&Towers==Recall13->Told.Towers&&Score==Recall13->Told.Score&&Towers>0,FString::Printf(TEXT("The results are those of the round: %d towers, %d points"),Towers,Score));
  Check(Recall13->Holds&&Rows()==4&&Recall13->Buried==(Take==1),"The results stand over the ruins, the flight can be seen again");
 }
 if(Ended&&N==Ended+60){
  Start(Seed);
  Check(!PC->HiddenActors.Num()&&!Recall13->Holds&&Rows()==3&&!Towers&&Screen==EScreen::Run,"A new round begins as always, with the runner in the picture");
 }
 if(N%60==0)Report+=FString::Printf(TEXT("Recall13 frame %d on %d play %.1f of %.1f tape %.1f stop %d towers %d forced %d eye %s\n"),N,int(Recall13->On),Recall13->Play,Recall13->Length,Recall13->At(Recall13->Play),Recall13->Now(),Towers,Recall13->Forced,*Eye.ToCompactString());
 if(N==Count-1)Check(Began>0&&Ended>0,FString::Printf(TEXT("The flight began at frame %d and ended at %d"),Began,Ended));
}
