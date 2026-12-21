int main(){
 mtProject.values.maxTracksMode=3; ip=new InputProcessor(5,60,48); ModuleBase::ip=ip; ModuleBase::buttons=&bt; ModuleBase::titleBar=&tb_;
 for(int i=0;i<8;i++)PTE->label[i]=i+1; PTE->param1PopupListControl=20; PTE->patternControl=30;PTE->bgLabel=31;PTE->frameControl=32;
 padsBacklight.leds=&leds_; static char th[200000]; display.theme=(Theme*)th; sequencer.init(); for(int t=0;t<16;t++)pat()->track[t].length=31; mtConfig.values.padsLightFront=31;mtConfig.values.padsLightBack=10;mtConfig.values.padsLightBackDim=5;
 for(int i=0;i<12;i++)mtConfig.common.matrixLayers[i]=i; mtProject.values.actualPattern=1; mtProject.values.lastUsedInstrument=kSampleInstrumentsCount+kMidiInstrumentsCount; // synth 1
 for(int t=0;t<16;t++)sequencer.player.track[t].isActive=1;
 PTE->trackerPattern.actualTrack=2; PTE->start(0); ui(); dump("normal");

 const int SY=kSampleInstrumentsCount+kMidiInstrumentsCount; int k,kb;
 auto cnt=[&]{int c=0;for(int s=0;s<128;s++)c+=st(s).note>=0;return c;};
 // Shift kept down during the whole gesture
 press(interfaceButtonShift); press(interfaceButtonPattern); ui(400); ip->processButtonsInput(interfaceButtonPattern,buttonHold); rel(interfaceButtonPattern); CK(PTE->padModeListOpen);
 ip->pots[0].funct1(4); printf("jog x4 (Shift) -> pos %d\n",PTE->padModeListPos); CK(PTE->padModeListPos==2);
 tap(interfaceButtonDown);tap(interfaceButtonDown);tap(interfaceButtonDown); CK(PTE->padModeListPos==4); tap(interfaceButtonPattern); rel(interfaceButtonShift); ui(); CK(PTE->getPadMode()==4); dump("shift tenu -> gamepad"); CK(L1[1]=="Pattern"&&L1[6]=="Undo");
 // list during playback stays open, LEDs kept
 sequencer.playPattern(); shiftPat(); for(int q=0;q<5;q++){ticks(48);ui();} CK(PTE->padModeListOpen); CK(led(PAD(2,9))==31&&led(PAD(1,1))==0); CK((PTE->trackerPattern.popupMode&2)!=0); tap(interfaceButtonPattern); CK(PTE->getPadMode()==4); ticks(48);ui(); CK(led(PAD(2,10))==10); sequencer.stop(); ui();
 // 64 steps, the grid follows the cursor by 8 steps
 for(int q=0;q<16;q++)pat()->track[q].length=63; wipe(); jog(7); CK(PTE->trackerPattern.actualStep==7); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualStep==8); { int r=4-(PTE->gamepadNote-PTE->gamepadViewLow); CK(led(PAD(r,1))==5); pt(PAD(r,2)); CK(PTE->trackerPattern.actualStep==9); pt(PAD(r,2)); CK(st(9).note>=0); sequencer.stop(); ui(); jog(-1); CK(led(PAD(r,2))==31); jog(-1); CK(led(PAD(r,2))==0); } jog(-8); CK(PTE->trackerPattern.actualStep==63);
 // gamepad, playing: edits do not stop playback and are fired
 wipe(); sequencer.playPattern(); ticks(10); pt(PAD(2,10)); pt(PAD(1,9)); ui(); CK(sequencer.isPlay()); CK(st(0).note>=0&&st(0).fx[1].value==5); ev.clear(); ticks(48*64); CK(count("ON")==3); sequencer.stop(); ui();
 // gamepad with Rec on: audition must not write
 wipe(); PTE->editMode=1; PTE->refreshEditState(); tap(interfaceButtonUp); ui(300); CK(cnt()==0); pt(PAD(2,10)); CK(cnt()==1); CK(PTE->editMode==1); PTE->editMode=0; PTE->refreshEditState();
 // FX full, dormant FX, sample instrument
 wipe(); st(0).fx[0]={S::strFxConsts::FX_TYPE_ROLL,1}; st(0).fx[1]={S::strFxConsts::FX_TYPE_GATE_LENGTH,20}; pt(PAD(1,9)); dump("gp FX full"); CK(st(0).note==-1); pt(PAD(2,10)); CK(st(0).note>=0); pt(PAD(2,10)); CK(st(0).fx[0].type==S::strFxConsts::FX_TYPE_ROLL);
 wipe(); PTE->gamepadInstr=3; ui(); PTE->lightUpPadBoard(); CK(led(PAD(1,9))==0); pt(PAD(1,9)); dump("gp sample accord"); CK(cnt()==0); pt(PAD(2,10)); CK(st(0).instrument==3);
 // instrument popup inside the mode
 mtPopups.stepPopupState=stepPopupInstr; mtProject.values.lastUsedInstrument=SY+1; PTE->cancelPopups(); mtPopups.stepPopupState=stepPopupNone; sequencer.stop(); jog(1); pt(PAD(2,10)); CK(st(1).instrument==SY+1);
 // MIDI track
 PTE->trackerPattern.actualTrack=9; wipe(); pt(PAD(2,10)); CK(st(0).note>=0&&st(0).instrument>=kSampleInstrumentsCount); CK(T.find("Track 10")!=std::string::npos); wipe(); PTE->trackerPattern.actualTrack=2;
 // alpha while playing, Rec on
 mode(3); wipe(); PTE->gamepadInstr=SY; PTE->editMode=1; PTE->refreshEditState(); CK(L1[3]=="Keyboard"); sequencer.playPattern(); ticks(5); ev.clear(); pt(PAD(4,4)); CK(count("ON")==1&&count("OFF")>=1); CK(cnt()==0); pt(PAD(1,2)); CK(cnt()==1); sequencer.stop(); PTE->editMode=0; PTE->refreshEditState();
 // key still down when the gap is tapped; two gaps
 wipe(); pd(PAD(3,4)); pt(PAD(1,3)); pu(PAD(3,4)); CK(st(0).note>=0&&PTE->trackerPattern.actualStep==3); pd(PAD(1,1)); pt(PAD(3,5)); pd(PAD(1,2)); pt(PAD(3,6)); pu(PAD(1,1)); pu(PAD(1,2)); CK(st(3).note>=0&&st(4).note>=0&&PTE->trackerPattern.actualStep==6);
 // F6 then Back
 tap(interfaceButton5); CK(PTE->trackerPattern.actualStep==4&&st(4).note==-1); pt(PAD(4,2)); CK(PTE->trackerPattern.actualStep==4);
 // 'More' page and back
 tap(interfaceButton7); tap(interfaceButton7); tap(interfaceButton7); CK(L1[3]=="Keyboard"); tap(interfaceButton5); 
 // rhythm: entering from page 2, shift labels
 tap(interfaceButton7); mode(2); CK(L1[5]=="Rhythm"&&L2[5]=="> Notes"&&L1[6]=="Tap"&&L1[8]=="Tap"&&PTE->actualActionButtonsPage==0); press(interfaceButtonShift); rel(interfaceButtonShift); CK(L1[1]=="Order"); 
 wipe(); press(interfaceButton1); jog(-1); rel(interfaceButton1); CK(pat()->track[0].length==62); press(interfaceButton1); jog(1); rel(interfaceButton1); CK(PTE->selectedPlace<0);
 // tap near the end of the pattern goes to step 1, once
 wipe(); PTE->gamepadInstr=SY; sequencer.playPattern(); ticks(63*48+40); ev.clear(); tap(interfaceButton5); CK(st(0).note>=0); ticks(100); CK(count("ON")==1); sequencer.stop(); ui();
 // tap ahead, stop, play: step 1 must sound
 wipe(); st(0).note=50; st(0).instrument=SY; sequencer.playPattern(); ticks(63*48+40); tap(interfaceButton7); sequencer.stop(); ui(); ev.clear(); sequencer.playPattern(); ticks(3); CK(count("ON 50")==1); sequencer.stop(); ui();
 // one undo for the whole take, next take separate
 wipe(); sequencer.playPattern(); for(int q=0;q<3;q++){ticks(96);ui();tap(interfaceButton5);} sequencer.stop(); ui(); sequencer.playPattern(); ticks(48*20); ui(); tap(interfaceButton5); sequencer.stop(); ui(); k=cnt(); CK(k==4); tap(interfaceButton2); CK(cnt()==3); tap(interfaceButton2); CK(cnt()==0);
 // pitch pass while playing
 wipe(); st(2).note=60;st(2).instrument=SY;st(7).note=60;st(7).instrument=SY; tap(interfaceButton4); CK(PTE->rhythmPitchStep==2); sequencer.playPattern(); ticks(5); pt(PAD(4,3)); pt(PAD(4,4)); CK(st(2).note==PTE->keyboardBase+4&&st(7).note==PTE->keyboardBase+5); CK(sequencer.isPlay()); sequencer.stop(); ui(); tap(interfaceButton4);
 // arrows, selection and Delete as in the normal tracker, without Rec
 for(int m:{2,3,4,1}){ mode(m); wipe(); if(m==2&&PTE->rhythmPitchPass)tap(interfaceButton4); PTE->editParam=0; pat()->track[3].step[5].note=40; for(int s=0;s<10;s++){st(s).note=50+s;st(s).instrument=SY;st(s).fx[1]={S::strFxConsts::FX_TYPE_MIDI_CHORD,5};}
  if(m!=4&&m!=1){tap(interfaceButtonDown);tap(interfaceButtonDown);CK(PTE->trackerPattern.actualStep==2);tap(interfaceButtonUp);CK(PTE->trackerPattern.actualStep==1);tap(interfaceButtonRight);CK(PTE->trackerPattern.actualStep==2);}
  PTE->trackerPattern.actualStep=2; press(interfaceButtonShift);tap(interfaceButtonDown);tap(interfaceButtonDown);rel(interfaceButtonShift); CK(PTE->trackerPattern.selectState==2); tap(interfaceButtonDelete); CK(cnt()==7&&st(2).note==-1&&st(4).note==-1&&st(5).note==55&&st(1).note==51); if(m!=1)CK(st(3).fx[1].type==0&&PTE->trackerPattern.selectState==1);
  tap(m>2?interfaceButton5:interfaceButton2); CK(cnt()==10);
  PTE->trackerPattern.selectState=1;PTE->trackerPattern.selectColumn=0;PTE->isSelectingNow=0; PTE->trackerPattern.actualStep=0; press(interfaceButtonShift); tap(interfaceButtonUp); if(m!=1)tap(interfaceButtonUp); rel(interfaceButtonShift); tap(interfaceButtonDelete); CK(cnt()==0); CK(pat()->track[3].step[5].note==40); pat()->track[3].step[5].note=-1; CK(PTE->trackerPattern.actualTrack==2); PTE->trackerPattern.selectState=1;PTE->trackerPattern.selectColumn=0;PTE->isSelectingNow=0; }
 // arrows in playback, and note to note in the pitch pass
 mode(3); wipe(); sequencer.playPattern(); ticks(5); tap(interfaceButtonDown); CK(PTE->trackerPattern.actualStep==1); press(interfaceButtonShift);tap(interfaceButtonDown);rel(interfaceButtonShift); CK(PTE->trackerPattern.selectState==2&&sequencer.isPlay()); sequencer.stop(); ui();
 mode(2); wipe(); jog(33); CK(PTE->rhythmPage==1); jog(-33); for(int s:{3,9,20}){st(s).note=60;st(s).instrument=SY;} tap(interfaceButton4); CK(PTE->rhythmPitchStep==3); tap(interfaceButtonDown); CK(PTE->rhythmPitchStep==9&&PTE->trackerPattern.actualStep==9); jog(1); CK(PTE->rhythmPitchStep==20); tap(interfaceButtonUp); CK(PTE->rhythmPitchStep==9); sequencer.stop(); ui(300); pt(PAD(4,5)); CK(st(9).note==PTE->keyboardBase+7&&st(3).note==60); tap(interfaceButton4);
 // rhythm and piano together in the pitch pass
 { mode(2); wipe(); if(PTE->rhythmPitchPass)tap(interfaceButton4); for(int s:{0,3,10,18,40}){st(s).note=60;st(s).instrument=SY;} tap(interfaceButton4); int b=PTE->keyboardBase; dump("piano");
  CK(led(PAD(1,1))==31&&led(PAD(1,4))==10&&led(PAD(2,3))==10&&led(PAD(1,2))==0); int keys=0; for(int r:{3,4})for(int c=1;c<=8;c++)keys+=led(PAD(r,c))==5; CK(keys==13); CK(led(PAD(3,1))==0&&led(PAD(3,4))==0&&led(PAD(3,8))==0);
  pt(PAD(2,3)); CK(PTE->rhythmPitchStep==10&&led(PAD(2,3))==31&&led(PAD(1,1))==10); pt(PAD(1,2)); dump("vide"); CK(PTE->rhythmPitchStep==10&&cnt()==5&&st(1).note==-1);
  pd(PAD(4,8)); CK(led(PAD(4,8))==31&&led(PAD(4,1))==5); pu(PAD(4,8)); CK(st(10).note==b+12&&PTE->rhythmPitchStep==18); CK(led(PAD(1,3))==31&&led(PAD(1,1))==0);
  pt(PAD(4,11)); CK(PTE->rhythmPitchStep==18); pt(PAD(4,10)); CK(PTE->rhythmPitchStep==40&&PTE->rhythmPage==1&&led(PAD(2,1))==31); tap(interfaceButton6); pt(PAD(3,7)); CK(st(40).note==b+22&&PTE->rhythmPitchStep==0);
  for(int q=0;q<12;q++)tap(interfaceButton6); CK(PTE->keyboardBase==120); pt(PAD(4,8)); CK(st(0).note==60); pt(PAD(4,5)); CK(st(0).note==127); for(int q=0;q<12;q++)tap(interfaceButton5); CK(PTE->keyboardBase==0); dump("grave");
  sequencer.playPattern(); ticks(48*3+5); ui(); PTE->rhythmSelectStep(0); CK(led(PAD(1,4))==5&&led(PAD(1,1))==31); ticks(48); ui(); CK(led(PAD(1,4))==10&&led(PAD(1,5))==5); sequencer.stop(); ui(); pat()->track[2].length=12; PTE->melodicLightUp(); pt(PAD(2,8)); CK(PTE->rhythmPitchStep==0); pat()->track[2].length=63; wipe(); tap(interfaceButton4); tap(interfaceButton4); pt(PAD(4,1)); CK(cnt()==0); tap(interfaceButton4); }
 // taps = PERC elements, samples, slices
 { using Fx=S::strFxConsts; mode(2); wipe(); if(PTE->rhythmPitchPass)tap(interfaceButton4); perc_=0; PTE->gamepadInstr=SY; PTE->rhythmSetPass(false); dump("perc"); CK(L1[6]=="Kick"&&L1[7]=="Snare"&&L1[8]=="Closed HH"&&L2[6]=="PERC");
  auto jogIn=[&](int d){jog(d);};
  sequencer.playPattern(); ticks(5); ui(); tap(interfaceButton5); ticks(96); tap(interfaceButton6); ticks(96); tap(interfaceButton7); ui(); CK(st(0).note==60&&st(2).note==62&&st(4).note==64&&st(4).instrument==SY); dump("perc joue");
  ticks(48*60); ui(); ev.clear(); tap(interfaceButton7); dump("pris"); CK(st(0).note==60&&cnt()==3); // occupied: kept
  ticks(48*6); ui(); press(interfaceButton7); CK(st(6).note==64); jog(1); CK(st(6).note==66&&L1[8]=="Open HH"); jog(-1); jog(-1); CK(st(6).note==62); for(int q=0;q<7;q++)jog(1); CK(st(6).note==62); jog(1); rel(interfaceButton7); CK(st(6).note==64); CK(PTE->rhythmHeldTap<0); tap(interfaceButton2); CK(cnt()==0); sequencer.stop(); ui(300);
  // assignment at stop: samples and slices, nothing written
  auto&A=mtProject.instrument[3]; auto&B=mtProject.instrument[7]; A.isActive=1; strcpy(A.sample.file_name,"hat808"); A.playMode=playModeSingleShot; B.isActive=1; strcpy(B.sample.file_name,"amen break long"); B.playMode=playModeSlice; B.sliceNumber=16; B.selectedSlice=4; mtProject.values.synthPart[0].voiceCount=4;
  int cs=PTE->trackerPattern.actualStep; press(interfaceButton5); tap(interfaceButtonRight); dump("sample"); CK(L1[6]=="hat808"&&L2[6]=="C5"); ui(400); jog(2); CK(L2[6]=="D5"); ui(400); ev.clear(); tap(interfaceButtonRight); dump("slice"); CK(L1[6]=="Slice 5"&&L2[6]=="amen brea"); CK(B.selectedSlice==4); jog(1); dump("slice6"); CK(L1[6]=="Slice 6"); for(int q=0;q<11;q++)jog(1); CK(L1[6]=="Slice 1"); jog(-1); CK(L1[6]=="Slice 16"); rel(interfaceButton5); CK(cnt()==0&&PTE->trackerPattern.actualStep==cs); ui(400);
  ev.clear(); sequencer.playPattern(); ticks(5); tap(interfaceButton5); dump("ecrit"); CK(st(0).instrument==7&&st(0).fx[1].type==Fx::FX_TYPE_SAMPLE_SLICE&&st(0).fx[1].value==15); CK(std::count(ev.begin(),ev.end(),std::string("SMP 60 ins7 sl15"))==1);
  ticks(48*2); tap(interfaceButton6); CK(st(2).instrument==SY&&st(2).note==62&&st(2).fx[1].type==0); ticks(48*2); press(interfaceButton5); tap(interfaceButtonRight); rel(interfaceButton5); CK(st(4).instrument==SY&&st(4).note==60&&st(4).fx[1].type==0); press(interfaceButton5); tap(interfaceButtonLeft); rel(interfaceButton5);
  // beat slice: the note chooses the slice
  B.playMode=playModeBeatSlice; ticks(48*2); press(interfaceButton6); tap(interfaceButtonLeft); CK(st(6).instrument==7&&st(6).note==24+4&&st(6).fx[1].type==0); jog(1); CK(st(6).note==29&&L1[7]=="Slice 6"); rel(interfaceButton6); sequencer.stop(); ui(300); B.playMode=playModeSlice;
  // step pads place the last tap, and remove its slice
  PTE->rhythmTaps[2][1]={7,60,3}; pt(PAD(2,5)); CK(st(12).instrument==7&&st(12).fx[1].value==3); pt(PAD(2,5)); CK(st(12).note==-1&&st(12).fx[1].type==0);
  // emptied sample: back to the track sound; other track: own assignment
  B.isActive=0; PTE->rhythmTapSound(0); CK(PTE->rhythmTapSound(1).instr==SY&&PTE->rhythmTapSound(1).note==62);
  // Delete held while playing
  wipe(); for(int s=0;s<8;s++){st(s).note=60;st(s).instrument=SY;} PTE->melodicLightUp(); sequencer.playPattern(); ticks(5); ui(); press(interfaceButtonDelete); for(int q=0;q<3;q++){ticks(48);ui();} rel(interfaceButtonDelete); for(int q=0;q<3;q++){ticks(48);ui();} CK(st(0).note==-1&&st(3).note==-1&&st(5).note==60); CK(!PTE->rhythmErasing); sequencer.stop(); ui(300);
  for(int t=0;t<3;t++)PTE->rhythmTaps[2][t]={}; A.isActive=0; perc_=-1; mtProject.values.synthPart[0].voiceCount=0; PTE->rhythmSetPass(false); CK(L1[6]=="Tap"); }
 // the cursor stays where it is while the pattern plays
 for(int m:{3,4}){ mode(m); wipe(); PTE->gamepadInstr=SY; sequencer.playPattern(); ticks(48*10+5); ui(); CK(PTE->trackerPattern.actualStep==0); if(m==3){pt(PAD(4,4)); pt(PAD(1,2)); CK(st(0).note>=0); pt(PAD(4,6)); pt(PAD(1,3)); CK(st(2).note>=0&&PTE->trackerPattern.actualStep==5);}else{jog(2); ticks(48*3); ui(); pt(PAD(2,10)); CK(st(2).note>=0&&PTE->trackerPattern.actualStep==2);} CK(cnt()==(m==3?2:1)); CK(sequencer.isPlay()); sequencer.stop(); ui(); }
 // leaving: no stuck note, native pads back
 mode(0); CK(!PTE->gamepadAuditionOn); CK(L1[1]=="Pattern"&&L1[8]=="More"); CK(PTE->trackerPattern.actualTrack==2); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualTrack==3); tap(interfaceButtonLeft);
 // module change closes everything
 mode(3); shiftPat(); PTE->stop(); CK(!PTE->padModeListOpen&&PTE->getPadMode()==0);
 // ---- regressions: bugs 1-8
 { using Fx=S::strFxConsts;
  // 1a. Matrix held pad + page change must not erase note on new page
  PTE->start(0); ui(); PTE->trackerPattern.actualTrack=0; for(int q=0;q<16;q++)pat()->track[q].length=63;
  mode(1); wipe(); st(0).note=60; st(0).instrument=SY; st(32).note=64; st(32).instrument=SY;
  pd(PAD(1,1)); pt(PAD(4,10)); pu(PAD(1,1)); CK(st(0).note==60&&st(32).note==64&&PTE->matrixHeldMask==0); pt(PAD(4,9));
  // 1b. Matrix held pad + track change via arrow must not erase/edit note on new track
  pat()->track[1].step[0].note=62; pat()->track[1].step[0].instrument=SY;
  pd(PAD(1,1)); tap(interfaceButtonRight); pu(PAD(1,1)); CK(pat()->track[0].step[0].note==60&&pat()->track[1].step[0].note==62&&PTE->matrixHeldMask==0);
  tap(interfaceButtonLeft); pd(PAD(1,1)); tap(interfaceButtonRight); jog(3); pu(PAD(1,1)); CK(pat()->track[1].step[0].note==62&&PTE->matrixHeldMask==0);
  pat()->track[1].step[0].note=-1; PTE->trackerPattern.actualTrack=2;
  // 7. LP Filter layer starts from 100 on first -1 notch, +1 past 100 frees the slot
  wipe(); st(0).note=60; st(0).instrument=SY; pt(PAD(3,9)); CK(PTE->matrixLayer==8);
  pd(PAD(1,1)); jog(1); CK(st(0).fx[1].type==0); jog(-1); CK(st(0).fx[1].type==Fx::FX_TYPE_FILTER_LOWPASS&&st(0).fx[1].value==100);
  jog(-5); CK(st(0).fx[1].value==95); jog(6); CK(st(0).fx[1].type==0); pu(PAD(1,1)); pt(PAD(1,9));
  // 2. Rhythm First: releasing F6 while Shift is held must not leave tap stuck
  mode(2); wipe(); perc_=0; mtProject.values.synthPart[0].voiceCount=4; PTE->gamepadInstr=SY; PTE->rhythmSetPass(false);
  sequencer.playPattern(); ticks(5); press(interfaceButton5); press(interfaceButtonShift); rel(interfaceButton5); rel(interfaceButtonShift);
  sequencer.stop(); ui(); int cs=PTE->trackerPattern.actualStep; jog(1);
  CK(PTE->rhythmHeldTap<0&&PTE->trackerPattern.actualStep==cs+1&&st(0).note==60);
  // 3. Rhythm First: pattern change while tap is held must not overwrite new pattern
  wipe(); sequencer.playPattern(); ticks(5); press(interfaceButton5); CK(st(0).note==60);
  mtProject.values.actualPattern=2; st(0).note=72; jog(1); CK(st(0).note==72);
  rel(interfaceButton5); mtProject.values.actualPattern=1; sequencer.stop(); ui();
  // 4. Rhythm First: slice on FX-full step writes nothing and shows message
  auto&B=mtProject.instrument[7]; B.isActive=1; strcpy(B.sample.file_name,"amen"); B.playMode=playModeSlice; B.sliceNumber=16; B.selectedSlice=4;
  wipe(); PTE->rhythmTaps[2][0]={7,60,3}; PTE->rhythmLastTap=0;
  st(0).fx[0]={Fx::FX_TYPE_ROLL,1}; st(0).fx[1]={Fx::FX_TYPE_GATE_LENGTH,20};
  pt(PAD(1,1)); CK(st(0).note==-1&&R=="FX full : no room for the slice");
  sequencer.playPattern(); ticks(5); tap(interfaceButton5); CK(st(0).note==-1&&R=="FX full : no room for the slice"); sequencer.stop(); ui();
  PTE->rhythmTaps[2][0]={(uint8_t)SY,60,-1};
  sequencer.playPattern(); ticks(5); press(interfaceButton5); CK(st(0).note==60&&st(0).instrument==SY);
  tap(interfaceButtonRight); CK(st(0).instrument==SY&&st(0).fx[0].type==Fx::FX_TYPE_ROLL&&st(0).fx[1].type==Fx::FX_TYPE_GATE_LENGTH&&R=="FX full : no room for the slice");
  rel(interfaceButton5); sequencer.stop(); ui(); B.isActive=0; perc_=-1; mtProject.values.synthPart[0].voiceCount=0;
  for(int t=0;t<3;t++)PTE->rhythmTaps[2][t]={};
  // 5. Alphanumeric: keyboard audible during live recording (sequencer.isRec()), without recording
  mode(3); wipe(); PTE->gamepadInstr=SY; sequencer.recStart(); CK(sequencer.isRec());
  ticks(5); ev.clear(); pt(PAD(4,4)); CK(count("ON")==1&&count("OFF")>=1&&cnt()==0);
  sequencer.stop(); ui();
  // 6. Alphanumeric: note written over a chord clears the chord, Back restores it
  wipe(); st(0).note=60; st(0).instrument=SY; st(0).fx[1]={Fx::FX_TYPE_MIDI_CHORD,5};
  pt(PAD(4,4)); pt(PAD(1,1)); CK(st(0).note==PTE->keyboardBase&&st(0).fx[1].type==0);
  pt(PAD(4,2)); CK(st(0).note==60&&st(0).fx[1].type==Fx::FX_TYPE_MIDI_CHORD&&st(0).fx[1].value==5);
  // 8. Config layout: usbSpeedMode precedes matrixLayers
  CK(offsetof(strMtConfig::strCommonValues, usbSpeedMode) < offsetof(strMtConfig::strCommonValues, matrixLayers));
  mode(0); }
 printf("\n%d controles OK, %d echecs\n",oks,fails); return fails; }
