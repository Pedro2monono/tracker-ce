int main(){
 mtProject.values.maxTracksMode=3; ip=new InputProcessor(5,60,48); ModuleBase::ip=ip; ModuleBase::buttons=&bt; ModuleBase::titleBar=&tb_;
 for(int i=0;i<8;i++)PTE->label[i]=i+1; PTE->param1PopupListControl=20; PTE->patternControl=30;PTE->bgLabel=31;PTE->frameControl=32;
 padsBacklight.leds=&leds_; static char th[200000]; display.theme=(Theme*)th; sequencer.init(); for(int t=0;t<16;t++)pat()->track[t].length=31; mtConfig.values.padsLightFront=31;mtConfig.values.padsLightBack=10;mtConfig.values.padsLightBackDim=5;
 for(int i=0;i<12;i++)mtConfig.common.matrixLayers[i]=i; mtProject.values.actualPattern=1; mtProject.values.lastUsedInstrument=kSampleInstrumentsCount+kMidiInstrumentsCount; // synth 1
 for(int t=0;t<16;t++)sequencer.player.track[t].isActive=1;
 PTE->trackerPattern.actualTrack=2; PTE->start(0); ui(); dump("normal");
 // Drum kit of the Matrix: tracks 1 to 4, one sound per track, F5 to F8
 const int SY=kSampleInstrumentsCount+kMidiInstrumentsCount; const int F5=interfaceButton4,F6=interfaceButton5,F7=interfaceButton6,F8=interfaceButton7;
 const auto SL=S::strFxConsts::FX_TYPE_SAMPLE_SLICE;
 auto tk=[&](int t,int s)->auto&{return pat()->track[t].step[s];};
 auto cnt=[&](int t){int c=0;for(int s=0;s<128;s++)c+=tk(t,s).note>=0;return c;};
 auto clean=[&]{ while(!sequencer.isStop())sequencer.stop(); for(int t=0;t<16;t++)for(int s=0;s<128;s++)tk(t,s)={}; for(int t=0;t<16;t++)for(int s=0;s<128;s++){auto&x=tk(t,s);x.note=-1;x.volume=-1;x.micromove=-1;x.instrument=0;x.fx[0]={0,0};x.fx[1]={0,0};} PTE->forgetTapSounds(); PTE->matrixStashTrack=-1; PTE->trackerPattern.actualStep=0; PTE->trackerPattern.actualTrack=0; ui(300); ev.clear();};
 auto rec=[&](bool on){PTE->editMode=on;PTE->refreshEditState();};
 auto tr=[&]{return (int)PTE->trackerPattern.actualTrack;};
 auto sounds=[&]{return count("ON")+count("SMP");};
 perc_=0; mtProject.values.synthPart[0].voiceCount=4; clean(); mode(1); dump("kit");
 CK(L1[1]=="More"&&L1[2]=="Length"&&L1[3]=="Undo"&&L1[4]=="Redo"); CK(L1[5]=="Kick"&&L1[6]=="Snare"&&L1[7]=="Closed HH"&&L1[8]=="Open HH"&&L2[5]=="PERC"); CK(L2[1]==""&&L2[2]=="32");
 ui(300); CK(L2[1]==""&&L2[3]=="");
 // a key plays and selects its track, nothing is written without Rec
 for(int i=0;i<4;i++){ ui(300); ev.clear(); press(F5+i); CK(tr()==i); CK(count(("ON "+std::to_string(60+2*i)).c_str())==1); if(i==1){dump("F6 tenu");CK(R=="Track 2 : Snare (PERC)");} rel(F5+i); CK(R=="Layer : Trig"); } CK(cnt(0)+cnt(1)+cnt(2)+cnt(3)==0);
 // the pads show the steps of the selected track and place its sound
 sequencer.stop(); tap(F6); pt(PAD(1,5)); CK(tk(1,4).note==62&&tk(1,4).instrument==SY); tap(F5); CK(led(PAD(1,5))==0); pt(PAD(1,1)); CK(tk(0,0).note==60); sequencer.stop(); ui(300); CK(led(PAD(1,1))==31); tap(F6); CK(led(PAD(1,1))==0&&led(PAD(1,5))==31);
 sequencer.stop(); ui(300); pt(PAD(1,5)); CK(tk(1,4).note==-1); tap(interfaceButton2); CK(tk(1,4).note==62); tap(interfaceButton3); CK(tk(1,4).note==-1);
 // layers and pages do not change with the track
 pt(PAD(1,10)); CK(PTE->matrixLayer==1); tap(F8); CK(PTE->matrixLayer==1&&tr()==3); pt(PAD(1,10)); pat()->track[3].length=63; pt(PAD(4,10)); CK(PTE->matrixPage==1); tap(F7); CK(PTE->matrixPage==1); pt(PAD(4,9)); pat()->track[3].length=31;
 // playing without Rec: heard once, not written
 clean(); sequencer.playPattern(); ticks(60); ev.clear(); tap(F6); ticks(30); CK(sounds()==1); CK(cnt(1)==0&&tr()==1); sequencer.stop(); ui();
 // Rec + playing: written on the nearest step of each track, heard once, one undo for the take
 for(int pre:{5,23,25,40}){ clean(); rec(1); sequencer.playPattern(); ticks(48+pre); ev.clear(); tap(F5); tap(F7); ticks(90); int s=pre<24?1:2; CK(tk(0,s).note==60&&tk(2,s).note==64&&cnt(0)==1&&cnt(2)==1); CK(sounds()==2); ticks(48*32); CK(sounds()==4); tap(F6); CK(cnt(1)==1); sequencer.stop(); ui(); tap(interfaceButton2); CK(cnt(0)+cnt(1)+cnt(2)==0); tap(interfaceButton3); CK(cnt(0)==1&&cnt(1)==1&&cnt(2)==1); rec(0);}
 // undo in playback closes the take
 clean(); rec(1); sequencer.playPattern(); ticks(50); tap(F5); tap(interfaceButton2); CK(cnt(0)==0); ticks(48*3); tap(F5); tap(interfaceButton2); CK(cnt(0)==0); sequencer.stop(); ui(); rec(0);
 // an occupied step is kept
 clean(); tk(0,0).note=72; tk(0,0).instrument=SY; PTE->matrixKitSounds[0]={(uint8_t)SY,60,-1}; rec(1); sequencer.playPattern(); ticks(5); press(F5); CK(tk(0,0).note==72); CK(R=="Step 1 is taken : Tom"); rel(F5); sequencer.stop(); ui(); rec(0);
 // ---- sound: one list, PERC elements then loaded samples
 auto&A=mtProject.instrument[3]; auto&B=mtProject.instrument[7]; A.isActive=1; strcpy(A.sample.file_name,"hat808"); A.playMode=playModeSingleShot; B.isActive=1; strcpy(B.sample.file_name,"amen break long"); B.playMode=playModeSlice; B.sliceNumber=16; B.selectedSlice=4;
 clean(); for(int s:{0,4,8}){tk(0,s).note=60;tk(0,s).instrument=SY;} tk(0,2).note=62; tk(0,2).instrument=SY; // a snare among the kicks
 press(F5); jog(1); CK(L1[5]=="Snare"&&tk(0,4).note==62&&tk(0,2).note==62); jog(1); CK(tk(0,0).note==64&&tk(0,8).note==64&&tk(0,2).note==62); // passing over Snare does not catch it
 jog(4); CK(L1[5]=="Tom"&&tk(0,0).note==48); jog(1); CK(L1[5]=="hat808"&&L2[5]=="C5"&&tk(0,4).instrument==3&&tk(0,4).note==60); dump("F5 sample"); CK(R=="Track 1 : hat808 - C5");
 jog(1); CK(tk(0,4).instrument==7&&tk(0,4).fx[1].type==SL&&tk(0,4).fx[1].value==4&&L1[5]=="Slice 5"); tap(interfaceButtonRight); CK(tk(0,4).fx[1].value==5&&L1[5]=="Slice 6"&&tr()==0); dump("F5 slice"); tap(interfaceButtonLeft); tap(interfaceButtonUp); CK(tk(0,0).fx[1].value==3);
 jog(1); CK(L1[5]=="Kick"&&tk(0,4).fx[1].type==0&&tk(0,4).note==60); jog(-1); CK(L1[5]=="Slice 5"); rel(F5); CK(L1[5]=="Slice 5");
 tap(interfaceButton2); CK(tk(0,0).note==60&&tk(0,0).instrument==SY&&tk(0,0).fx[1].type==0&&tk(0,2).note==62&&L1[5]=="Kick"); tap(interfaceButton3); CK(tk(0,0).instrument==7&&tk(0,2).note==62&&L1[5]=="Slice 5"); tap(interfaceButton2);
 // two changes, two undos
 press(F5); jog(1); rel(F5); press(F5); jog(1); rel(F5); CK(L1[5]=="Closed HH"&&tk(0,2).note==64); tap(interfaceButton2); CK(L1[5]=="Snare"&&tk(0,2).note==62); tap(interfaceButton2); CK(L1[5]=="Kick"&&tk(0,0).note==60&&tk(0,2).note==62);
 // the encoder works again after the release, arrows too
 sequencer.stop(); PTE->trackerPattern.actualStep=0; tap(interfaceButtonRight); CK(tr()==1); tap(interfaceButtonLeft); CK(tr()==0);
 // Rec, playing: turning removes the hit of this press; a step keeps its other FX
 clean(); tk(0,3).fx[0]={S::strFxConsts::FX_TYPE_ROLL,2}; rec(1); sequencer.playPattern(); ticks(48*3+5); press(F5); CK(tk(0,3).note==60); jog(1); CK(tk(0,3).note==-1&&tk(0,3).fx[0].value==2&&cnt(0)==0); CK(L1[5]=="Snare"); rel(F5); ticks(48*2); tap(F5); CK(tk(0,5).note==62&&cnt(0)==1); sequencer.stop(); ui(); rec(0);
 // changing the sound while playing is heard
 clean(); sequencer.playPattern(); ticks(60); press(F5); ev.clear(); jog(1); CK(count("ON 62")==1&&sequencer.isPlay()); rel(F5); sequencer.stop(); ui();
 // FX full: no room for the slice, the step keeps its first sound
 clean(); for(int s:{0,1}){tk(0,s).note=60;tk(0,s).instrument=SY;} tk(0,1).fx[0]={S::strFxConsts::FX_TYPE_ROLL,2}; tk(0,1).fx[1]={S::strFxConsts::FX_TYPE_GATE_LENGTH,50};
 press(F5); jog(-1); CK(L1[5]=="Slice 5"&&tk(0,0).instrument==7&&tk(0,1).instrument==SY&&tk(0,1).note==60&&tk(0,1).fx[0].value==2&&tk(0,1).fx[1].value==50); CK(R=="FX full : 1 step unchanged"); jog(-1); CK(tk(0,1).instrument==3&&tk(0,1).fx[1].value==50); jog(1); CK(tk(0,1).note==60&&tk(0,1).instrument==SY); rel(F5);
 tk(0,9).fx[0]={S::strFxConsts::FX_TYPE_ROLL,2}; tk(0,9).fx[1]={S::strFxConsts::FX_TYPE_GATE_LENGTH,50}; pt(PAD(2,2)); CK(tk(0,9).note==-1); pt(PAD(2,3)); CK(tk(0,10).instrument==7&&tk(0,10).fx[1].type==SL&&tk(0,10).fx[1].value==4); sequencer.stop(); ui(300); pt(PAD(2,3)); CK(tk(0,10).note==-1); pt(PAD(2,3)); CK(tk(0,10).instrument==7&&tk(0,10).fx[1].value==4);
 // a step switched off comes back with the new sound
 clean(); pt(PAD(1,1)); sequencer.stop(); ui(300); pt(PAD(1,1)); CK(tk(0,0).note==-1); press(F5); jog(1); rel(F5); pt(PAD(1,1)); CK(tk(0,0).note==62);
 // Beat Slice: the slice is a note
 clean(); B.playMode=playModeBeatSlice; press(F8); jog(-5); CK(L1[8]=="hat808"||L1[8]=="Slice 5"); while(L1[8]!="Slice 5")jog(1); tap(interfaceButtonDown); CK(L1[8]=="Slice 6"); rel(F8); pt(PAD(1,1)); CK(tk(3,0).instrument==7&&tk(3,0).note==FIRST_BEAT_SLICE_NOTE+5&&tk(3,0).fx[1].type==0); B.playMode=playModeSlice;
 // another project: the sounds are read from its notes
 clean(); tk(2,6).note=55; tk(2,6).instrument=3; tk(1,0).note=60; tk(1,0).instrument=7; tk(1,0).fx[0]={SL,9}; PTE->matrixRefreshActionButtons(); CK(L1[7]=="hat808"&&L2[7]=="G4"&&L1[6]=="Slice 10"&&L1[5]=="Kick"&&L1[8]=="Open HH"); dump("projet relu");
 for(int s=0;s<32;s++)tk(2,s).note=-1; PTE->matrixRefreshActionButtons(); CK(L1[7]=="hat808"); // an empty pattern keeps it
 // More: F1 goes on, F8 goes on and back, native pages, no Tap Drum
 clean(); rec(1); tap(interfaceButton0); CK(PTE->actualActionButtonsPage==1&&L1[1]=="Render"&&L1[5]=="Shrink"&&L1[8]=="More"); tap(F8); CK(L2[2]=="Name"&&L1[5]==""); ev.clear(); press(F8); ip->processButtonsInput(F8,buttonHold); rel(F8); CK(L1[8]=="Open HH"&&L1[1]=="More"&&PTE->actualActionButtonsPage==0); CK(sounds()==0&&tr()==0); rec(0);
 // Shift: native mutes, then the kit again; a key held under Shift is not stuck
 press(interfaceButtonShift); ui(300); rel(interfaceButtonShift); CK(L1[5]=="Kick"&&L1[1]=="More"); press(F5); press(interfaceButtonShift); rel(F5); rel(interfaceButtonShift); CK(PTE->matrixKitHeldKey()==-1); ui(300); CK(R=="Layer : Trig"); CK(L1[5]=="Kick");
 // Length with F2
 press(interfaceButton1); jog(-1); rel(interfaceButton1); CK(pat()->track[0].length==30&&L2[2]=="31"); press(interfaceButton1); jog(1); rel(interfaceButton1); CK(PTE->selectedPlace<0);
 // the F keys follow the track: 4 -> 5 -> 4
 clean(); tap(F8); tap(interfaceButtonRight); ui(); CK(tr()==4&&L1[1]=="Pattern"&&L1[5]=="Tap Drum"&&L1[8]=="More"&&L1[4]=="Fill"); dump("piste 5"); tap(interfaceButtonLeft); ui(); CK(tr()==3&&L1[5]=="Kick"&&L1[1]=="More");
 // pads held when the track changes
 clean(); pd(PAD(1,1)); tap(F6); jog(0); pu(PAD(1,1)); CK(tk(0,0).note==60&&cnt(1)==0&&PTE->matrixHeldMask==0);
 // held pad + jog wheel still edits the step, not the kit
 sequencer.stop(); ui(300); tap(F5); sequencer.stop(); pd(PAD(1,1)); jog(3); pu(PAD(1,1)); CK(tk(0,0).note==63&&L1[5]=="Kick"); sequencer.stop(); ui(300);
 // no PERC synth, no sample
 clean(); A.isActive=B.isActive=0; perc_=-1; mtProject.values.synthPart[0].voiceCount=0; PTE->matrixRefreshActionButtons(); dump("sans perc"); press(F5); jog(1); CK(R=="No PERC synth, no sample loaded"); rel(F5); for(int i=0;i<4;i++)tap(F5+i);
 // samples only
 A.isActive=1; clean(); press(F6); jog(1); CK(L1[6]=="hat808"); jog(1); CK(L1[6]=="hat808"); rel(F6); pt(PAD(1,1)); CK(tk(1,0).instrument==3); A.isActive=0;
 perc_=0; mtProject.values.synthPart[0].voiceCount=4; clean();
 // list, Rhythm First and back
 mode(2); CK(L1[1]=="Order"); mode(1); CK(L1[1]=="More"&&L1[5]=="Kick"); mode(0); CK(L1[1]=="Pattern"&&L1[5]=="Preview"); CK(PTE->matrixKitHeldKey()==-1);
 mode(1); press(F5); shiftPat(); rel(F5); tap(interfaceButtonPattern); mode(1); CK(PTE->matrixKitHeldKey()==-1); mode(0);
 printf("\n%d controles OK, %d echecs\n",oks,fails); return fails; }
