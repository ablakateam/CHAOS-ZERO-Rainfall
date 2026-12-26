// R13. The flight over a round of SOLO.
if(G->Recall13&&G->Recall13->On){
 const auto& Air=*G->Recall13;
 const float Bar=104.f,Top13=-Y/S,Low13=(H-Y)/S;
 DrawRect({0,0,0,1},0,0,W,Bar*S);
 DrawRect({0,0,0,1},0,H-Bar*S,W,Bar*S);
 Rect(112,Top13+42,20,20,{1.f,.42f,.10f,.55f+.45f*FMath::Sin(Air.Real*5.f)});
 Text("YOUR ROUND FROM THE AIR",150,Top13+28,40,F);
 Text("ANY KEY    SKIP",1808,Top13+38,24,M,2);
 if(Air.Stops.Num())Text(FString::Printf(TEXT("THROW   %02d   OF   %02d"),FMath::Max(1,Air.Thrown),Air.Stops.Num()),112,Low13-70,30,F);
 Text(FString::Printf(TEXT("%02d   TOWERS DOWN"),G->Towers),1808,Low13-70,30,A,2);
 Rect(0,Low13-Bar,1920.f*FMath::Clamp(Air.Play/FMath::Max(.1f,Air.Length),0.f,1.f),3,A.CopyWithNewOpacity(.85f));
 const float Dark13=FMath::Max(1.f-FMath::SmoothStep(0.f,.7f,Air.Real),FMath::SmoothStep(Air.Length-.5f,Air.Length-.05f,Air.Play));
 if(Dark13>0.f)DrawRect({0,0,0,Dark13},0,0,W,H);
 return;
}
// R10 kill cam frame. Uses DrawHUD's 1920 x 1080 helpers.
if(G->Tape10&&G->Tape10->Playing){
 const auto& Tape=*G->Tape10;
 const float Bar=112.f,Top10=-Y/S,Low10=(H-Y)/S;
 DrawRect({0,0,0,1},0,0,W,Bar*S);
 DrawRect({0,0,0,1},0,H-Bar*S,W,Bar*S);
 const float Beat=.55f+.45f*FMath::Sin(Tape.Run*7.f);
 Rect(112,Top10+45,20,20,{1.f,.13f,.06f,Beat});
 Text("KILL CAM",150,Top10+31,42,F);
 Text("ANY KEY    SKIP",1808,Top10+41,24,M,2);
 Text(G->Echo11&&G->Echo11->On&&!G->Echo11->Reason.IsEmpty()?G->Echo11->Reason:G->Duel8&&G->Duel8->Felled!=INDEX_NONE?G->Duel8->Told(Tape.Victim):FString(Tape.Victim==1?TEXT("AXIOM BURIED"):TEXT("BURIED BY THE CITY")),960,Low10-84,42,A.CopyWithNewOpacity(FMath::SmoothStep(-.02f,.12f,float(Tape.S))),1);
 // The tape itself: where the blow is, and where we are.
 const float Wide=1920.f,Done10=FMath::Clamp(Tape.Run/FMath::Max(.1f,Tape.Total),0.f,1.f);
 Rect(0,Low10-Bar,Wide*Done10,3,A.CopyWithNewOpacity(.85f));
 // In and out through black, a moment each.
 const float Dark=FMath::Max(1.f-FMath::SmoothStep(0.f,.16f,Tape.Run),FMath::SmoothStep(Tape.Total-.16f,Tape.Total,Tape.Run));
 if(Dark>0.f)DrawRect({0,0,0,Dark},0,0,W,H);
 return;
}
if(G->Flight10&&G->Flight10->On&&G->Crushed&&!G->Finale5.Nonlethal){
 const float Since=G->Flight10->Age;
 const float Bar=112.f*FMath::SmoothStep(0.f,.30f,Since)*(G->Versus8&&G->Tape10&&G->Tape10->Waiting()?1.f:1.f-FMath::SmoothStep(3.f,3.8f,Since));
 if(Bar>.5f){
  DrawRect({0,0,0,1},0,0,W,Bar*S);
  DrawRect({0,0,0,1},0,H-Bar*S,W,Bar*S);
 }
}
