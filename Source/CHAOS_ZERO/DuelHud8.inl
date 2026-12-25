// R8 duel overlay. Uses DrawHUD's 1920 x 1080 helpers. Orange is always the
// player and ice blue is always AXIOM, matching the piping on their jackets.
const auto& Match8=*G->Duel8;
const FLinearColor Ice8(.30f,.80f,1.f),Glass8(.003f,.008f,.012f,.82f);
const bool Echoes=G->Echo11&&G->Echo11->On;
// R12. Health. What was just lost stays white for a moment. Below a third the bar beats.
const auto Bar12=[&](float x,float y,float Wide,float High,int32 Side,FLinearColor Tone,float Lit){
 const float Now12=Match8.Life[Side]/FDuel8::Whole,Was12=FMath::Max(Now12,Match8.Shown[Side]/FDuel8::Whole);
 Rect(x,y,Wide,High,Tone.CopyWithNewOpacity(.20f*Lit));
 if(Was12>Now12)Rect(x+Wide*Now12,y,Wide*(Was12-Now12),High,F.CopyWithNewOpacity(.9f*Lit));
 if(Match8.Life[Side]<FDuel8::LowAt)Tone=FMath::Lerp(Tone,FLinearColor(1.f,.085f,.05f),.5f+.5f*FMath::Sin(Match8.Clock*9.f));
 if(Now12>0.f)Rect(x,y,Wide*Now12,High,Tone.CopyWithNewOpacity(Lit));
};
if(Echoes){
#include "EchoHud11.inl"
}
if(Match8.Stage==EStage8::Burial){
 const float Bar=112.f*FMath::SmoothStep(0.f,.30f,Match8.Age);
 DrawRect({0,0,0,1},0,0,W,Bar*S);
 DrawRect({0,0,0,1},0,H-Bar*S,W,Bar*S);
 const float Show=FMath::SmoothStep(1.9f,2.45f,Match8.Age);
 if(Show>0.f){
  Text(Echoes?G->Echo11->Reason:Match8.Felled!=INDEX_NONE?Match8.Told(1):FString(TEXT("AXIOM BURIED")),960,(H-Y)/S-86,44,A.CopyWithNewOpacity(Show),1);
 }
 return;
}
if(Match8.Presenting()){
 const float Bar=112.f*FMath::SmoothStep(0.f,.30f,Match8.Age),Show=FMath::SmoothStep(.35f,.85f,Match8.Age);
 DrawRect({0,0,0,1},0,0,W,Bar*S);
 DrawRect({0,0,0,1},0,H-Bar*S,W,Bar*S);
 const float Shift=26.f*(1.f-Show);
 Rect(150-Shift,470,4,132,Ice8.CopyWithNewOpacity(Show));
 Text("AXIOM",180-Shift,452,112,F.CopyWithNewOpacity(Show));
 Text(FString::Printf(TEXT("AUTONOMOUS OPPONENT  /  %s"),FDuel8::LevelName(G->RivalLevel8)),184-Shift,578,25,Ice8.CopyWithNewOpacity(Show));
 return;
}
if(!G->Inspect&&!G->Clean&&!G->Wheel){
 // Match state. Filled pips are rounds won.
 if(!Echoes){
 Rect(69,63,372,106,Glass8);
 Rect(69,63,3,106,A);
 Text("YOU",91,72,24,F);
 Text("AXIOM",91,117,24,Ice8);
 for(int32 Side=0;Side<2;++Side){
  Bar12(91,102.f+45*Side,196,8,Side,Side?Ice8:A,1.f);
  Text(FString::FromInt(FMath::CeilToInt(Match8.Life[Side])),287,72.f+45*Side,24,Match8.Life[Side]<FDuel8::LowAt?FLinearColor(1.f,.16f,.10f):F,2);
 }
 for(int32 Side=0;Side<2;++Side)for(int32 I=0;I<Match8.Need;++I){
  const float Px=176.f+I*31,Py=78.f+45*Side;
  const FLinearColor Tone=Side?Ice8:A;
  Rect(Px,Py,21,13,Tone.CopyWithNewOpacity(.20f));
  if(I<Match8.Wins[Side])Rect(Px,Py,21,13,Tone);
 }
 Rect(304,79,1,74,M);
 Text(FString::Printf(TEXT("ROUND %d"),Match8.Round),322,84,22,M);
 const int32 Left8=FMath::Max(0,FMath::CeilToInt(FDuel8::SuddenAt-Match8.Clock));
 if(Match8.Sudden)Text("COLLAPSE",322,117,23,FMath::Fmod(Match8.Clock,.8f)<.5f?A:F,0,112);
 else Text(FString::Printf(TEXT("%d:%02d"),Left8/60,Left8%60),322,114,27,F);
 }
 // His position. An outline when a building hides him, an edge mark when
 // he is behind the view. The mark warms up while he is winding a throw.
 if(G->Rival8->Alive()&&Match8.Stage!=EStage8::Closed){
  const FVector At=G->Rival8->Centre()+FVector(0.,0.,134.),Rel=At-G->Eye;
  const FVector Local=G->PC?G->PC->PlayerCameraManager->GetCameraRotation().UnrotateVector(Rel):Rel;
  const FVector Screen8=Project(At,false);
  const float Px=(Screen8.X-X)/S,Py=(Screen8.Y-Y)/S;
  const bool Winding=G->Rival8->Drive().Charging;
  const FLinearColor Tone=Winding?FMath::Lerp(Ice8,A,.5f+.5f*FMath::Sin(Match8.Clock*15.f)):Ice8;
  const int32 Metres=FMath::RoundToInt(FVector::Dist(G->Rival8->Centre(),G->GetActorLocation())*.01);
  if(Local.X>30.&&Px>90&&Px<1830&&Py>170&&Py<900){
   FHitResult Wall;
   const bool Seen=!GetWorld()->LineTraceSingleByChannel(Wall,G->Eye,G->Rival8->Chest(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,G));
   const FLinearColor Shade=Tone.CopyWithNewOpacity(Seen?1.f:.62f);
   for(int32 Row=0;Row<(Seen?15:2);++Row)Rect(Px-15+Row,Py+Row,30-2*Row,1.5f,Shade);
   if(!Seen){Line(Px-15,Py,Px,Py+15,Shade,2.4f);Line(Px+15,Py,Px,Py+15,Shade,2.4f);}
   Rect(Px-82,Py-39,164,32,Glass8.CopyWithNewOpacity(Seen?.74f:.5f));
   Text(FString::Printf(TEXT("AXIOM  %d M"),Metres),Px,Py-36,25,Shade,1);
   Bar12(Px-82,Py-7,164,5,1,Ice8,Seen?1.f:.62f);
   if(Match8.LossAge[1]<1.1f){
    const float Gone=Match8.LossAge[1];
    Text(FString(Match8.OnHead[1]?TEXT("HEAD  -"):TEXT("-"))+FString::FromInt(FMath::RoundToInt(Match8.Loss[1])),Px,Py-88-26*FMath::SmoothStep(0.f,1.f,Gone),38,
         F.CopyWithNewOpacity(1.f-FMath::SmoothStep(.65f,1.1f,Gone)),1);
   }
  }else{
   FVector2D Way(Local.Y,-Local.Z);
   if(Local.X<0.)Way.Y=FMath::Abs(Way.Y)+60.;
   Way=Way.GetSafeNormal();
   if(Way.IsNearlyZero())Way={0.,1.};
   const float Ex=960+780*Way.X,Ey=540+350*Way.Y;
   const FVector2D Cross(-Way.Y,Way.X);
   for(int32 I=-1;I<=1;I+=2)Line(Ex+Way.X*15,Ey+Way.Y*15,Ex-Way.X*9+Cross.X*13*I,Ey-Way.Y*9+Cross.Y*13*I,Tone,3.f);
   Rect(Ex-Way.X*56-38,Ey-Way.Y*42-16,76,31,Glass8.CopyWithNewOpacity(.74f));
   Text(FString::Printf(TEXT("%d M"),Metres),Ex-Way.X*56,Ey-Way.Y*42-13,24,Tone,1);
  }
 }
 // A hit points back at the thrower.
 if(Match8.HurtAge<.85f&&G->PC){
  const double Yaw=FRotator::NormalizeAxis(Match8.HurtFrom.Rotation().Yaw-G->PC->PlayerCameraManager->GetCameraRotation().Yaw);
  const float Fade=1.f-FMath::SmoothStep(.25f,.85f,Match8.HurtAge);
  Arc(960,540,212,float(Yaw)-90-24,float(Yaw)-90+24,Ice8.CopyWithNewOpacity(Fade),9);
 }
 if(Match8.LossAge[0]<1.2f)
  Text(FString(Match8.OnHead[0]&&Match8.HurtAge<1.2f?TEXT("HEAD  -"):TEXT("-"))+FString::FromInt(FMath::RoundToInt(Match8.Loss[0])),456,Echoes?70:66,34,
       FLinearColor(1.f,.16f,.10f).CopyWithNewOpacity(1.f-FMath::SmoothStep(.8f,1.2f,Match8.LossAge[0])));
 if(!G->Free&&G->Ammo<FDuel8::Magazine&&!G->InFirst()){
  Rect(1614,964,210,3,M.CopyWithNewOpacity(.35f));
  Rect(1614,964,210*FMath::Clamp(Match8.Refill/FDuel8::Reload,0.f,1.f),3,A);
 }
}
if(Match8.Stage==EStage8::Count){
 const float Told=FMath::Max(0.f,Match8.Age-Match8.Opening);
 const float Unit=FDuel8::CountTime/3.f,Part=FMath::Fmod(Told,Unit)/Unit;
 const int32 Number=FMath::Clamp(3-FMath::FloorToInt(Told/Unit),1,3);
 // Above the character, clear of the avenue where he stands.
 Rect(700,138,520,100,Glass8.CopyWithNewOpacity(.78f));
 Text(Echoes?FString(TEXT("THREE TURNS OF TIME")):FString::Printf(TEXT("ROUND %d"),Match8.Round),960,150,34,F,1);
 Text(Echoes?TEXT("DEBRIS KILLS AT ONCE"):TEXT("BRING THE CITY DOWN ON AXIOM"),960,196,27,F,1);
 Text(FString::FromInt(Number),960,236,168-22*FMath::SmoothStep(0.f,.35f,Part),A.CopyWithNewOpacity(1.f-.55f*FMath::SmoothStep(.62f,1.f,Part)),1);
 return;
}
if(Match8.Stage==EStage8::Fight&&Match8.TremorAge<2.6f)
 Text("AFTERSHOCK",960,236,54,A.CopyWithNewOpacity(FMath::SmoothStep(0.f,.18f,Match8.TremorAge)*(1.f-FMath::SmoothStep(1.7f,2.6f,Match8.TremorAge))),1);
if(Match8.Stage==EStage8::Fight&&Match8.Clock<.9f&&!(Echoes&&G->Echo11->Turn>0))
 Text("GO",960,236,146,A.CopyWithNewOpacity(1.f-FMath::SmoothStep(.35f,.9f,Match8.Clock)),1);
