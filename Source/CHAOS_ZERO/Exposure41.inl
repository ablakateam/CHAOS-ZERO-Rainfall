// Included inside PersonaReel40. Use exposure numbers, never the previous tick's proxy flag.
static void LogExposure41(AZeroRunner& G,int N)
{
 if(!N){
  G.Objects41=TEXT("frame,counter,slot,instance,mesh,state,visible,x,y,z,qx,qy,qz,qw,sx,sy,sz\n");
  G.Actions41=TEXT("frame,phase,shots,release,windup,control,age,slot,charge,grounded,score,lod\n");
 }
 auto Object=[&](AActor* A,int Slot,const TCHAR* Mode){
  AStaticMeshActor* Item=Cast<AStaticMeshActor>(A);
  if(!Item)return;
  const auto* Mesh=Item->GetStaticMeshComponent();
  const auto& T=Mesh->GetComponentTransform();
  FVector P=T.GetLocation(),S=T.GetScale3D();FQuat Q=T.GetRotation();
  G.Objects41+=FString::Printf(TEXT("%d,%llu,%d,%u,%s,%s,%d,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.7f,%.7f,%.7f\n"),
   N,(unsigned long long)GFrameCounter,Slot,A->GetUniqueID(),*GetNameSafe(Mesh->GetStaticMesh()),Mode,
   int(!A->IsHidden()&&Mesh->IsVisible()),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
 };
 for(int Id:{3,4,5,6,17,18})if(G.Wear.IsValidIndex(Id))Object(G.Wear[Id].Get(),Id>=17?Id-16:Id-3,G.Charging?TEXT("held"):TEXT("preview"));
 double Wind=0.;
 for(auto& S:G.Shots){
  Wind=FMath::Max(Wind,double(S.Windup));
  Object(S.Model.Get(),S.Tool,S.Windup>0?TEXT("pending"):TEXT("free"));
 }
 const bool Drop=G.Zoom&&!G.Charging;
 const bool Input=G.GestureAge<.03335f&&G.TotalShots>0;
 const TCHAR* State=G.Screen!=EScreen::Run?TEXT("menu"):G.Charging?TEXT("charge"):Drop?TEXT("cancel"):
    Wind>0?TEXT("windup"):G.GestureAge<G.GestureLength+.5f?TEXT("recovery"):TEXT("ready");
 G.Actions41+=FString::Printf(TEXT("%d,%s,%d,%d,%.6f,%d,%.6f,%d,%.6f,%d,%d,%d\n"),N,State,G.TotalShots,int(Input),Wind,
   int(G.Screen==EScreen::Run&&G.Gate<=0&&G.Ammo>0&&!G.Charging&&!G.Wheel&&!G.Inspect),double(G.GestureAge),
   G.Tool,double(G.Power),int(G.GetCharacterMovement()->IsMovingOnGround()),int(G.Score),G.PresentedBody()->GetPredictedLODLevel());
}

template<class CheckFn,class NextFn>
static void Matrix41(AZeroRunner& G,float Dt,int N,CheckFn Check,NextFn Next)
{
 const bool Reverse=FParse::Param(FCommandLine::Get(),TEXT("ZeroReverseMatrix41"));
 const auto Key=[&](FKey K,bool Down=true){
  G.PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
       K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 if(!N){
  Next(2);UAudioMixerBlueprintLibrary::StartRecordingOutput(&G,24);
  Check(G.HasNovaMesh()&&G.PresentedBody()->IsVisible(),TEXT("Nova present before mixed camera route"));
  G.Free=true;G.Start(G.Seed);
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroLow41")))G.PresentedBody()->SetForcedLOD(2);
 }
 if(G.Screen==EScreen::Run)G.Controls(Dt);
 if(N==4&&Reverse)Key(G.PerspectiveKey());
 if(N==6&&Reverse)Key(G.PerspectiveKey(),false);
 if(N<22)return;
 const int Slot=(N-22)/157,K=(N-22)%157;
 const FKey Number[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
 if(Slot>=4){
  if(N==657)Check(G.Screen==EScreen::Run&&G.TotalShots==4,TEXT("Four real releases in mixed camera route"));
  return;
 }
 if(!K)Key(Number[Slot]);
 if(K==1)Key(Number[Slot],false);
 if(K==7&&!Reverse)Key(EKeys::W);
 if(K==15||K==77||K==108)Key(EKeys::LeftMouseButton);
 if(K==29||K==48||K==133)Key(G.PerspectiveKey());
 if(K==30||K==49||K==134)Key(G.PerspectiveKey(),false);
 if(K==64){
  Check(G.Tool==Slot&&G.Charging&&G.InFirst()==Reverse,FString::Printf(TEXT("Slot %d charged after two view changes"),Slot));
  Key(EKeys::RightMouseButton);
 }
 if(K==67){Key(EKeys::RightMouseButton,false);Key(EKeys::LeftMouseButton,false);}
 if(K==87)Key(EKeys::RightMouseButton);
 if(K==89){Key(EKeys::RightMouseButton,false);Key(EKeys::LeftMouseButton,false);}
 if(K==100&&!Reverse)Key(EKeys::W,false);
 if(K==102&&Reverse)Key(EKeys::W);
 if(K==128)Key(EKeys::LeftMouseButton,false);
 if(K==138){Key(Number[(Slot+1)%4]);Key(EKeys::W,false);}
 if(K==140)Key(Number[(Slot+1)%4],false);
 if(K==149)Key(G.PerspectiveKey());
 if(K==150)Key(G.PerspectiveKey(),false);
 if(K==152)Check(G.Launches[Slot]==1&&G.TotalShots==Slot+1,FString::Printf(TEXT("Slot %d release and rapid switch"),Slot));
 G.Look.Yaw=(Reverse?-1:1)*(Slot%2?1.:-1.)*14.*sin(K*UE_DOUBLE_PI/157.);
 G.Look.Pitch=4.*sin(.035*N);
}

template<class CheckFn,class NextFn>
static void Motion41(AZeroRunner& G,float Dt,int N,CheckFn Check,NextFn Next)
{
 const auto Flag=[](const TCHAR* Arg){return FParse::Param(FCommandLine::Get(),Arg);};
 const bool Other=Flag(TEXT("ZeroOther41"));
 int Offset=Other?9:0;
 FParse::Value(FCommandLine::Get(),TEXT("ZeroDelay41="),Offset);
 const auto Key=[&](FKey K,bool Down=true){
  G.PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
       K,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 if(N==0){
  Next(2);UAudioMixerBlueprintLibrary::StartRecordingOutput(&G,15);
  Check(G.Screen==EScreen::Title&&G.MenuActive,TEXT("Title present before route"));
  G.Free=true;G.Start(G.Seed);
  G.Report+=FString::Printf(TEXT("Motion 41, 360 exposures, 30 Hz, seed %d, offset %d\n"),G.Seed,Offset);
 }
 if(G.Screen==EScreen::Run||G.Screen==EScreen::Results)G.Controls(Dt);
 if(N==12)Check(G.Screen==EScreen::Run&&G.Free&&G.HasNovaMesh()&&G.PresentedBody()->IsVisible()&&G.GetVelocity().Size2D()<1.,TEXT("Nova idle on street"));
 const int K=N-Offset;
 const double Dir=Other?-1.:1.;
 G.Look.Pitch=-10.+9.*FMath::SmoothStep(177.,221.,double(K))-9.*FMath::SmoothStep(262.,305.,double(K));
 G.Look.Yaw=Dir*(9.*FMath::SmoothStep(104.,131.,double(K))-13.*FMath::SmoothStep(165.,200.,double(K)));
 if(Flag(TEXT("ZeroQA41"))){
  G.Look.Yaw=-12.+18.*FMath::SmoothStep(0.,75.,double(N))+29.*FMath::SmoothStep(187.,212.,double(N));
  if(N==18)Key(EKeys::W);
  if(N==48)Key(EKeys::LeftShift);
  if(N==133)Key(EKeys::SpaceBar);
  if(N==138)Key(EKeys::SpaceBar,false);
  if(N==175)Key(EKeys::LeftShift,false);
  if(N==181)Key(EKeys::LeftMouseButton);
  if(N==188||N==204)Key(G.PerspectiveKey());
  if(N==189||N==205)Key(G.PerspectiveKey(),false);
  if(N==200)Key(EKeys::LeftMouseButton,false);
  if(N==232)Key(EKeys::W,false);
  if(N==350)Check(G.TotalShots==1&&!G.InFirst()&&G.Screen==EScreen::Run,TEXT("Challenge crossed both views and recovered"));
  return;
 }
 if(Flag(TEXT("ZeroTerrain41"))){
  // Physical QA geometry only. No jump command on this route.
  if(N==0){
   const FVector Base(G.GetActorLocation().X,G.GetActorLocation().Y,0.);
   G.Part("Cube","Masonry",Base+FVector(55,0,46),{370,230,92},FRotator::ZeroRotator,true);
   G.Part("Cube","Masonry",Base+FVector(696,0,13),{288,214,28},FRotator(10,0,0),true);
   for(int I=0;I<5;I++)G.Part("Cube","Masonry",Base+FVector(888.+I*84.,0.,20.-I*4.),{81,220,40.-I*8.},FRotator(0,0,I%2?3.:-2.),true);
   G.SetActorLocation(Base+FVector(0,0,188.),false,nullptr,ETeleportType::TeleportPhysics);
  }
  G.Look.Yaw=0.;
  if(N==30)Key(EKeys::W);
  if(N==60)Check(G.GetCharacterMovement()->IsFalling(),TEXT("Walking over ledge with no jump command"));
  if(N==110)Check(G.GetActorLocation().Z>103.,TEXT("Inclined ground under capsule"));
  if(N==166)Key(EKeys::W,false);
  if(N==180)Check(G.GetCharacterMovement()->IsMovingOnGround(),TEXT("Back on street after broken steps"));
  return;
 }
 if(Flag(TEXT("ZeroJumps41"))){
  if(N==22||N==146)Key(EKeys::SpaceBar);
  if(N==26||N==150)Key(EKeys::SpaceBar,false);
  if(N==39||N==157)Check(G.GetCharacterMovement()->IsFalling(),TEXT("Standing or braking jump airborne"));
  if(N==71||N==198)Check(G.GetCharacterMovement()->IsMovingOnGround(),TEXT("Grounded after landing"));
  if(N==78){Key(EKeys::W);Key(EKeys::LeftShift);}
  if(N==157){Key(EKeys::W,false);Key(EKeys::LeftShift,false);}
  // Repeat the strafe in a full-body observation as well as the
  // first-person take. Preserve the identical movement input clocks.
  const bool Shoulder=Flag(TEXT("ZeroStrafe41"));
  if(N==206){if(!Shoulder)Key(G.PerspectiveKey());Key(EKeys::D);}
  if(N==207&&!Shoulder)Key(G.PerspectiveKey(),false);
  if(N==237){Key(EKeys::D,false);Key(EKeys::A);}
  if(N==290)Key(EKeys::A,false);
  if(N==300&&!Shoulder)Key(G.PerspectiveKey());
  if(N==301&&!Shoulder)Key(G.PerspectiveKey(),false);
  return;
 }
 if(N==21)Key(EKeys::W);
 if(N==52)Key(EKeys::LeftShift);
 if(K==125)Check(G.GetVelocity().Size2D()>580&&G.GetCharacterMovement()->IsMovingOnGround(),TEXT("Sustained grounded sprint"));
 if(K==133)Key(EKeys::SpaceBar);
 if(K==138)Key(EKeys::SpaceBar,false);
 if(K==145)Check(G.GetCharacterMovement()->IsFalling()&&G.GetVelocity().Z>0,TEXT("Upward jump with input"));
 if(K==177)Check(G.GetCharacterMovement()->IsMovingOnGround()&&G.GetVelocity().Size2D()>490,TEXT("Motion maintained past landing"));
 if(K==184)Key(EKeys::LeftShift,false);
 if(K==201)Key(EKeys::LeftMouseButton);
 if(K==245){
  Check(G.Charging&&G.Power>.99f&&G.GetVelocity().Size2D()>100&&G.GetVelocity().Size2D()<170,TEXT("Moving hold at restricted speed"));
  Key(EKeys::LeftMouseButton,false);
 }
 if(K==268)Check(G.TotalShots==1&&G.Launches[0]==1&&!G.Charging,TEXT("Single action delivered"));
 if(K==290)Key(EKeys::W,false);
 if(N==356)Check(G.Screen==EScreen::Run&&G.GetVelocity().Size2D()<1&&G.TotalShots==1,TEXT("Standing after recovery"));
}
