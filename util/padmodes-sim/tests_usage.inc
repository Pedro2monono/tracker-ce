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
 tap(interfaceButton7); mode(2); CK(L1[5]=="Tap"&&PTE->actualActionButtonsPage==0); press(interfaceButtonShift); rel(interfaceButtonShift); CK(L1[1]=="Order"); 
 wipe(); press(interfaceButton1); jog(-1); rel(interfaceButton1); CK(pat()->track[0].length==62); press(interfaceButton1); jog(1); rel(interfaceButton1); CK(PTE->selectedPlace<0);
 // tap near the end of the pattern goes to step 1, once
 wipe(); PTE->gamepadInstr=SY; sequencer.playPattern(); ticks(63*48+40); ev.clear(); tap(interfaceButton4); CK(st(0).note>=0); ticks(100); CK(count("ON")==1); sequencer.stop(); ui();
 // tap ahead, stop, play: step 1 must sound
 wipe(); st(0).note=50; st(0).instrument=SY; sequencer.playPattern(); ticks(63*48+40); tap(interfaceButton4); sequencer.stop(); ui(); ev.clear(); sequencer.playPattern(); ticks(3); CK(count("ON 50")==1); sequencer.stop(); ui();
 // one undo for the whole take, next take separate
 wipe(); sequencer.playPattern(); for(int q=0;q<3;q++){ticks(96);ui();tap(interfaceButton5);} sequencer.stop(); ui(); sequencer.playPattern(); ticks(48*20); ui(); tap(interfaceButton5); sequencer.stop(); ui(); k=cnt(); CK(k==4); tap(interfaceButton2); CK(cnt()==3); tap(interfaceButton2); CK(cnt()==0);
 // pitch pass while playing
 wipe(); st(2).note=60;st(2).instrument=SY;st(7).note=60;st(7).instrument=SY; pt(PAD(3,9)); CK(PTE->rhythmPitchStep==2); sequencer.playPattern(); ticks(5); pt(PAD(4,3)); pt(PAD(4,4)); CK(st(2).note==PTE->keyboardBase+4&&st(7).note==PTE->keyboardBase+5); CK(sequencer.isPlay()); sequencer.stop(); ui(); pt(PAD(3,9));
 // arrows, selection and Delete as in the normal tracker, without Rec
 for(int m:{2,3,4,1}){ mode(m); wipe(); if(m==2&&PTE->rhythmPitchPass)pt(PAD(3,9)); PTE->editParam=0; pat()->track[3].step[5].note=40; for(int s=0;s<10;s++){st(s).note=50+s;st(s).instrument=SY;st(s).fx[1]={S::strFxConsts::FX_TYPE_MIDI_CHORD,5};}
  if(m!=4&&m!=1){tap(interfaceButtonDown);tap(interfaceButtonDown);CK(PTE->trackerPattern.actualStep==2);tap(interfaceButtonUp);CK(PTE->trackerPattern.actualStep==1);tap(interfaceButtonRight);CK(PTE->trackerPattern.actualStep==2);}
  PTE->trackerPattern.actualStep=2; press(interfaceButtonShift);tap(interfaceButtonDown);tap(interfaceButtonDown);rel(interfaceButtonShift); CK(PTE->trackerPattern.selectState==2); tap(interfaceButtonDelete); CK(cnt()==7&&st(2).note==-1&&st(4).note==-1&&st(5).note==55&&st(1).note==51); if(m!=1)CK(st(3).fx[1].type==0&&PTE->trackerPattern.selectState==1);
  if(m!=2){tap(interfaceButton5);}else tap(interfaceButton2); CK(cnt()==10);
  PTE->trackerPattern.selectState=1;PTE->trackerPattern.selectColumn=0;PTE->isSelectingNow=0; PTE->trackerPattern.actualStep=0; press(interfaceButtonShift); tap(interfaceButtonUp); if(m!=1)tap(interfaceButtonUp); rel(interfaceButtonShift); tap(interfaceButtonDelete); CK(cnt()==0); CK(pat()->track[3].step[5].note==40); pat()->track[3].step[5].note=-1; CK(PTE->trackerPattern.actualTrack==2); PTE->trackerPattern.selectState=1;PTE->trackerPattern.selectColumn=0;PTE->isSelectingNow=0; }
 // arrows in playback, and note to note in the pitch pass
 mode(3); wipe(); sequencer.playPattern(); ticks(5); tap(interfaceButtonDown); CK(PTE->trackerPattern.actualStep==1); press(interfaceButtonShift);tap(interfaceButtonDown);rel(interfaceButtonShift); CK(PTE->trackerPattern.selectState==2&&sequencer.isPlay()); sequencer.stop(); ui();
 mode(2); wipe(); jog(33); CK(PTE->rhythmPage==1); jog(-33); for(int s:{3,9,20}){st(s).note=60;st(s).instrument=SY;} pt(PAD(3,9)); CK(PTE->rhythmPitchStep==3); tap(interfaceButtonDown); CK(PTE->rhythmPitchStep==9&&PTE->trackerPattern.actualStep==9); jog(1); CK(PTE->rhythmPitchStep==20); tap(interfaceButtonUp); CK(PTE->rhythmPitchStep==9); sequencer.stop(); ui(300); pt(PAD(4,5)); CK(st(9).note==PTE->keyboardBase+7&&st(3).note==60); pt(PAD(3,9));
 // rhythm and piano together in the pitch pass
 { mode(2); wipe(); if(PTE->rhythmPitchPass)pt(PAD(3,9)); for(int s:{0,3,10,18,40}){st(s).note=60;st(s).instrument=SY;} pt(PAD(3,9)); int b=PTE->keyboardBase; dump("piano");
  CK(led(PAD(1,1))==31&&led(PAD(1,4))==10&&led(PAD(2,3))==10&&led(PAD(1,2))==0); int keys=0; for(int r:{3,4})for(int c=1;c<=8;c++)keys+=led(PAD(r,c))==5; CK(keys==13); CK(led(PAD(3,1))==0&&led(PAD(3,4))==0&&led(PAD(3,8))==0);
  pt(PAD(2,3)); CK(PTE->rhythmPitchStep==10&&led(PAD(2,3))==31&&led(PAD(1,1))==10); pt(PAD(1,2)); dump("vide"); CK(PTE->rhythmPitchStep==10&&cnt()==5&&st(1).note==-1);
  pd(PAD(4,8)); CK(led(PAD(4,8))==31&&led(PAD(4,1))==5); pu(PAD(4,8)); CK(st(10).note==b+12&&PTE->rhythmPitchStep==18); CK(led(PAD(1,3))==31&&led(PAD(1,1))==0);
  pt(PAD(4,11)); CK(PTE->rhythmPitchStep==18); pt(PAD(4,10)); CK(PTE->rhythmPitchStep==40&&PTE->rhythmPage==1&&led(PAD(2,1))==31); pt(PAD(3,12)); pt(PAD(3,7)); CK(st(40).note==b+22&&PTE->rhythmPitchStep==0);
  for(int q=0;q<12;q++)pt(PAD(3,12)); CK(PTE->keyboardBase==120); pt(PAD(4,8)); CK(st(0).note==60); pt(PAD(4,5)); CK(st(0).note==127); for(int q=0;q<12;q++)pt(PAD(3,11)); CK(PTE->keyboardBase==0); dump("grave");
  sequencer.playPattern(); ticks(48*3+5); ui(); PTE->rhythmSelectStep(0); CK(led(PAD(1,4))==5&&led(PAD(1,1))==31); ticks(48); ui(); CK(led(PAD(1,4))==10&&led(PAD(1,5))==5); sequencer.stop(); ui(); pat()->track[2].length=12; PTE->melodicLightUp(); pt(PAD(2,8)); CK(PTE->rhythmPitchStep==0); pat()->track[2].length=63; wipe(); pt(PAD(3,9)); pt(PAD(3,9)); pt(PAD(4,1)); CK(cnt()==0); pt(PAD(3,9)); }
 // the cursor stays where it is while the pattern plays
 for(int m:{3,4}){ mode(m); wipe(); PTE->gamepadInstr=SY; sequencer.playPattern(); ticks(48*10+5); ui(); CK(PTE->trackerPattern.actualStep==0); if(m==3){pt(PAD(4,4)); pt(PAD(1,2)); CK(st(0).note>=0); pt(PAD(4,6)); pt(PAD(1,3)); CK(st(2).note>=0&&PTE->trackerPattern.actualStep==5);}else{jog(2); ticks(48*3); ui(); pt(PAD(2,10)); CK(st(2).note>=0&&PTE->trackerPattern.actualStep==2);} CK(cnt()==(m==3?2:1)); CK(sequencer.isPlay()); sequencer.stop(); ui(); }
 // leaving: no stuck note, native pads back
 mode(0); CK(!PTE->gamepadAuditionOn); CK(L1[1]=="Pattern"&&L1[8]=="More"); CK(PTE->trackerPattern.actualTrack==2); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualTrack==3); tap(interfaceButtonLeft);
 // module change closes everything
 mode(3); shiftPat(); PTE->stop(); CK(!PTE->padModeListOpen&&PTE->getPadMode()==0);
 printf("\n%d controles OK, %d echecs\n",oks,fails); return fails; }
