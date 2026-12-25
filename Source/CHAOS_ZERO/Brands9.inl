 // R9. Included at the end of BuildDistrict. Everything belongs to the section
 // that carries it and goes down with it.
 if(!MeshFor("Word9A")||!MeshFor("Mark9A")||!Mat("Tube9")||!Mat("Graf90")){
  UE_LOG(LogTemp,Error,TEXT("Brand art missing. Import with Scripts/ImportBrands9.py"));
 }else{
  static const TCHAR* Key9[]={TEXT("A"),TEXT("E"),TEXT("S"),TEXT("F")};
  static const FLinearColor Glow9[]={{.50f,1.f,.30f},{.30f,.48f,1.f},{1.f,.17f,.55f},{1.f,.47f,.13f}};
  // 90 91 Ablaka, 92 93 EboxLab, 94 95 Salonity, 96 97 ForkTag. Width and height in cm.
  static const FVector2D Paint9[]={{390,195},{250,300},{310,310},{270,270},{390,195},{280,280},{310,310},{390,195}};
  auto Tower9=[&](const FVector& O){
   for(int I=0;I<City.Num();++I)if(City[I].Type==EBlockType::Tower&&City[I].P.Equals(O,1.))return I;
   return int(INDEX_NONE);
  };
  auto Upright9=[](const FVector& Out){return FRotationMatrix::MakeFromXZ(FVector::UpVector^Out,Out).Rotator();};
  auto Right9=[](const FVector& Out){return Out^FVector::UpVector;};
  // Solid letters and neon keep their own proportions. Tall is the height in cm.
  auto Sculpt9=[&](const FString& Shape,FVector At9,const FVector& Out,double Tall){
   const FVector Ext=MeshFor(Shape)->GetBounds().BoxExtent*2.;
   return Put(Shape,"Kit",At9,Ext*(Tall/Ext.Z),FRotationMatrix::MakeFromXY(Right9(Out),Out).Rotator());
  };
  auto Width9=[&](const FString& Shape,double Tall){
   const FVector Ext=MeshFor(Shape)->GetBounds().BoxExtent*2.;
   return Ext.X*Tall/Ext.Z;
  };
  auto Spray9=[&](const FString& Finish,FVector At9,const FVector& Out,double Wide9,double Tall,int Order,double Deep=17.){
   auto* D=NewObject<UDecalComponent>(Block);D->SetupAttachment(Anchor);
   if(Section!=INDEX_NONE)City[Section].Sources.Add(D);
   // A decal reads its texture along local Z, then local Y.
   D->SetRelativeLocationAndRotation(At9,FRotationMatrix::MakeFromXZ(-Out,Right9(Out)).Rotator());
   D->DecalSize=FVector(Deep,Tall*.5,Wide9*.5);
   D->SortOrder=Order;D->SetFadeScreenSize(.0006f);
   // The paint wears along the joints of this very wall, see ImportBrands9.py.
   auto* Skin=UMaterialInstanceDynamic::Create(Mat(Finish),D);
   const auto& Home=City[Section];
   const bool Tower=Home.Type==EBlockType::Tower,Cast=Home.ElevationStyle==0||Home.ElevationStyle==2;
   const FVector Deepness=Home.R.RotateVector(FVector(0,1,0));
   Skin->SetVectorParameterValue("Wall",FLinearColor(FVector3f(Tower?Home.P+Deepness*564.+FVector(0,0,Home.H*.5):Home.P)));
   Skin->SetVectorParameterValue("Along",FLinearColor(FVector3f(Tower?Deepness:Right9(Out))));
   Skin->SetVectorParameterValue("Out",FLinearColor(FVector3f(Out)));
   if(Tower&&!Cast){
    Skin->SetTextureParameterValue("Relief",LoadObject<UTexture>(nullptr,TEXT("/Game/Zero/Art/T_Steel03_N.T_Steel03_N")));
    Skin->SetScalarParameterValue("Repeat",164.f);
   }
   D->SetDecalMaterial(Skin);D->RegisterComponent();
   ++Walls9Painted;
  };
  auto Graf9=[&](int K,FVector At9,const FVector& Out,double Scale=1.,double Room=1000.,double Deep=17.){
   Scale=FMath::Min(Scale,Room/Paint9[K].X);
   Spray9(FString::Printf(TEXT("Graf9%d"),K),At9,Out,Paint9[K].X*Scale,Paint9[K].Y*Scale,3,Deep);
  };
  // Free wall between the service door and the duct. Half of the walls only
  // leave room for an upright piece. On the others it runs on over two pipes.
  static const int32 Tall9[]={1,2,5,6},Wide9[]={0,2,4,7};
  auto Free9=[&](int B,double& Y9,double& Room){
   const bool Tight=Section%2!=0;
   Y9=Tight?546.:529.;Room=Tight?258.:390.;
   return Tight?Tall9[B]:Wide9[B];
  };
  // Mark and word on one line, one circuit. Returns the lit letters.
  auto Line9=[&](int B,FVector Centre,const FVector& Out,double Letter,double Mark){
   const FString M=FString(TEXT("Mark9"))+Key9[B],L=FString(TEXT("Word9"))+Key9[B];
   const double A=Width9(M,Mark),C=Width9(L,Letter),Gap=Letter*.42,Total=A+Gap+C;
   const FVector R9=Right9(Out);
   auto* Tube=Sculpt9(M,Centre+R9*(A*.5-Total*.5),Out,Mark);
   auto* Word=Sculpt9(L,Centre+R9*(Total*.5-C*.5)+Out*9.,Out,Letter);
   Tube->SetCullDistances(9000,12000);
   return Word;
  };
  for(int Sx:{-1,1})for(int Sy:{-1,1}){
   // 1. The side walls at the crossing. Each one belongs to the tenant of that corner.
   const int B=Sx<0?(Sy<0?0:1):(Sy<0?3:2);
   Section=Tower9({1340.*Sx,880.*Sy,0});
   if(Section!=INDEX_NONE){
    const FVector O=City[Section].P,Out(-Sx,0,0);
    const double Door=Section%2?766.:244.;
    auto On=[&](double Y9,double Z9,double D9){return FVector(O.X-Sx*D9,O.Y+Sy*Y9,Z9);};
    const auto Flat=Upright9(Out);
    // Letters on a rail over the canopy fins.
    for(double Z9:{468.,546.})Box("Slate",On(505,Z9,520),{7,640,6});
    for(int k=-3;k<=3;++k)Box("Rust",On(505+100*k,507,500),{46,7,7});
    auto* Word=Line9(B,On(505,508,529),Out,66,104);
    auto* Spill=Light(On(505,430,700),Glow9[B],64.f,820.f);
    Spill->SetSourceRadius(24.f);Spill->SetSourceLength(260.f);Spill->SetVolumetricScatteringIntensity(.22f);
    Circuit(Word,On(505,508,532),On(230,474,532),Out,Spill);++Signs9;
    // Printed cloth, three by nine metres, on two spreader bars.
    const FString Cloth=FString::Printf(TEXT("Drape9%d"),B);
    Put("Sheet9",Cloth,On(Door,1070,508),{300,900,1},Flat);
    for(double Z9:{617.,1523.})Wire(On(Door-164,Z9,506),On(Door+164,Z9,506),9,"Trim");
    for(int e:{-1,1})for(double Z9:{617.,1523.})Wire(On(Door+150*e,Z9,476),On(Door+150*e,Z9,508),6,"Rust");
    // Paint at eye level, paste-ups by the back edge.
    double Y9,Room;
    const int K=Free9(B,Y9,Room);
    Graf9(K,On(Y9,176,478),Out,1.12,Room,48.);
    for(int k=0;k<3;++k)Spray9(FString::Printf(TEXT("Post9%d"),(B+1+k)%4),On(918+70*k,150+7*(k%2),478),Out,62,93,2);
   }
   // 2. The service lanes. A lit arch from wall to wall, paint on both sides.
   const int L=(B+2)%4;
   const FVector ToStreet(0,-Sy,0);
   Section=Tower9({2300.*Sx,880.*Sy,0});
   if(Section!=INDEX_NONE){
    const FVector Mid(3260.*Sx,898.*Sy,0);
    for(int e:{-1,1}){
     Box("Trim",Mid+FVector(446*e,0,292),{20,20,584},true);
     Box("Ink",Mid+FVector(446*e,0,17),{44,44,34},true);
     Put("Cube","Rust",Mid+FVector(400*e,0,424),{9,9,132},FRotator(45*e,0,0));
    }
    Box("Ink",Mid+FVector(0,0,520),{904,16,126});
    for(double Z9:{454.,586.})Box("Trim",Mid+FVector(0,0,Z9),{918,30,9});
    Box("Warm",Mid+FVector(0,0,446),{850,10,5});
    auto* Word=Line9(L,Mid+ToStreet*13+FVector(0,0,520),ToStreet,74,100);
    Line9(L,Mid-ToStreet*13+FVector(0,0,520),-ToStreet,74,100);
    auto* Spill=Light(Mid-ToStreet*170+FVector(0,0,408),Glow9[L],72.f,900.f);
    Spill->SetSourceRadius(22.f);Spill->SetSourceLength(220.f);Spill->SetVolumetricScatteringIntensity(.30f);
    Circuit(Word,Mid+ToStreet*20+FVector(0,0,520),Mid+ToStreet*20+FVector(430.*Sx,0,470),ToStreet,Spill);++Signs9;
   }
   int Side9=0;
   for(double X9:{2300.,4220.}){
    Section=Tower9({X9*Sx,880.*Sy,0});
    if(Section==INDEX_NONE)continue;
    const double Dir=X9<3000.?Sx:-Sx;
    const FVector O=City[Section].P,Out(Dir,0,0);
    auto On=[&](double Y9,double Z9,double D9){return FVector(O.X+Dir*D9,O.Y+Sy*Y9,Z9);};
    double Y9,Room;
    const int K=Free9((L+Side9*(Sx>0?1:3))%4,Y9,Room);
    Graf9(K,On(Y9,182,478),Out,1.12,Room,48.);
    for(int k=0;k<3;++k)Spray9(FString::Printf(TEXT("Post9%d"),(L+k+Side9)%4),On(925+68*k,146+9*(k%2),478),Out,62,93,2);
    ++Side9;
   }
  }
  // 3. Cloth along the first footbridge on both sides of the crossing.
  for(int I=0;I<City.Num();++I){
   if(City[I].Type!=EBlockType::Span||FMath::Abs(City[I].P.X)>1200.)continue;
   Section=I;
   const FVector O=City[I].P;
   for(int a:{-1,1}){
    const int B=O.X<0?(a>0?3:0):(a<0?2:1);
    Put("Sheet9",FString::Printf(TEXT("Long9%d"),B),O+FVector(229.*a,0,150),{1330,187,1},Upright9({double(a),0,0}));
    for(double Z9:{57.,243.})Wire(O+FVector(228.*a,-672,Z9),O+FVector(228.*a,672,Z9),4,"Rust");
   }
  }
  // 4. The four street ends. Large boards on scaffolds, paint on the shutters.
  for(int I=0;I<City.Num();++I){
   if(City[I].Type!=EBlockType::Gate)continue;
   Section=I;
   const FVector O=City[I].P,Out=(-O).GetSafeNormal2D(),R9=Right9(Out);
   const bool Cross=FMath::Abs(O.Y)>1.;
   const int B=Cross?(O.Y<0?2:3):(O.X<0?1:0);
   auto On=[&](double A9,double Z9,double D9){return O+R9*A9+Out*D9+FVector(0,0,Z9);};
   auto Bulk=[&](const FString& M,double A9,double Z9,double D9,double W9,double T9,double H9,bool Hit=false){
    Box(M,On(A9,Z9,D9),Cross?FVector(W9,T9,H9):FVector(T9,W9,H9),Hit);
   };
   Bulk("Ink",0,1420,-14,1640,26,850,true);
   for(double Z9:{990.,1850.})Bulk("Trim",0,Z9,-6,1668,48,14);
   for(int e:{-1,1})Bulk("Trim",827*e,1420,-6,14,48,874);
   for(int k=-3;k<=3;++k){
    Bulk("Frame32",k*250,1390,-62,20,20,940);
    if(k<3)Wire(On(k*250,960,-62),On(k*250+250,1830,-62),9,"Rust");
   }
   auto* Face9=Put("Plane",FString::Printf(TEXT("Board9%d"),B),On(0,1420,2),{1620,810,1},Upright9(Out));
   Bulk("Slate",0,968,52,1660,96,8);
   for(int k=-4;k<=4;++k)Bulk("Rust",k*203,1010,98,5,5,84);
   Bulk("Rust",0,1052,98,1640,5,5);
   for(int k=-2;k<=2;++k){
    Wire(On(k*330,985,40),On(k*330,1004,132),5,"Trim");
    Bulk("Warm",k*330,1008,134,44,16,10);
   }
   auto* Spill=Light(On(0,1090,560),Glow9[B],70.f,1300.f);
   Spill->SetSourceRadius(60.f);Spill->SetSourceLength(700.f);Spill->SetVolumetricScatteringIntensity(0.f);Spill->SetSpecularScale(.2f);
   Circuit(Face9,On(0,1420,2),On(-700,1000,20),Out,Spill);++Signs9;
   for(int e:{-1,1})Graf9((2*B+(e>0?1:0)+2)%8,On(192.5*e,222,-66),Out,1.1,306.,50.);
  }
  Section=INDEX_NONE;
 }
