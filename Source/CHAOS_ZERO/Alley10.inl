 // R10. Included after Brands9.inl. The yards behind the avenue: parody signs, murals, gang tags.
 // Every fitting belongs to the building that carries it. Art: Scripts/Alley10.py, Murals10.py, NeonMeshes10.py.
 if(!MeshFor("Neon10A")||!Mat("Mem100")||!Mat("Mur100")||!Mat("Fly10")){
  UE_LOG(LogTemp,Error,TEXT("Alley art missing. Import with Scripts/ImportAlley10.py"));
 }else{
  // One wall. U runs along Axis in world centimetres, D leaves the wall, Z is the height.
  struct FWall10 {int Part;FVector Base,Axis,Out;};
  static const FLinearColor Box10[]={{.22f,.42f,1.f},{1.f,.22f,.62f},{1.f,.48f,.72f},{1.f,.58f,.14f},{1.f,.74f,.42f},{.45f,.88f,1.f},{.14f,.92f,.72f},{.50f,.74f,1.f}};
  static const FLinearColor Rod10[]={{1.f,.18f,.55f},{1.f,.66f,.24f},{1.f,.55f,.14f},{.52f,1.f,.14f},{.45f,.24f,1.f},{.55f,.76f,1.f},{.62f,.30f,1.f},{.20f,.42f,1.f}};
  static const FLinearColor Gas10[]={{1.f,.32f,.10f},{.14f,.78f,1.f},{1.f,.42f,.10f},{1.f,.12f,.07f},{.22f,1.f,.20f},{1.f,.10f,.48f},{1.f,.08f,.05f},{.50f,.16f,1.f}};
  auto Own10=[&](const FVector& O){
   for(int I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&City[I].P.Equals(O,1.))return I;
   return int(INDEX_NONE);
  };
  auto On10=[](const FWall10& W10,double U,double Z,double D){return W10.Base+W10.Axis*U+W10.Out*D+FVector(0,0,Z);};
  auto Flat10=[](const FVector& Out){return FRotationMatrix::MakeFromXZ(FVector::UpVector^Out,Out).Rotator();};
  auto Bar10=[&](const FWall10& W10,const FString& M,double U,double Z,double D,double Wide,double Deep,double Tall,bool Hit=false){
   Box(M,On10(W10,U,Z,D),W10.Axis.GetAbs()*Wide+W10.Out.GetAbs()*Deep+FVector(0,0,Tall),Hit);
  };
  auto Glow10=[&](const FVector& P10,const FLinearColor& Tint,float Power10,float Reach,float Length10){
   auto* L=Light(P10,Tint,Power10,Reach);
   L->SetSourceRadius(20.f);L->SetSourceLength(Length10);L->SetVolumetricScatteringIntensity(.16f);
   // Nobody sees these yards from the avenue.
   L->MaxDrawDistance=5200.f;L->MaxDistanceFadeRange=900.f;L->MarkRenderStateDirty();
   return L;
  };
  auto Spray10=[&](const FWall10& W10,const FString& Finish,double U,double Z,double Wide10,double Tall,int Order,int Cell=-1,double Deep=46.){
   auto* D=NewObject<UDecalComponent>(Block);D->SetupAttachment(Anchor);
   if(Section!=INDEX_NONE)City[Section].Sources.Add(D);
   D->SetRelativeLocationAndRotation(On10(W10,U,Z,4.),FRotationMatrix::MakeFromXZ(-W10.Out,W10.Out^FVector::UpVector).Rotator());
   D->DecalSize=FVector(Deep,Tall*.5,Wide10*.5);
   D->SortOrder=Order;D->SetFadeScreenSize(.0008f);
   auto* Skin=UMaterialInstanceDynamic::Create(Mat(Finish),D);
   // The perimeter belongs to no building and never falls.
   const auto* B=City.IsValidIndex(Section)?&City[Section]:nullptr;
   const FVector Middle=B?B->P+B->R.RotateVector(FVector(0,564,B->H*.5)):W10.Base,
    Along=B?B->R.RotateVector(FMath::Abs(B->R.UnrotateVector(W10.Out).X)>.5?FVector(0,1,0):FVector(1,0,0)):W10.Axis;
   Skin->SetVectorParameterValue("Wall",FLinearColor(FVector3f(Middle)));
   Skin->SetVectorParameterValue("Along",FLinearColor(FVector3f(Along)));
   Skin->SetVectorParameterValue("Out",FLinearColor(FVector3f(W10.Out)));
   if(!B||(B->ElevationStyle!=0&&B->ElevationStyle!=2)){
    Skin->SetTextureParameterValue("Relief",LoadObject<UTexture>(nullptr,TEXT("/Game/Zero/Art/T_Steel03_N.T_Steel03_N")));
    Skin->SetScalarParameterValue("Repeat",164.f);
   }
   if(Cell>=0)Skin->SetScalarParameterValue("Cell",float(Cell));
   D->SetDecalMaterial(Skin);D->RegisterComponent();
   ++Walls10Painted;
  };
  auto Posters10=[&](const FWall10& W10,double U,double Z,int Many,int First,int Step10){
   for(int k=0;k<Many;++k)Spray10(W10,"Fly10",U+70.*k,Z+5.*((k*2+First)%3),62,93,2,(First+k*Step10)%8);
  };
  auto Tag10=[&](const FWall10& W10,double U,double Z,double Wide10,int Cell){Spray10(W10,"Tag10",U,Z,Wide10,Wide10*.5,3,Cell%8);};
  // A gooseneck lamp shows the colours of the painting as they are.
  auto Lamp10=[&](const FWall10& W10,double U,double Z){
   Wire(On10(W10,U,Z,0),On10(W10,U,Z+26,62),5,"Trim");
   Wire(On10(W10,U,Z+26,62),On10(W10,U,Z+8,128),5,"Trim");
   Bar10(W10,"Ink",U,Z+2,138,74,34,11);
   Bar10(W10,"Warm",U,Z-5,138,62,24,4);
   Glow10(On10(W10,U,Z-34,176),{1.f,.86f,.68f},58.f,640.f,40.f);
  };
  auto Mural10=[&](const FWall10& W10,int K,double U,bool Lit=true){
   const bool Broad=K==0||K==3||K==6;
   Spray10(W10,FString::Printf(TEXT("Mur10%d"),K),U,222,Broad?800:404,Broad?400:404,3);
   if(Lit)Lamp10(W10,U,456);
  };
  // A light box on two brackets, fed from a socket on the wall.
  auto Board10=[&](const FWall10& W10,int K,double U,double Z){
   Bar10(W10,"Ink",U,Z,22,336,30,176);
   for(int e:{-1,1}){
    Bar10(W10,"Trim",U,Z+90*e,24,346,40,8);Bar10(W10,"Trim",U+171*e,Z,24,8,40,176);
    Bar10(W10,"Rust",U+118*e,Z,4,11,12,214);
   }
   auto* Face10=Put("Plane",FString::Printf(TEXT("Mem10%d"),K),On10(W10,U,Z,38.5),{320,160,1},Flat10(W10.Out));
   auto* Spill=Glow10(On10(W10,U,Z-40,170),Box10[K],62.f,760.f,200.f);
   Wire(On10(W10,U-150,Z-94,9),On10(W10,U-150,Z-150,9),5,"Ink");Bar10(W10,"Frame32",U-150,Z-158,7,20,14,26);
   Circuit(Face10,On10(W10,U,Z,38),On10(W10,U-150,Z-150,12),W10.Out,Spill);++Signs10;
  };
  // A blade at a right angle to the wall, readable from both sides.
  auto Blade10=[&](const FWall10& W10,int K,double U,double Z){
   Bar10(W10,"Ink",U,Z,62,15,84,312);
   for(int e:{-1,1}){
    Bar10(W10,"Trim",U,Z+158*e,58,22,100,8);
    Wire(On10(W10,U,Z+128*e,0),On10(W10,U,Z+128*e,24),9,"Rust");
   }
   UInstancedStaticMeshComponent* Face10=nullptr;
   for(int e:{-1,1})Face10=Put("Plane",FString::Printf(TEXT("Rod10%d"),K),On10(W10,U+8.4*e,Z,62),{75,300,1},Flat10(W10.Axis*e));
   auto* Spill=Glow10(On10(W10,U,Z-190,120),Rod10[K],48.f,620.f,60.f);
   Circuit(Face10,On10(W10,U,Z,62),On10(W10,U,Z+140,6),W10.Axis,Spill,true);++Signs10;
  };
  auto Neon10=[&](const FWall10& W10,int K,double U,double Z,double Tall){
   const FString Shape=FString(TEXT("Neon10"))+TCHAR(TEXT('A')+K);
   const FVector Ext=MeshFor(Shape)->GetBounds().BoxExtent*2.;
   Tall=FMath::Min(Tall,372.*Ext.Z/Ext.X); // Long words stay between their neighbours.
   auto* Glass10=Put(Shape,"Kit",On10(W10,U,Z,40),Ext*(Tall/Ext.Z),FRotationMatrix::MakeFromXY(W10.Out^FVector::UpVector,W10.Out).Rotator());
   Glass10->SetCullDistances(7000,9500);
   const double Half10=Ext.X*Tall/Ext.Z*.5;
   for(int e:{-1,1})Wire(On10(W10,U+Half10*.6*e,Z,0),On10(W10,U+Half10*.6*e,Z,38),5,"Trim");
   auto* Spill=Glow10(On10(W10,U,Z-10,150),Gas10[K],46.f,680.f,80.f);
   Bar10(W10,"Ink",U+Half10+22,Z-Tall*.4,10,22,20,34);
   Circuit(Glass10,On10(W10,U,Z,40),On10(W10,U+Half10+22,Z-Tall*.4,14),W10.Out,Spill);++Signs10;
  };
  auto Cooler10=[&](const FWall10& W10,double U,double Z){
   Bar10(W10,"Panel32",U,Z,34,96,40,72);Bar10(W10,"Ink",U-14,Z,55,58,3,58);
   Put("Plane","Fret03",On10(W10,U-14,Z,57.5),{56,56,1},Flat10(W10.Out));
   for(int e:{-1,1})Bar10(W10,"Rust",U+34*e,Z-40,28,6,56,7);
   Wire(On10(W10,U+44,Z-20,8),On10(W10,U+44,Z+96,8),7,"Trim");
  };
  // On the perimeter: end of the narrow alley, back lane, end of the wide yard.
  static const int Edge10[4][3]={{7,3,2},{1,0,5},{5,6,7},{2,6,0}};
  static const int Paint10[4][3]={{1,5,6},{2,7,3},{4,2,0},{5,1,3}};
  int Q=0;
  for(int Sx:{-1,1})for(int Sy:{-1,1}){
   const FVector AlongX(Sx,0,0),AlongY(0,Sy,0);
   const FWall10 Yard{0,FVector(0,2011.*Sy,0),AlongX,AlongY};   // Rear of the avenue row.
   const FWall10 Back{0,FVector(2011.*Sx,0,0),AlongY,AlongX};   // Rear of the cross street row.
   const FWall10 Side{0,FVector(2784.*Sx,0,0),AlongY,-AlongX};  // Flank of the inner shop, facing the back row.
   const FWall10 Far{0,FVector(4696.*Sx,0,0),AlongY,AlongX};
   const FWall10 North{0,FVector(0,4391.*Sy,0),AlongX,AlongY};
   const int* Art=Paint10[Q];
   if((Section=Own10({2300.*Sx,880.*Sy,0}))!=INDEX_NONE){
    Board10(Yard,Q*2,2400,428);
    Posters10(Yard,2150,150,4,Q*3,3);
    Tag10(Yard,2620,215,226,Q);
   }
   if((Section=Own10({4220.*Sx,880.*Sy,0}))!=INDEX_NONE){
    Mural10(Yard,Art[0],4010);
    Neon10(Yard,4+Q,4446,430,118);
    Blade10(Yard,(Q*2+1)%8,3770,410);
    Posters10(Yard,4300,142,5,Q*2+1,1);
   }
   if((Section=Own10({5180.*Sx,880.*Sy,0}))!=INDEX_NONE){
    Tag10(Yard,4860,240,270,Q+4);
    Posters10(Yard,5030,150,3,Q+5,2);
    Lamp10(Yard,4920,430);
   }
   if((Section=Own10({880.*Sx,2520.*Sy,0}))!=INDEX_NONE){
    Put("Vend09","Kit",On10(Back,2240,105,48),{86,125,209},Back.Out.Rotation(),true)->ComponentTags.AddUnique(TEXT("Furniture"));
    Posters10(Back,2390,146,4,Q*2+3,0);
    Tag10(Back,2480,292,236,Q+2);
    Cooler10(Back,2650,420);Cooler10(Back,2540,420);
    Blade10(Back,Q*2,2776,408);
   }
   // At 3260 a lane runs through, nothing stands there.
   if((Section=Own10({880.*Sx,5180.*Sy,0}))!=INDEX_NONE){
    Neon10(Back,Q,4990,430,112);
    Posters10(Back,4885,142,4,Q*2+2,3);
   }
   if((Section=Own10({880.*Sx,4220.*Sy,0}))!=INDEX_NONE){
    Mural10(Back,Art[2],4220);
    Posters10(Back,3790,140,1,Q+1,1);
   }
   if((Section=Own10({3260.*Sx,3260.*Sy,0}))!=INDEX_NONE){
    Board10(Side,Q*2+1,3480,452);
    Posters10(Side,3300,140,2,Q+6,3);Posters10(Side,3610,140,1,Q+2,1);
    Mural10(Side,Art[1],3920);
    Tag10(North,3080,220,270,Q+5);Posters10(North,3330,150,4,Q,5);Lamp10(North,3240,440);
    Blade10(North,(Q*2+5)%8,3740,410);
   }
   if((Section=Own10({4220.*Sx,3260.*Sy,0}))!=INDEX_NONE){
    Tag10(Far,3560,230,280,Q+3);Posters10(Far,3830,150,3,Q+4,3);Lamp10(Far,3680,440);
   }
   Section=INDEX_NONE;
   const FWall10 End{0,FVector(0,5276.*Sy,0),AlongX,-AlongY},Edge{0,FVector(5330.*Sx,0,0),AlongY,-AlongX};
   Mural10(End,Edge10[Q][0],2400);Posters10(End,2070,146,2,Q+3,2);
   Mural10(End,Edge10[Q][1],3560);
   Board10(End,(Q*2+4)%8,4620,440);Posters10(End,4760,146,4,Q*3+1,3);Tag10(End,4460,205,250,Q+6);
   Mural10(Edge,Edge10[Q][2],2660);Posters10(Edge,3040,146,3,Q*2,1);
   Tag10(Edge,4830,235,280,Q+1);Lamp10(Edge,4830,430);
   ++Q;
  }
  Section=INDEX_NONE;
 }
