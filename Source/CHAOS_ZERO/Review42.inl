// Real game clock and Master, 30 Hz. The last frame must have reached the
// screenshot delegate before StopRecordingOutput seals the evidence pair.
if(Capture&&!Reel42.IsEmpty()){
 const bool Still=Reel42=="Still",Run=Reel42=="Run",Close=Reel42=="Destruction";
 const bool Dust45=Close&&FParse::Param(FCommandLine::Get(),TEXT("ZeroDustProof45"));
 const bool Wrap=Reel42=="Echo"||Reel42=="Pulse";
 const bool Hud43=Reel42=="Hud"||Reel42=="HudFirst";
 const bool Hands44=Reel42=="Hands"||Reel42=="HandsFirst"||Reel42=="HandsSide";
 const bool JangaReel5=Reel42=="Janga5";
 const bool Gallery6=JangaReel5&&FParse::Param(FCommandLine::Get(),TEXT("ZeroJangaGallery6"));
 const bool Fracture5=Reel42=="Fracture5";
 const bool LookReview5=Reel42=="Look5";
 const bool FullLook6=LookReview5&&FParse::Param(FCommandLine::Get(),TEXT("ZeroLookMovie6"));
 const bool Fracture45=Reel42=="Fracture45";
 const bool Versus=Reel42=="Rival8"||Reel42=="Burial8"||Reel42=="Duel8"||Reel42=="Signs9"||Reel42=="Alley10"||Reel42=="Fall10"||Reel42=="Kill10"||Reel42=="Death10"||Reel42=="Smoke11"||Reel42=="Echo11"||Reel42=="Turns11"||Reel42=="Fate11"||Reel42=="Lens11"||Reel42=="Blow12"||Reel42=="Help12"||Reel42=="Edge13"||Reel42=="Press13"||Reel42=="Study13";
 const bool Stills43=Hud43&&FParse::Param(FCommandLine::Get(),TEXT("ZeroHudStills"));
 const bool PairedHud5=Hud43&&FParse::Param(FCommandLine::Get(),TEXT("ZeroHudPair5"));
 auto HudStill43=[PairedHud5](int32 Sample){
  if(Sample>=600)return Sample==620||Sample==640;
  const int32 Local=Sample%150;
  return Local==28||Local==39||Local==58||Local==79||Local==97||
         (PairedHud5&&(Local==107||Local==119||Local==136));
 };
 int32 Short8=0; // A shorter take for lighting trials.
 if(Versus)FParse::Value(FCommandLine::Get(),TEXT("ZeroFrames8="),Short8);
 const int Count=Short8>0?Short8:Versus?(Reel42=="Rival8"?780:Reel42=="Signs9"?590:Reel42=="Alley10"?448:Reel42=="Fall10"?6*190:Reel42=="Burial8"?840:Reel42=="Kill10"?560:Reel42=="Smoke11"?1200:Reel42=="Echo11"?2950:Reel42=="Fate11"?990:Reel42=="Turns11"?4400:Reel42=="Lens11"?280:Reel42=="Blow12"?900:Reel42=="Help12"?460:Reel42=="Press13"?240:Reel42=="Study13"?420:Reel42=="Edge13"?(FParse::Param(FCommandLine::Get(),TEXT("ZeroTake10=0"))?1121:FParse::Param(FCommandLine::Get(),TEXT("ZeroTake10=4"))?3361:2081):Reel42=="Death10"?420:2700):LookReview5?CZLook5::End:Reel42=="Finale5"?960:Gallery6?26*90:JangaReel5?16*90:Fracture5?20*60:Dust45?300:Fracture45?16*60:Hands44?600:Reel42=="FaceB1"?240:Hud43?660:Reel42=="Knees"?990:Still?96:Run||Reel42=="Nova"?2700:Close?900:
  Reel42=="Attract5"?2700:Reel42=="Echo"?2250:Reel42=="Menu11"?3620:Reel42=="Settings13"?620:Reel42=="Recall13"?1800:Reel42=="Pulse"?3300:Reel42=="Probe"?360:1800;
 if(Frame>=Count){
  if(Frame==Count){
   if(Reel42=="Attract5")Check(ProofCinema5(true),TEXT("Five GPU backgrounds and uninterrupted menu navigation"));
   if(PairedHud5)Check(FinishHudPairs5(),TEXT("34 synchronized scene and Slate pairs"));
   UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
   Check(FilmFrames==((LookReview5&&!FullLook6)?CZLook5::Expected:Stills43?(PairedHud5?34:22):Still?1:Wrap?0:Count),FString::Printf(TEXT("%s / %d captured"),*Reel42,FilmFrames));
   if(Versus&&Body12)for(int32 Who=0;Who<2;++Who)if(Body12->Worst[Who].Frames)Report+=Body12->Sum(Who)+TEXT("\n");
   if(Topples10&&Topples10->Overlap13.Frames)Report+=Rigid13::Tell(Topples10->Overlap13)+TEXT("\n");
   if(Topples10)Report+=FString::Printf(TEXT("Debris13 light bodies at once %d of %d, heavy %d of %d, laid %d, manners %d %d %d %d %d %d, smoke cost %.1f, solver at most %.1f ms, worst step %.2f ms: hit %.1f copy %.1f release %.1f crumble %.1f pose %.1f signs %.1f slabs %.1f dust %.1f wall %.1f loose %.1f\n"),Topples10->Scatter.PeakSolid13,Rigid13::Loose(*this),
     PeakFalls,Rigid13::Falls(*this),Topples10->Scatter.Laid,Topples10->Manners13[0],Topples10->Manners13[1],Topples10->Manners13[2],Topples10->Manners13[3],Topples10->Manners13[4],Topples10->Manners13[5],Pall11?Pall11->Cost:0.,Warden13?Warden13->Worst:0.f,Topples10->WorstMs,Topples10->PartMs[0],Topples10->PartMs[1],Topples10->PartMs[2],Topples10->PartMs[3],Topples10->PartMs[4],Topples10->PartMs[5],Topples10->PartMs[6],Topples10->PartMs[7],Topples10->PartMs[8],Topples10->PartMs[9]);
   // A burial is shown slower than the 30 Hz capture step.
   if(!Versus||Reel42=="Rival8")Check(FMath::Abs(Clock-Count/30.f)<.09f,"30 Hz game clock");
   if(Dust45){
    const bool Control45=FParse::Param(FCommandLine::Get(),TEXT("ZeroDustControl45"));
    Check(GroundTimeouts45==0,FString::Printf(TEXT("Ground pulse forced stops %d"),GroundTimeouts45));
    Check(GroundPulses45>0&&GroundSprites45==(Control45?0:GroundPulses45),
     FString::Printf(TEXT("Ground pulses %d via JangaFX %d control %d"),GroundPulses45,GroundSprites45,int(Control45)));
   }
   if(Fracture5)Check(PeakFalls>0&&PeakFalls<=Rigid13::Falls(*this)&&!Crushed&&Screen==EScreen::Run,
    FString::Printf(TEXT("Fracture5 peak %d reserved bodies, player clear"),PeakFalls));
   if(Fracture45)Check(PeakFalls>0&&PeakFalls<=Rigid13::Falls(*this)&&!Crushed&&Screen==EScreen::Run,
    FString::Printf(TEXT("Fracture45 peak %d active structural bodies, player clear"),PeakFalls));
   Check(TitleBook&&TitlePanel&&NativeBody&&NativeBody->GetAnimInstance(),"Title and Nova runtime assets");
   if(NovaActor6){
    Check(NovaBody6&&NovaHead6&&NovaBody6->IsVisible()&&(NovaHead6->IsVisible()!=InFirst())&&
          !NovaActor6->IsHidden()&&NativeBody==NovaBody6&&NovaHead6->GetPostProcessInstance()&&
          NovaBody6->GetAnimInstance()&&NovaHead6->GetAnimInstance()&&
          !BodyRows6.IsEmpty()&&!FaceRows6.IsEmpty(),TEXT("Assembled Nova7 live body and postprocess on the character mesh"));
   }else if((Reel42=="FaceB1"||Reel42=="Probe")&&NativeBody&&NativeBody->GetSkeletalMeshAsset()){
    const auto* Mesh43=NativeBody->GetSkeletalMeshAsset();
    if(Reel42=="FaceB1"){
     const bool Detail5=NovaStyle5::Detail();
     const FString Path5=Detail5?TEXT("/Game/Zero/B15/SK_NovaB1.SK_NovaB1"):TEXT("/Game/Zero/B1/SK_NovaB1.SK_NovaB1");
     Check(Mesh43->GetPathName()==Path5&&Mesh43->GetMorphTargets().Num()==(Detail5?12:8),
       Detail5?"B15 live mesh and twelve expressions":"B1 live mesh and eight expressions");
     Check(!Opening36()&&NativeBody->GetPredictedLODLevel()==0,"Title lens outside prologue at LOD0");
    }else if(GetNameSafe(Mesh43)==TEXT("SK_NovaB1")){
     Check(Screen==EScreen::Run&&Mesh43->GetLODNum()>1&&NativeBody->GetPredictedLODLevel()==1,
           FString::Printf(TEXT("B1 gameplay LOD %d"), NativeBody->GetPredictedLODLevel()));
    }
   }
   if(Hands44||Reel42=="Knees"){
    Check(NativeBody&&NativeBody==NovaBody6&&NativeBody->IsVisible()&&NativeBody->GetAnimInstance()&&
        NativeBody->GetAnimInstance()->GetClass()->GetName()==TEXT("SandboxCharacter_CMC_ABP_C")&&
        GetMesh()&&!GetMesh()->GetSkeletalMeshAsset()&&!GetMesh()->GetAnimInstance(),
        "Native CMC graph on visible MetaHuman");
    Check(Source5&&Source5->GetMesh()==NativeBody.Get()&&!Source5->IsHidden()&&!NativeBody->bHiddenInGame&&
        NativeBody->IsComponentTickEnabled()&&
        NativeBody->VisibilityBasedAnimTickOption==EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones&&
        HasNovaMesh(),"One active body on the original CMC character");
   }
   Check(Failures42==0&&Clips.Num()==245,FString::Printf(TEXT("Audio failures %d, clips %d"),Failures42,Clips.Num()));
   Check(Inside11==0,FString::Printf(TEXT("The lens was never inside a visible body, %d frames"),Inside11));
   Phase=91;
   Save();
  }
  // Allow the last partial mixer block to render. Exports use the exact
  // picture duration. The extra tail remains available in the original WAV.
  if(Frame==Count+1&&!Still)RecordMix43(false);
  if(++Frame>Count+24)FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
  return;
 }
 if(Frame==0&&!Wrap){
  FilmHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this,Still,Hud43,Stills43,HudStill43,PairedHud5,Hands44,FullLook6,Count,Buffer44=MakeShared<FString>(),StripBuffer7=MakeShared<FString>()](int32 W,int32 H,const TArray<FColor>& Px){
   if(Reel42=="Attract5")SampleCinema5();
   if(NovaActor6)SampleNova6();
   if(FullLook6||(NovaActor6&&(Reel42=="FaceB1"||Reel42=="Knees"))){
#include "Lens38.inl"
   }
#include "GarmentExposure5.inl"
   if((Hands44||Reel42=="Knees")&&NativeBody&&NativeBody->GetSkeletalMeshAsset())RecordNativePose();
   if(Hands44){
#include "Lens38.inl"
#include "Hands44.inl"
#include "Strips7.inl"
   }
   if(Reel42=="Finale5"){
#include "Lens38.inl"
#include "FinaleExposure5.inl"
   }
#include "LookExposure5.inl"
   if(Hands44||Hud43||Reel42=="Finale5"||CaptureRainHUD()){
    int32 ExpectedX=0,ExpectedY=0;
    PC->GetViewportSize(ExpectedX,ExpectedY);
    FParse::Value(FCommandLine::Get(),TEXT("ResX="),ExpectedX);
    FParse::Value(FCommandLine::Get(),TEXT("ResY="),ExpectedY);
    if(W!=ExpectedX||H!=ExpectedY||Px.Num()!=W*H){
     Report+=FString::Printf(TEXT("FAIL frame %d expected %dx%d, received %dx%d\n"),Frame-1,ExpectedX,ExpectedY,W,H);
     ++Failures;return;
    }
   }
   if(Hud43&&HudStill43(Frame-1)){
    if(PairedHud5&&!WriteHudPair5(Frame-1,W,H)){
     Report+=FString::Printf(TEXT("FAIL unmatched world/Slate frame %d\n"),Frame-1);
     ++Failures;
    }
    const FString Shot=Folder/FString::Printf(TEXT("HUD_%05d.png"),Frame-1);
    if(!FImageUtils::SaveImageByExtension(*Shot,FImageView(Px.GetData(),W,H),-1)){++Failures;return;}
    if(Stills43){++FilmFrames;return;}
   }
   const FString Path=Folder/(Still?FString("Title.png"):FString::Printf(TEXT("frame_%05d.jpg"),Frame-1));
   if(Px.Num()==W*H&&FImageUtils::SaveImageByExtension(*Path,FImageView(Px.GetData(),W,H),Still?-1:96))++FilmFrames;
  });
 }
 const int N=Frame++;
 if(Reel42=="Attract5")ProofCinema5(false);
 if(N==0&&Reel42=="FaceB1"&&NativeBody){
  if(NovaActor6&&FParse::Param(FCommandLine::Get(),TEXT("ZeroStreet6"))){
   Free=true;Start(2099);Follow=FirstPerson=false;Look=FRotator(0,0,0);
  }
  // Diagnostics never alter ordinary gameplay or menu capture.
  int Hide43=-1;
  if(FParse::Value(FCommandLine::Get(),TEXT("ZeroHideSection="),Hide43)&&Hide43>=0&&Hide43<NativeBody->GetNumMaterials())
   NativeBody->ShowMaterialSection(Hide43,Hide43,false,0);
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroNoCast43")))NativeBody->SetCastShadow(false);
 }
 if(Versus){
#include "DuelReview8.inl"
 }else if(LookReview5){
#include "LookReview5.inl"
 }else if(Hud43||Hands44){
#include "Hud43.inl"
 }else if(JangaReel5){
#include "JangaReview5.inl"
 }else if(Fracture5){
#include "FractureReview5.inl"
 }else if(Fracture45){
#include "FractureReview45.inl"
 }else if(Reel42=="Finale5"){
#include "FinaleReview5.inl"
 }else if(Reel42=="Recall13"){
  Reel13(N,Count,Dt);
 }else if(Reel42=="Knees"){
  // Real character input and capsule, without synthetic bone positions.
  if(!N){Free=true;Start(2099);Follow=false;Look=FRotator(-8.,0.,0.);}
  if(!N&&FParse::Param(FCommandLine::Get(),TEXT("ZeroKneesEye5")))FirstPerson=true;
  auto Move=[this](FVector Axis,float Speed){
   if(Motion5){
    URunnerBridge5::Input(*this,Axis,Speed<200.f?0:1);
    return;
   }
   GetCharacterMovement()->MaxWalkSpeed=Speed;
   AddMovementInput(Axis);
  };
  if(N>=30&&N<112)Move(FVector::ForwardVector,175.f);
  if((N>=147&&N<197)||(N>=395&&N<445))Move(FVector::ForwardVector,550.f);
  auto Spin=[&](int Begin,int End,double Turn){
   if(N>=Begin&&N<End)Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Turn/(End-Begin));
  };
  Spin(224,353,360.);Spin(472,601,-360.);
  if(N>=640&&N<742)Move(FVector::RightVector*((N-640)/17%2?-1.:1.),315.f);
  if(N>=754&&N<810){Move(FVector::ForwardVector,360.f);if(N==769)Jump();}
  Spin(825,957,94.);
  if(FParse::Param(FCommandLine::Get(),TEXT("ZeroSide43"))){
   ReviewImpact=true;
   ReviewFocus=GetActorLocation()-FVector(0.,0.,9.);
   // The 401 cm rail crossed a storefront at F167. Keep a matched
   // horizontal field of view by shortening the boom and widening the lens.
   ReviewEye=ReviewFocus+FVector(-25.,286.,6.5);
  }
  if(N==Count-1){
   Check(!Crushed&&Screen==EScreen::Run,"Traversal stayed live");
   Check(Wear[19].IsValid()&&Wear[19]->GetRootComponent()->GetAttachParent()==(NovaBody6?NovaBody6:NativeBody)&&
         Wear[19]->GetAttachParentSocketName()==(NovaBody6?TEXT("pelvis"):TEXT("Pouch_R")),"Pouch socket on visible body");
  }
 }else if(!N&&!Run&&!Close&&Reel42!="Pulse")Score42(0);
 if((Run||Close||Reel42=="Pulse")&&N==0){
  Free=true;Start(2099);Follow=false;Look=FRotator(-6,0,0);
 }
 if(Still&&N==92){
  Check(TitlePanel&&TitlePanel->IsVisible(),"Visible Slate panel");
  for(int I=0;TitlePanel&&I<Rows();++I){
   const FVector2D Cell11=TitleCell(I),Board11=TitlePanel->GetCurrentDrawSize()*.5;
   const FVector Local(0,Board11.X-Cell11.X,Board11.Y-Cell11.Y);
   FVector2D Cursor;
   const bool OnScreen=PC->ProjectWorldLocationToScreen(TitlePanel->GetComponentTransform().TransformPosition(Local),Cursor);
   Check(OnScreen&&HitTitle(Cursor.X,Cursor.Y)==I,FString::Printf(TEXT("Panel cell %d at %.1f %.1f"),I,Cursor.X,Cursor.Y));
  }
 }
 if(Reel42=="Menu11"){
#include "MenuReview11.inl"
 }
 if(Reel42=="Settings13")Reel13(N,Count,Dt);
 if(Reel42=="FaceB1"&&(N==106||N==190)){Row=(Row+1)%Rows();Sound("Navigate",{},.5f,4);}
 if(Reel42=="Title"||Reel42=="Probe"){
  if((Reel42=="Title"&&(N==247||N==286||N==335))||(Reel42=="Probe"&&(N==40||N==70||N==99))){Row=(Row+1)%Rows();Sound("Navigate",{},.5f,4);}
 }
 if(Run||Close||Reel42=="Probe"){
  if(Reel42=="Probe"&&N==125){Free=true;Start(2099);Follow=false;}
  if(Reel42=="Probe"&&N>128&&N<323){AddMovementInput(FVector::ForwardVector);if(N==199)Jump();}
  if(Run||Close){
   auto Walk42=[&](FVector To42,float Speed42,float Pitch42){
    const FVector Heading42=(To42-GetActorLocation()).GetSafeNormal2D();
    const double Remaining42=FVector::Dist2D(To42,GetActorLocation());
    if(Remaining42<12.)return;
    GetCharacterMovement()->MaxWalkSpeed=FMath::Min(Speed42,float(Remaining42*5.));
    AddMovementInput(Heading42);
    Look=FMath::RInterpTo(Look,FRotator(Pitch42,Heading42.Rotation().Yaw,0),Dt,4.2f);
   };
   auto Cast42=[&](int Tick42,int Slot42,FVector Goal42,bool Wire42=false){
    if(!Tick42&&Tool!=Slot42)Equip(Slot42);
    if(Tick42<0||Tick42>69||Crushed)return;
    if(Tick42<20){Look=FMath::RInterpTo(Look,(Goal42-GetActorLocation()).Rotation(),Dt,6.f);return;}
    Charging=true;Power=FMath::Min(1.f,(Tick42-19)/42.f);
    AimAt(Goal42);
    // The conductors are swept against the projectile, not the camera ray.
    // Aim the normal input using the moving span, hand origin and parallax.
    // Do not edit a spawned projectile, force a contact or queue a collapse.
    if(Wire42&&Life37&&Power>=.99f){
     for(const auto& L42:Life37->Lines)if(L42.Row==-2&&L42.Age<0.f){
      FMinimalViewInfo Lens42;
      for(int Iter42=0;Iter42<5;++Iter42){
       CalcCamera(0,Lens42);
       const FVector Hand42=Origin(),Speed42=VelocityFor(Power);
       if(Speed42.X<1000.)break;
       const double Time42=(Goal42.X-Hand42.X)/Speed42.X;
       const FVector Lead42=L42.At(3,0,1,Life37->WindAt(StreetClock+.078+Time42));
       const double Fly42=(Lead42.X-Hand42.X)/Speed42.X;
       const FVector Pred42=Hand42+Fly42*Speed42-FVector(0,0,.5*Gravity(Tool)*Fly42*(Fly42+1./120.));
       Look.Pitch+=FMath::RadiansToDegrees(FMath::Atan2(Lead42.Z-Pred42.Z,FVector::Dist(Lead42,Hand42)))*.84;
      }
      CalcCamera(0,Lens42);break;
     }
    }
    if(Tick42==69)Throw();
   };
   if(Run&&N<630){
    // Walk both ways along the grilles at x=-3300,-3000,-2700. Keep the
    // inside boot on the paving and clear the barrier at the far end.
    if(N<83)Walk42({-3475,-512,0},231,-18);
    else if(N<196)Walk42({-2750,-514,0},209,-22);
    else if(N<299)Walk42({-3460,-509,0},243,-20);
    else if(N<457)Walk42({-585,32,0},585,-11);
    else Walk42(Home,566,-10);
    if(N==373||N==539)Jump();
   }
   if(Run&&N>=630&&N<1650){
    const int Index42=(N-630)/170,T42=(N-630)%170;
    // Asphalt, van, hydrant, mast, litter and the live overhead service.
    // Keep the same street and all earlier damage for the entire sequence.
    const FVector Goals42[]={{-2670,-48,0},{-2518,416,112},{-3772,-603,61},{-3640,-595,250},{-2749,-681,63},{-1953,0,945}};
    constexpr int Tools42[]={0,1,1,3,2,1};
    Cast42(T42,Tools42[Index42],Goals42[Index42],Index42==5);
    if(T42==168){
     const bool WireHit42=Life37&&Life37->Lines.ContainsByPredicate([](const auto& L42){return L42.Swept;});
     Report+=FString::Printf(TEXT("Route frame %d tool %d releases %d returns %d direct props %d hydrants %d swept wire %d\n"),
       N,Tool,ReleaseSamples[Tool],Returns,DirectProps,Jets.Num(),int(WireHit42));
    }
   }
   if(Close||N>=1650){
    const bool Far42=Run&&N>=2210;
    const int T42=Close?N:N-(Far42?2210:1650);
    if(T42==0){
     if(Run)Start(2099);
     ReviewTower44=INDEX_NONE;
     Follow=false;
     if(Far42)SetActorLocation(FVector(-4330,190,97),false,nullptr,ETeleportType::TeleportPhysics);
    }
    // An unobstructed five-block sightline below both elevated platforms.
    const FVector Wall42=Far42?FVector(1380,-880,787):FVector(-1450,-880,925);
    Cast42(T42,Far42?1:0,Wall42);
    if(!Far42&&T42>=80&&T42<145){
     // Clear the falling facade under character movement while keeping it in view.
     GetCharacterMovement()->MaxWalkSpeed=490;
     const FVector Safe42=Run?FVector(-4180,260,97):FVector(-3490,407,97);
     if(FVector::Dist2D(Safe42,GetActorLocation())>16)
      AddMovementInput((Safe42-GetActorLocation()).GetSafeNormal2D());
    }
    if(T42>110){
     const double Pitch42=Far42?(T42<223?12.:-2.):(T42<202?22.:-11.);
     Look=FMath::RInterpTo(Look,FRotator(Pitch42,Far42?-10.:-24.,0),Dt,2.5f);
    }
    if(T42==244){
     // Observe the tower actually queued by this contact. Different release
     // poses can send the same route to either neighbouring section.
     const auto* Tower42=City.IsValidIndex(ReviewTower44)?&City[ReviewTower44]:nullptr;
     if(Tower42&&(Tower42->Type!=EBlockType::Tower||!Tower42->Down))Tower42=nullptr;
     Report+=FString::Printf(TEXT("Route contact section %d queued and down %d\n"),ReviewTower44,int(Tower42!=nullptr));
     const double Range42=Tower42?FVector::Dist(Eye,Tower42->P)*.01:0.;
     Check(Tower42&&Towers>0&&(Far42?Range42>40.:Range42<=40.)&&FloorContacts>0,
      FString::Printf(TEXT("Route frame %d %s facade, %.2f m, %d towers, %d falling body contacts"),
       N,Far42?TEXT("far"):TEXT("near"),Range42,Towers,FloorContacts));
    }
    if(Run&&!Far42&&T42>=249&&T42<552&&!Crushed){
     // Approach only after the cascade. Pick reachable, walkable surfaces
     // from the actual rubble batches, without changing geometry or position.
     const FVector Around42(-4120.,-440.,0.);
     FVector Step42(-3620.,-420.,0.);
     double Best42=1.e12;
     for(const auto& A42:Ruins)if(A42.IsValid()){
      auto* Batch42=Cast<UInstancedStaticMeshComponent>(A42->GetRootComponent());
      if(!Batch42||!Batch42->IsVisible()||!Batch42->GetStaticMesh()||!Batch42->ComponentHasTag(TEXT("Rubble")))continue;
      for(int I42=0;I42<Batch42->GetInstanceCount();++I42){
       FTransform Tx42;if(!Batch42->GetInstanceTransform(I42,Tx42,true))continue;
       const auto Bounds42=Batch42->GetStaticMesh()->GetBounds().TransformBy(Tx42);
       const FVector P42=Bounds42.Origin;
       const double Top42=P42.Z+Bounds42.BoxExtent.Z;
       if(Top42<.6||Top42>8||P42.Y<-498||P42.Y>-255||P42.X<-4200||P42.X>-3250)continue;
       if(T42==249)Report+=FString::Printf(TEXT("Loose stone %s (cm)\n"),*P42.ToString());
       // Prefer the closest low gravel patch on the open approach.
       // Never teleport to a fragment or manufacture a foot contact.
       const double Cost42=FVector::Dist2D(Around42,P42)+8.*Top42+
        (Batch42->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block?600.:0.);
       if(Cost42<Best42){Best42=Cost42;Step42=P42;}
      }
     }
     const FVector Approach42=(Step42-Around42).GetSafeNormal2D();
     if(T42%12==0)Report+=FString::Printf(TEXT("Approach %d: %s\n"),T42,*GetActorLocation().ToString());
     if(T42==249)Report+=FString::Printf(TEXT("Rubble approach from %s to %s (cm)\n"),*GetActorLocation().ToString(),*Step42.ToString());
     // The slab has a broad hull that blocks the straight path. Skirt the
     // street edge and cross the patch twice, once in each direction.
     if(T42<310)Walk42(Around42,413.f,-19.f);
     else if(T42<399)Walk42(Step42+Approach42*156.+FVector(0.,-10.,0.),248.f,-25.f);
     else if(T42<473)Walk42(Around42+FVector(0.,54.,0.),264.f,-25.f);
     else Walk42(Step42+Approach42*264.,452.f,-18.f);
    }
    if(Dust45&&T42>81&&!FParse::Param(FCommandLine::Get(),TEXT("ZeroDustFly45"))){
     // The fly-through hides the ground as slabs approach the lens. Keep
     // the same player path and sound events, observe from street level.
     ReviewImpact=true;
     ReviewEye=FVector(-4090.,-142.,225.);
     ReviewFocus=FVector(-2540.,-394.,150.);
    }else if(Close&&T42>105){
     ReviewImpact=true;
     const double Arc42=FMath::SmoothStep(105.,750.,double(T42));
     const double In42=FMath::SmoothStep(105.,160.,double(T42));
     ReviewEye=FMath::Lerp(Eye,FVector(-3450.+1630.*Arc42,335.+135.*sin(Arc42*PI),615.+365.*FMath::SmoothStep(.08,.82,Arc42)),In42);
     ReviewFocus=FMath::Lerp(Eye+Look.Vector()*2200.,FVector(-2280,-635,836.-738.*FMath::SmoothStep(118.,237.,double(T42))),In42);
    }
   }
   if(N==Count-1){
    if(Run){
     Check(ReleaseSamples[0]&&ReleaseSamples[1]&&ReleaseSamples[2]&&ReleaseSamples[3]&&Returns>0,"All tools released and boomerang caught");
     for(FString Name42:{"Wet","Sprint","Puddle","Deep","Grate","Rubble","Contact","Hydrant_Burst","Hydrant_Jet_Loop","Cable_Snap","Blast_04_Horizon"})
      Report+=FString::Printf(TEXT("Route event %s %s\n"),*Name42,Previous42.Contains(Name42)?TEXT("observed"):TEXT("missing"));
    }
    Check(Repeat42==0,"No adjacent repeat in multi-variant sound families");
   }
  }
 }
 if(!Wrap&&(!Still||N==Count-1)&&(!Stills43||HudStill43(N))&&(!LookReview5||FullLook6||CZLook5::Expose(N))){
  const bool IncludeUI=Reel42=="Finale5"?!ReviewImpact:Hands44?ShowRainHUD():CaptureRainHUD()&&!(Hud43&&FParse::Param(FCommandLine::Get(),TEXT("ZeroHudPlate")));
  if(PairedHud5&&HudStill43(N))RequestHudPair5(N);
  FScreenshotRequest::RequestScreenshot(Folder/TEXT("Movie.png"),IncludeUI,false);
 }
 return;
}
