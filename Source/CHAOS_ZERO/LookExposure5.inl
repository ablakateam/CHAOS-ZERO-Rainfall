// In the existing OnScreenshotCaptured callback, before the generic JPEG.
// The camera manager's final cache is sampled at the exposure itself.
if(Reel42=="Look5"){
 const int32 Index5=int32(Frame)-1;
 if(!PC||!PC->PlayerCameraManager||!NativeBody||!NativeBody->GetSkeletalMeshAsset()||
    !Rim.IsValid()||!Fill.IsValid()||Index5<0||Index5>=CZLook5::End||
    (FullLook6?FilmFrames!=Index5:!CZLook5::Expose(Index5))||
    W!=1920||H!=1080||Px.Num()!=W*H){
  ++Failures;Report+=TEXT("FAIL Look5 exposure outside schedule or wrong viewport\n");return;
 }
 const auto& View5=PC->PlayerCameraManager->GetCameraCacheView();
 const auto& Shot5=CZLook5::At(Index5);
 const auto& Grade5=View5.PostProcessSettings;
 const bool NoGrade5=FParse::Param(FCommandLine::Get(),TEXT("ZeroNoLUT5"));
 const bool Applied5=LookLUT5&&Grade5.bOverride_ColorGradingLUT&&Grade5.bOverride_ColorGradingIntensity&&
   Grade5.ColorGradingLUT.Get()==LookLUT5.Get()&&FMath::IsNearlyEqual(Grade5.ColorGradingIntensity,1.f)&&
   FMath::IsNearlyEqual(View5.PostProcessBlendWeight,1.f);
 // The diagnostic lock retains all authored focal lengths. The live
 // post-contact lens blends to gameplay FOV, verified from sight7.csv.
 const bool Follow7=FullLook6&&Index5>=CZLook5::Shots[9].Begin&&Crushed&&Finale5.Active&&
    !FParse::Param(FCommandLine::Get(),TEXT("ZeroLockedLook7"));
 const bool FovOk7=FMath::IsFinite(View5.FOV)&&(Follow7?(View5.FOV>=45.f&&View5.FOV<=90.f):
    FMath::Abs(View5.FOV-Shot5.HFov)<=.025f);
 if(Applied5==NoGrade5||(!Applied5&&Grade5.bOverride_ColorGradingLUT&&Grade5.ColorGradingLUT.Get())||
    !FovOk7||View5.bUseFirstPersonParameters||ShowRainHUD()){
  ++Failures;Report+=FString::Printf(TEXT("FAIL Look5 lens/LUT at %d\n"),Index5);return;
 }
 const FVector ViewAt5=View5.Location;
 const FRotator ViewRot5=View5.Rotation;
 const FVector BodyAt5=GetActorLocation();
 const FString Image5=FullLook6?FString::Printf(TEXT("frame_%05d.jpg"),Index5):FString::Printf(TEXT("look_%05d.png"),Index5);
 FString Row5;
 if(!FilmFrames)Row5=TEXT("target,frame,engine,clock_s,width,height,image,x,y,z,pitch,yaw,roll,hfov,lut,intensity,")
   TEXT("actor_x,actor_y,actor_z,speed,crushed,guard,lookup,age,rest,supported,contacts,props,towers,mesh,visible,")
   TEXT("mesh_path,lod,hood_x,hood_y,hood_z,chest_x,chest_y,chest_z,left_x,left_y,left_z,right_x,right_y,right_z,")
   TEXT("rim_visible,rim_intensity,rim_color,rim_x,rim_y,rim_z,fill_visible,fill_intensity,fill_color,fill_x,fill_y,fill_z,")
   TEXT("splash,scene5,asphalt,rain09,fog_density,fog_low,volumetric,extinction,steam_count,steam_scale_z,")
   TEXT("signs,mean_voltage,bloom,bloom_threshold,ssr,ssr_roughness\n");
 Row5+=FString::Printf(TEXT("%s,%d,%llu,%.7f,%d,%d,%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%s,%.6f,"),
   Shot5.Name,Index5,(unsigned long long)GFrameCounter,double(Clock),W,H,*Image5,
   ViewAt5.X,ViewAt5.Y,ViewAt5.Z,ViewRot5.Pitch,ViewRot5.Yaw,ViewRot5.Roll,double(View5.FOV),
   Applied5?*LookLUT5->GetName():TEXT("none"),Applied5?double(Grade5.ColorGradingIntensity):0.);
 Row5+=FString::Printf(TEXT("%.6f,%.6f,%.6f,%.5f,%d,%.6f,%.6f,%.6f,%d,%d,%d,%d,%d,%s,%d"),
   BodyAt5.X,BodyAt5.Y,BodyAt5.Z,double(GetVelocity().Size2D()),int(Crushed),double(Finale5.Guard),
   double(Finale5.LookUp),double(Finale5.Age),int(Finale5.AtRest),int(Finale5.Supported),
   int(CrushContacts),int(DirectProps),int(Towers),*GetNameSafe(NativeBody->GetSkeletalMeshAsset()),
   int(PresentedBody()&&PresentedBody()->IsVisible()));
 Row5+=FString::Printf(TEXT(",%s,%d"),*NativeBody->GetSkeletalMeshAsset()->GetPathName(),NativeBody->GetPredictedLODLevel());
 auto AddXYZ5=[&Row5](const FVector& X5){Row5+=FString::Printf(TEXT(",%.5f,%.5f,%.5f"),X5.X,X5.Y,X5.Z);};
 for(const TCHAR* Joint5:{TEXT("head"),TEXT("spine_05"),TEXT("hand_l"),TEXT("hand_r")}){
  const FName Bone5(Joint5);
  if(NativeBody->GetBoneIndex(Bone5)==INDEX_NONE){++Failures;Report+=TEXT("FAIL missing Look5 joint\n");return;}
  AddXYZ5(NativeBody->GetBoneLocation(Bone5));
 }
 const FRotator Basis5(0.,Look.Yaw+(Inspect?Turn:0.),0.);
 for(const auto* Lamp5:{Rim.Get(),Fill.Get()}){
  Row5+=FString::Printf(TEXT(",%d,%.4f,%s"),int(Lamp5->IsVisible()),double(Lamp5->Intensity),*Lamp5->LightColor.ToHex());
  AddXYZ5(Basis5.UnrotateVector(Lamp5->GetComponentLocation()-BodyAt5));
 }
 const auto* Fog5=Haze.Get();
 const auto* Asphalt5=Finishes.FindRef(TEXT("Asphalt")).Get();
 const auto* Rain5=Finishes.FindRef(TEXT("Rain09")).Get();
 if(!Fog5||!Asphalt5||!Rain5){++Failures;Report+=TEXT("FAIL Look5 atmosphere or road missing\n");return;}
 int32 SteamCount5=0,SignCount5=0;
 double SteamZ5=0.,Voltage5=0.;
 if(Life37)for(const auto& Vent5:Life37->Vents){
  if(const auto* Jet5=Vent5.Get();Jet5&&Jet5->IsActive()){
   SteamZ5+=Jet5->GetComponentScale().Z;
   ++SteamCount5;
  }
 }
 for(const auto& Sign5:Circuits){
  if(auto* Face5=Sign5.Face.Get();Face5&&City.IsValidIndex(Sign5.Section)&&!City[Sign5.Section].Down){
   Voltage5+=Face5->K2_GetScalarParameterValue(TEXT("Voltage"));
   ++SignCount5;
  }
 }
 Row5+=FString::Printf(TEXT(",%d,%d,%s,%s,%.5f,%.5f,%d,%.5f,%d,%.6f,%d,%.6f,%.5f,%.5f,%.5f,%.5f\n"),
   int(Finale5.Splashed),int(SceneOptics5),*Asphalt5->GetPathName(),*Rain5->GetPathName(),
   double(Fog5->FogDensity),double(Fog5->SecondFogData.FogDensity),int(Fog5->bEnableVolumetricFog),
   double(Fog5->VolumetricFogExtinctionScale),SteamCount5,SteamCount5?SteamZ5/SteamCount5:-1.,
   SignCount5,SignCount5?Voltage5/SignCount5:-1.,
   Grade5.bOverride_BloomIntensity?double(Grade5.BloomIntensity):-1.,
   Grade5.bOverride_BloomThreshold?double(Grade5.BloomThreshold):-1.,
   Grade5.bOverride_ScreenSpaceReflectionIntensity?double(Grade5.ScreenSpaceReflectionIntensity):-1.,
   Grade5.bOverride_ScreenSpaceReflectionMaxRoughness?double(Grade5.ScreenSpaceReflectionMaxRoughness):-1.);
 // The continuous take uses the regular movie JPEG writer below this
 // include. Keep the same camera and grade checks at every exposure.
 if((!FullLook6&&!FImageUtils::SaveImageByExtension(*(Folder/Image5),FImageView(Px.GetData(),W,H),-1))||
    !FFileHelper::SaveStringToFile(Row5,*(Folder/TEXT("look5.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
      &IFileManager::Get(),FilmFrames?uint32(FILEWRITE_Append):0u)){
  ++Failures;Report+=TEXT("FAIL Look5 image or lens trace write\n");return;
 }
 if(!FullLook6){++FilmFrames;return;}
}
