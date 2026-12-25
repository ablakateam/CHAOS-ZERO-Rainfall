// Development-only. Four uninterrupted takes at 30 Hz, cut only on Start.
// No direct KO, animation, root, contact, support or impact FX calls.
const int Take5=N/240,Local5=N%240;
const bool Light5=Take5==3;
if(Local5==0){
 Free=true;
 Start(2099+Take5);
 Follow=false;
 FirstPerson=false;
 ReviewImpact=false;
 Look=FRotator(-8.,0.,0.);
 // Burning wreckage in the distance is part of the scenario before the run.
 // No cue is keyed to the impact or the knockout camera.
 const FVector Street5[]={{360.,515.,0.},{-532.,-210.,0.},{385.,-490.,0.}};
 if(!Light5)Burn(Home+FVector(921.,0.,-Home.Z)+Street5[Take5]);
 const bool Presented5=NativeBody&&(NovaActor6?
    (NativeBody.Get()==NovaBody6.Get()&&NovaBody6&&NovaBody6->IsVisible()&&
     NovaHead6&&NovaHead6->IsVisible()&&NovaOutfit6&&NovaOutfit6->IsVisible()&&
     NovaOutfit6->LeaderPoseComponent.Get()==NovaBody6.Get()):NativeBody->IsVisible());
 Check(Screen==EScreen::Run&&!Crushed&&!Finale5.Active&&!Finale5.AtRest&&
       !Finale5.Recovered&&CrushContacts==0&&Presented5,
       FString::Printf(TEXT("Finale5 take %d reset and live"),Take5));
}
// Resume ordinary input after the light hit so the film also proves return
// of player control. Keep driving through anticipation, never during a fall.
if(Screen==EScreen::Run&&!Crushed&&
   ((Local5<76&&!Finale5.Driven&&!Finale5.Recovering)||(Light5&&Finale5.Recovered))){
 if(Motion5)URunnerBridge5::Input(*this,FVector::ForwardVector,1);
 else{
  GetCharacterMovement()->MaxWalkSpeed=550.f;
  AddMovementInput(FVector::ForwardVector);
 }
}
// The deck ends at X=-2570. Continue running into the rain before
// releasing debris, without changing the weather or runoff function.
if(Local5==(Light5?33:Take5==0?48:42)){
 const FVector Approaches5[]={{0.,-210.,-580.},{210.,0.,-580.},{0.,210.,-580.},{0.,210.,-580.}};
 const FVector Size5=Light5?FVector(95.,65.,14.):FVector(280.,200.,28.);
 const FVector Velocity5=Approaches5[Take5];
 const FVector Running5=GetVelocity()*FVector(1.,1.,0.);
 // Spawn once, in the real lane. Lead the moving capsule by the nominal
 // time to descend to shoulder height. Chaos owns every subsequent pose.
 const FVector Centre5=GetActorLocation()+FVector(0.,0.,515.)+
     (Running5-Velocity5*FVector(1.,1.,0.))*.54;
 Debris("Cube","Masonry",Centre5,Size5,FRotator::ZeroRotator,Velocity5,true);
 auto* Slab5=!Masonry.IsEmpty()&&Masonry.Last().Model.IsValid()?
   Cast<UStaticMeshComponent>(Masonry.Last().Model->GetRootComponent()):nullptr;
 Check(Slab5&&Slab5->IsSimulatingPhysics()&&Running5.Size2D()>100.,
       FString::Printf(TEXT("Finale5 take %d live fall while running"),Take5));
 if(Slab5){
  Slab5->ComponentTags.AddUnique(TEXT("QA_Finale5"));
  Slab5->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
 }
}
if(Local5==239){
 Check(Light5?(Screen==EScreen::Run&&!Crushed&&Finale5.Recovered):
              (Screen==EScreen::Results&&Crushed&&CrushContacts==1&&Finale5.AtRest&&Finale5.Supported),
       FString::Printf(TEXT("Finale5 take %d expected end of uninterrupted take"),Take5));
}
// A second, separately recorded diagnostic lens. No overrides in the
// player reel. Keep a ground-level view under the slab after landing.
if(Reel42=="Finale5"&&FParse::Param(FCommandLine::Get(),TEXT("ZeroFinaleSide5"))){
 ReviewImpact=true;
 ReviewFocus=GetActorLocation();
 ReviewFocus.Z=Home.Z-13.;
 ReviewEye=ReviewFocus+FVector(18.,314.,-42.);
}
