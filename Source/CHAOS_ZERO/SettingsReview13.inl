// R13, inside Reels13.cpp. Development only. The message of the black box, then a new render resolution that is
// chosen with the arrows alone, kept with ENTER, chosen again and taken back with ESC. Runs in real time.
{
 static int32 Stage=0;
 static double Since=0.;
 static float Was=0.f,Kept13=0.f;
 const double Now=FPlatformTime::Seconds();
 const auto Key=[&](FKey K,bool Down){
  PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 if(!N){Stage=0;BlackBox13::Pretend();}
 if(N==70)Check(BlackBox13::Broken(),"The title offers the record of a session that broke off");
 if(N==100){BlackBox13::Hide();Check(!BlackBox13::Broken(),"The message can be put away");}
 if(N==110){Enter(EScreen::Options);Row=7;Was=ResolutionScale7();Check(Was<=100.f&&!DisplaySeconds(),"The settings are open, nothing is being tried");}
 if(N==125){BrowseDisplay(-1);Since=Now;Stage=1;}
 if(Stage&&Screen==EScreen::Options)DisplayControls();
 const auto Late=[&](double Most,const TCHAR* For){if(Now-Since>Most){Check(false,FString::Printf(TEXT("Waited too long for %s"),For));Stage=0;}};
 switch(Stage){
  case 1:
   if(DisplaySeconds()){
    Check(Now-Since>.8&&Now-Since<3.,FString::Printf(TEXT("The arrows alone start the trial after %.1f s"),Now-Since));
    Kept13=ResolutionScale7();
    Check(!FMath::IsNearlyEqual(Kept13,Was,.5f),FString::Printf(TEXT("The picture is drawn at another size: %.1f %% instead of %.1f %%"),Kept13,Was));
    Since=Now;Stage=2;
   }else Late(6.,TEXT("the trial"));
   break;
  case 2:if(Now-Since>1.6){Key(EKeys::Enter,true);Since=Now;Stage=3;}break;
  case 3:
   if(!DisplaySeconds()){
    Key(EKeys::Enter,false);
    Check(FMath::IsNearlyEqual(ResolutionScale7(),Kept13,.01f)&&DisplayNotice.StartsWith(TEXT("KEPT")),TEXT("ENTER keeps it: ")+DisplayNotice);
    Since=Now;Stage=4;
   }else Late(4.,TEXT("ENTER"));
   break;
  case 4:if(Now-Since>1.2){BrowseDisplay(1);Since=Now;Stage=5;}break;
  case 5:if(DisplaySeconds()){Since=Now;Stage=6;}else Late(6.,TEXT("the second trial"));break;
  case 6:if(Now-Since>1.6){Key(EKeys::Escape,true);Since=Now;Stage=7;}break;
  case 7:
   if(!DisplaySeconds()){
    Key(EKeys::Escape,false);
    Check(FMath::IsNearlyEqual(ResolutionScale7(),Kept13,.01f)&&DisplayNotice.StartsWith(TEXT("REVERTED")),TEXT("ESC goes back to the kept one: ")+DisplayNotice);
    Stage=8;
   }else Late(4.,TEXT("ESC"));
   break;
  default:break;
 }
 if(N==Count-1)Check(Stage==8,FString::Printf(TEXT("The whole way was gone, stage %d"),Stage));
}
