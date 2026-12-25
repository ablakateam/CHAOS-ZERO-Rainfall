// Development Movie only. Use the player camera and normal equip, charge,
// release and contact paths. The first second keeps Start()'s untouched view.
// WO4 uses exactly the same first 600 input frames, before Settings.
const bool Eye44=Reel42=="HudFirst"||Reel42=="HandsFirst",Side44=Reel42=="HandsSide";
if(N==0){
 Free=true;
 Start(2099);
 FirstPerson=Eye44;
 Follow=false;
}
if(Side44){
 // The camera override leaves the gameplay eye and look inputs unchanged.
 ReviewImpact=true;
 ReviewFocus=GetActorLocation()+FVector(14.,0.,0.);
 ReviewEye=ReviewFocus+FVector(0.,338.,9.);
}
if(N<600){
 const int32 Index43=N/150,Tick43=N%150;
 if(!Tick43&&Tool!=Index43)Equip(Index43);
 // Keep the review camera beyond the collapse radius of each facade.
 const FVector Goal43[]={{-2670,-48,0},{-250,740,525},{-1040,-665,65},{-1180,-595,190}};
 if(Index43||Tick43>=30){
  if(Tick43<38)Look=FMath::RInterpTo(Look,(Goal43[Index43]-GetActorLocation()).Rotation(),Dt,6.f);
  else if(Tick43<=82)AimAt(Goal43[Index43]);
 }
 if(Tick43>=40&&Tick43<=82){
  Charging=true;
  Power=FMath::Min(1.f,(Tick43-40)/36.f);
 }
 if(Tick43==28||Tick43==58||Tick43==79){
  const bool Correct=Tick43==28?!Charging&&Swap<=0:Charging&&FMath::IsNearlyEqual(Power,Tick43==58?.5f:1.f);
  Check(Correct&&ShowRainHUD()==!Side44&&InFirst()==Eye44&&Tool==Index43,
    FString::Printf(TEXT("HUD frame %d item %d first %d charge %.2f"),N,Tool,int(InFirst()),Power));
 }
 if(Tick43==82)Throw();
 if(Tick43==149){
  Check(ReleaseSamples[Index43]>0&&Screen==EScreen::Run&&!Crushed,
    FString::Printf(TEXT("HUD release item %d in %s view"),Index43,Side44?TEXT("side"):TEXT("player")));
  Report+=FString::Printf(TEXT("HUD item %d contact %d\n"),Index43,int((HitMask&(1<<Index43))!=0));
 }
}else{
 // Use title Settings to retain real time. Pause would slow the world clock.
 if(N==600){
  ClearRound();
  Enter(EScreen::Title);
  Enter(EScreen::Options);
  Row=11;
 }
 if(N==617)Change(1);
 if(N==628){
  Check(ReticleSize==110,"Reticle size adjusts");
  Change(-1);
  Row=12;
  Change(-1);
 }
 if(N==647){
  Check(ReticleOpacity==75,"Reticle opacity adjusts");
  Change(1);
 }
 if(N==659)Check(ReticleSize==100&&ReticleOpacity==80,"Reticle defaults restored");
}
