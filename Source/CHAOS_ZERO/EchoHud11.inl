// R11, ECHO. Included by DuelHud8.inl, with its colours and DrawHUD's 1920 x 1080 helpers.
const auto& Echo=*G->Echo11;
const FLinearColor Doom11(1.f,.085f,.05f);
const float Low11=(H-Y)/S,High11=-Y/S;
// The eye of a premonition: open while it is still there, shut once it was used.
const auto Lid11=[&](float x,float y,float Wide,FLinearColor Tone,bool Open){
 FVector2f Up,Down;
 for(int32 I=0;I<=10;++I){
  const float U=I/10.f*2.f-1.f,Bow=(1.f-U*U)*Wide*.30f;
  const FVector2f A1(x+U*Wide*.5f,y-(Open?Bow:0.f)),B1(x+U*Wide*.5f,y+Bow);
  if(I){if(Open)Line(Up.X,Up.Y,A1.X,A1.Y,Tone,2.4f);Line(Down.X,Down.Y,B1.X,B1.Y,Tone,2.4f);}
  Up=A1;Down=B1;
 }
 if(Open){Arc(x,y,Wide*.115f,0,360,Tone,3.2f);Rect(x-2.f,y-2.f,4.f,4.f,Tone);}
 else for(int32 I=-1;I<=1;++I)Line(x+I*Wide*.25f,y+(1.f-.25f*I*I)*Wide*.30f,x+I*Wide*.34f,y+(1.f-.25f*I*I)*Wide*.30f+5.f,Tone,2.f);
};
const auto Bars11=[&](float Share){DrawRect({0,0,0,1},0,0,W,112.f*Share*S);DrawRect({0,0,0,1},0,H-112.f*Share*S,W,112.f*Share*S);};
if(Echo.Dead!=INDEX_NONE&&(Match8.Stage==EStage8::Vision||Match8.Stage==EStage8::Burial)){
 const float T11=Match8.Age;
 Bars11(FMath::SmoothStep(0.f,.30f,T11));
 const float Told=FMath::SmoothStep(.30f,.62f,T11)*(1.f-FMath::SmoothStep(1.12f,1.30f,T11)),Not=FMath::SmoothStep(1.24f,1.55f,T11);
 Text(Echo.Reason,960,Low11-86,44,(Echo.Dead?Ice8:Doom11).CopyWithNewOpacity(Told),1);
 Lid11(960,Low11-146,74,F.CopyWithNewOpacity(Not),true);
 Text(Echo.Dead?TEXT("AXIOM SAW THIS COMING"):TEXT("THIS HAS NOT HAPPENED YET"),960,Low11-86,44,F.CopyWithNewOpacity(Not),1);
 return;
}
if(Echo.Holding()){Bars11(1.f-FMath::SmoothStep(.15f,.6f,Echo.T));return;}
// The number of the turn stands in the rain while the street comes back.
if(Echo.Turning()||(Echo.Turn>0&&Match8.Stage==EStage8::Fight&&Match8.Clock<1.5f)){
 const float Show11=Echo.Turning()?FMath::SmoothStep(FEcho11::Back+.02f,FEcho11::Back+.22f,Echo.T):1.f-FMath::SmoothStep(.7f,1.5f,Match8.Clock);
 Text(Echo.Last()?TEXT("LAST TURN"):FString::Printf(TEXT("TURN %d"),Echo.Turn+1),960,212,118,F.CopyWithNewOpacity(Show11),1);
 if(Echo.Turning())return;
}
if(!G->Inspect&&!G->Clean&&!G->Wheel){
 Rect(69,63,372,106,Glass8);
 Rect(69,63,3,106,A);
 Text("YOU",91,72,24,F);
 Text("AXIOM",91,117,24,Ice8);
 for(int32 Side=0;Side<2;++Side){
  Bar12(91,102.f+45*Side,196,8,Side,Side?Ice8:A,1.f);
  Text(FString::FromInt(FMath::CeilToInt(Match8.Life[Side])),287,72.f+45*Side,24,Match8.Life[Side]<FDuel8::LowAt?Doom11:F,2);
 }
 Lid11(204,85,42,Echo.Sight[0]?A:M,Echo.Sight[0]);
 Lid11(204,130,42,Echo.Sight[1]?Ice8:M,Echo.Sight[1]);
 Rect(304,79,1,74,M);
 Text(Echo.Last()?TEXT("LAST TURN"):TEXT("TURN"),318,84,22,M);
 // Three turns. The present one burns, the ones behind are only outlines.
 for(int32 I=0;I<FEcho11::Turns;++I){
  const float Px=319.f+38*I;
  const bool Here=I==Echo.Turn;
  const FLinearColor Tone=Here?A:M;
  Rect(Px,120,31,I<Echo.Turn?3:15,Tone.CopyWithNewOpacity(Here?.75f+.25f*FMath::Sin(Match8.Clock*3.f):I<Echo.Turn?.9f:.28f));
 }
 const float Rest11=Echo.Left(*G);
 // How long a turn is, nobody knows. That it is ending can be heard, felt, and read here.
 if(Match8.Stage==EStage8::Fight&&!Echo.Last()&&Rest11<FEcho11::Warning){
  const float In11=FMath::SmoothStep(0.f,.18f,FEcho11::Warning-Rest11);
  Rect(706,222,508,100,Glass8.CopyWithNewOpacity(Glass8.A*In11));
  Text("TIME IS TURNING",960,236,46,F.CopyWithNewOpacity(In11),1);
  for(int32 I=0;I<3;++I){
   const float Life=FMath::Clamp(Rest11-(2-I),0.f,1.f);
   Rect(960-126+88*I,298,76,7,M.CopyWithNewOpacity(.30f*In11));
   Rect(960-126+88*I,298,76*Life,7,A.CopyWithNewOpacity(In11));
  }
 }else if(Match8.Stage==EStage8::Fight&&Echo.Last()&&Rest11<10.f){
  Text(FString::Printf(TEXT("0:%02d"),FMath::Max(0,FMath::CeilToInt(Rest11))),960,226,72,Rest11<4.f&&FMath::Fmod(Rest11,.5f)<.18f?Doom11:F,1);
 }else if(Echo.LineAge<3.4f&&Match8.Clock>1.2f){
  const float Lit=FMath::SmoothStep(0.f,.2f,Echo.LineAge)*(1.f-FMath::SmoothStep(2.7f,3.4f,Echo.LineAge)),Half=11.6f*Echo.Line.Len()+32.f;
  Rect(960-Half,224,2*Half,64,Glass8.CopyWithNewOpacity(Glass8.A*Lit));
  Text(Echo.Line,960,236,42,F.CopyWithNewOpacity(Lit),1);
 }
 const auto Local11=[&](const FVector& P){return G->PC?G->PC->PlayerCameraManager->GetCameraRotation().UnrotateVector(P-G->Eye):P-G->Eye;};
 // Whose shadow is whose, while the turn is young.
 const float Named=1.f-FMath::SmoothStep(5.f,7.f,Match8.Clock);
 for(int32 I=0;I<2;++I)if(const auto& Ghost=Echo.Ghosts[I];Ghost.Shown&&Ghost.Fade>.15f&&Named>.01f&&Match8.Stage==EStage8::Fight){
  const FVector P=Ghost.At+FVector(0.,0.,122.);
  if(Local11(P).X<60.)continue;
  const FVector Q=Project(P,false);
  const float Tx=(Q.X-X)/S,Ty=(Q.Y-Y)/S-20;
  float Clear=1.f; // The marker of the living AXIOM goes first.
  if(const FVector Live=G->Rival8->Centre();Local11(Live).X>60.){
   const FVector M8=Project(Live+FVector(0.,0.,122.),false);
   Clear=FMath::Max(FMath::SmoothStep(150.f,230.f,FMath::Abs(float((M8.X-X)/S)-Tx)),FMath::SmoothStep(50.f,80.f,FMath::Abs(float((M8.Y-Y)/S)-Ty)));
  }
  // At the place of its death the red mark says enough.
  if(Echo.Fate[I].Set&&!Echo.Fate[I].Passed&&FVector::DistSquared2D(Echo.Fate[I].P,Ghost.At)<FMath::Square(600.))continue;
  const float Lit=Clear*Named*FMath::Min(1.f,Ghost.Fade*1.4f),Half=I?92.f:72.f;
  Rect(Tx-Half,Ty-4,2*Half,32,Glass8.CopyWithNewOpacity(.72f*Lit));
  Text(I?TEXT("AXIOM'S PAST"):TEXT("YOUR PAST"),Tx,Ty,24,(I?Ice8:A).CopyWithNewOpacity(Lit),1);
 }
 // The place and the second of a death that can still be changed.
 for(int32 I=1;I>=0;--I)if(const auto& Doom=Echo.Fate[I];Doom.Set&&!Doom.Passed&&Match8.Stage==EStage8::Fight){
  const float In=FMath::Max(0.f,Doom.At-Match8.Clock);
  const FLinearColor Tone=I?Ice8:Doom11;
  const FVector P=Doom.P+FVector(0.,0.,175.),L=Local11(P);
  const FVector Q=Project(P,false);
  const float Px=(Q.X-X)/S,Py=(Q.Y-Y)/S;
  const FString Clock11=FString::Printf(TEXT("0:%02d"),FMath::CeilToInt(In));
  if(L.X>60.&&Px>150&&Px<1770&&Py>190&&Py<900){
   Rect(Px-118,Py-66,236,62,Glass8.CopyWithNewOpacity(.72f));
   Text(I?TEXT("AXIOM DIES HERE"):TEXT("YOU DIE HERE"),Px,Py-61,22,Tone,1);
   Text(Clock11,Px,Py-37,32,F,1);
  }else if(!I&&In<6.f&&FVector::Dist2D(Doom.P,G->GetActorLocation())<1300.){
   Rect(780,318,360,46,Glass8);
   Text(FString::Printf(TEXT("YOU DIE HERE IN %d"),FMath::CeilToInt(In)),960,326,30,Tone,1);
  }
 }
}
