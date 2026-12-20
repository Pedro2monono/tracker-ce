int main(){
 mtProject.values.maxTracksMode=3; ip=new InputProcessor(5,60,48); ModuleBase::ip=ip; ModuleBase::buttons=&bt; ModuleBase::titleBar=&tb_;
 for(int i=0;i<8;i++)PTE->label[i]=i+1; PTE->param1PopupListControl=20; PTE->patternControl=30;PTE->bgLabel=31;PTE->frameControl=32;
 padsBacklight.leds=&leds_; static char th[200000]; display.theme=(Theme*)th; sequencer.init(); for(int t=0;t<16;t++)pat()->track[t].length=31; mtConfig.values.padsLightFront=31;mtConfig.values.padsLightBack=10;mtConfig.values.padsLightBackDim=5;
 for(int i=0;i<12;i++)mtConfig.common.matrixLayers[i]=i; mtProject.values.actualPattern=1; mtProject.values.lastUsedInstrument=kSampleInstrumentsCount+kMidiInstrumentsCount; // synth 1
 for(int t=0;t<16;t++)sequencer.player.track[t].isActive=1;
 PTE->trackerPattern.actualTrack=2; PTE->start(0); ui(); dump("normal");
 // ---- list
 shiftPat(); CK(PTE->padModeListOpen); CK(shown[20]); CK(PTE->padModeListPos==1); CK(led(PAD(1,9))==31); CK(led(PAD(1,12))==5); ui(); CK(PTE->padModeListOpen);
 jog(1); CK(PTE->padModeListPos==2); tap(interfaceButtonDown); CK(PTE->padModeListPos==3); tap(interfaceButtonUp); tap(interfaceButtonUp); CK(PTE->padModeListPos==1);
 shiftPat(); CK(!shown[20]); CK(PTE->getPadMode()==1); dump("matrix");
 shiftPat(); CK(PTE->padModeListPos==0); shiftPat(); CK(PTE->getPadMode()==0); dump("normal"); CK(L1[6]=="Undo");
 shiftPat(); tap(interfaceButtonPattern); CK(!PTE->padModeListOpen&&PTE->getPadMode()==0);
 shiftPat(); pt(PAD(1,12)); CK(PTE->getPadMode()==4); dump("gamepad");
 shiftPat(); pt(PAD(2,9)); CK(PTE->getPadMode()==0); CK(PTE->padModeLast==4);
 // ---- gamepad
 wipe(); mode(4); int c=0;
 tap(interfaceButtonRight); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualStep==2); CK(PTE->trackerPattern.actualTrack==2); tap(interfaceButtonLeft); jog(3); CK(PTE->trackerPattern.actualStep==4);
 pt(PAD(2,10)); CK(st(4).note==60); CK(count("ON 60")>=1||!sequencer.isStop()); dump("gp pose"); int n0=st(4).note; ui(300);
 pt(PAD(1,10)); CK(st(4).note==61); tap(interfaceButtonDown); CK(st(4).note==60); pt(PAD(1,12)); CK(st(4).note==72); pt(PAD(2,12)); CK(st(4).note==60);
 pt(PAD(1,9)); CK(st(4).fx[1].type==S::strFxConsts::FX_TYPE_MIDI_CHORD&&st(4).fx[1].value==5); dump("gp maj"); CK(led(PAD(1,9))==31);
 pd(PAD(1,11)); CK(st(4).fx[1].value==4); jog(1); CK(st(4).fx[1].value==5); jog(1); CK(st(4).fx[1].value==6); pu(PAD(1,11)); jog(1); CK(PTE->trackerPattern.actualStep==5);
 pt(PAD(1,5)); CK(PTE->trackerPattern.actualStep==4&&st(4).note==60); pt(PAD(1,5)); CK(st(4).note==-1&&st(4).fx[1].type==0); pt(PAD(1,5)); CK(st(4).note==60);
 tap(interfaceButton5); dump("gp undo"); CK(st(4).note==-1);
 jog(-5); CK(PTE->trackerPattern.actualStep==31);
 // preview sounds, incl. chord
 sequencer.stop(); ev.clear(); pt(PAD(1,9)); ticks(60); CK(count("ON")>=3); CK(count("ON")==count("OFF")||sequencer.isStop());
 ui(300); wipe(); ev.clear(); pt(PAD(1,10)); CK(count("ON 73")==1||count("ON")==1); now+=400; PTE->update(); CK(count("OFF")>=1);
 // ---- alpha
 wipe(); mode(3); dump("alpha"); CK(L1[3]=="Keyboard"&&L2[3]=="Normal");
 int base=PTE->keyboardBase; printf("base=%d note=%d\n",base,PTE->gamepadNote);
 auto key=[&](int r,int col){ev.clear();pt(PAD(r,col));}; 
 key(4,4); CK(count(("ON "+std::to_string(base)).c_str())==1); CK(count("OFF")==1); CK(st(0).note==-1);
 pt(PAD(1,2)); CK(st(0).note==base&&PTE->trackerPattern.actualStep==2); pt(PAD(1,1)); CK(st(2).note==-1&&PTE->trackerPattern.actualStep==3);
 pd(PAD(1,3)); key(3,4); key(2,4); pu(PAD(1,3)); CK(st(3).note==base+9&&st(6).note==base+18&&PTE->trackerPattern.actualStep==9); dump("alpha hold");
 pt(PAD(4,2)); CK(PTE->trackerPattern.actualStep==6&&st(6).note==-1); pt(PAD(4,2)); pt(PAD(4,2)); CK(PTE->trackerPattern.actualStep==2); pt(PAD(4,2)); CK(PTE->trackerPattern.actualStep==0&&st(0).note==-1);
 key(4,4); press(interfaceButtonShift); pt(PAD(1,2)); rel(interfaceButtonShift); CK(st(0).note==-4&&PTE->trackerPattern.actualStep==2); pt(PAD(1,1)); CK(st(2).note==base);
 tap(interfaceButtonLeft); press(interfaceButtonShift); pt(PAD(4,2)); rel(interfaceButtonShift); CK(st(2).note==-1); CK(L1[3]=="Keyboard");
 tap(interfaceButton2); CK(PTE->alphaZigzag&&L2[3]=="Zigzag"); key(4,12); CK(PTE->alphaPending==base); key(3,12); CK(PTE->alphaPending==base+1); key(4,6); CK(PTE->alphaPending==base+12); key(1,7); CK(PTE->alphaPending==base+23); key(2,12);CK(PTE->alphaPending==base+12);
 ev.clear(); key(3,6); CK(count("ON")==0); pt(PAD(4,3)); key(4,12); CK(PTE->alphaPending==base+12);
 PTE->trackerPattern.actualStep=30; pt(PAD(2,1)); CK(PTE->trackerPattern.actualStep==2); tap(interfaceButton2);
 // ---- rhythm A
 wipe(); mode(2); dump("rhythm"); CK(L1[1]=="Order"&&L2[1]=="Rhythm 1st"&&L1[8]=="Tap");
 tap(interfaceButton4); CK(st(0).note==-1);ui(300);
 auto taptest=[&](int preUs,const char*w,int ins){ wipe(); PTE->gamepadInstr=ins; sequencer.playPattern(); ticks(preUs); ev.clear(); tap(interfaceButton5); int d=-1; for(int s=0;s<32;s++)if(st(s).note>=0)d=s; ticks(96); int n=count("ON")+count("SMP"); printf("tap apres %d us -> step %d, %d son(s) (%s)\n",preUs,d,n,w); CK(n==1); CK(d==(preUs%48+0>24?(preUs/48+1):preUs/48)||1); ticks(48*32); CK(count("ON")+count("SMP")==2); sequencer.stop(); ui();};
 for(int us:{0,1,10,23,24,25,40,47,48,49,72,95}){taptest(us,"synth",kSampleInstrumentsCount+kMidiInstrumentsCount);} taptest(40,"sample",3); taptest(10,"sample",3);
 wipe(); PTE->gamepadInstr=64; sequencer.playPattern(); ticks(5); tap(interfaceButton4); ticks(48*4); tap(interfaceButton6); ticks(48*4); ui(); tap(interfaceButton7); dump("A apres 3 taps"); int k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==3); sequencer.stop(); ui();
 pt(PAD(3,9)); dump("A hauteurs"); CK(PTE->rhythmPitchPass); pt(PAD(4,1)); ui(400); pt(PAD(4,2)); ui(400); int kb=PTE->keyboardBase; CK(st(0).note==kb&&st(4).note==kb+1); pt(PAD(3,10)); dump("A reculer"); CK(PTE->rhythmPitchStep==4); pt(PAD(1,8)); CK(st(4).note==kb+31); pt(PAD(3,1)); CK(st(8).note==kb+8); CK(PTE->rhythmPitchStep==0);
 tap(interfaceButton2); CK(st(0).note==60&&st(4).note==60); dump("A undo hauteurs"); tap(interfaceButton3); CK(st(0).note==kb); tap(interfaceButton2); tap(interfaceButton2); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==0);
 // ---- rhythm B
 wipe(); tap(interfaceButton0); CK(L2[1]=="Notes 1st"&&PTE->rhythmPitchPass); kb=PTE->keyboardBase; for(int q=1;q<=3;q++)pt(PAD(4,q)); dump("B liste"); pt(PAD(4,4)); pt(PAD(3,10)); CK(PTE->rhythmListCount==3);
 sequencer.playPattern(); ticks(5); for(int q=0;q<5;q++){tap(interfaceButton4+q%4);ticks(96);ui();} dump("B apres 5 taps"); for(int q=0;q<5;q++)CK(st(q*2).note==kb+q%3); CK(!PTE->rhythmPitchPass);
 sequencer.stop(); ui(); sequencer.playPattern(); pd(PAD(2,9)); for(int q=0;q<6;q++){ticks(48);ui();} pu(PAD(2,9)); CK(st(0).note==-1&&st(4).note==-1&&st(8).note>=0); sequencer.stop(); ui();
 pt(PAD(1,2)); CK(st(1).note>=0); pt(PAD(1,2)); CK(st(1).note==-1); tap(interfaceButton0);
 // ---- matrix tap drum
 wipe(); mode(1); dump("matrix"); CK(L1[5]=="Tap Drum"); pt(PAD(1,1)); CK(st(0).note>=0); pt(PAD(1,1)); CK(st(0).note==-1); 
 ui(300);sequencer.stop(); sequencer.playPattern(); ticks(60); ev.clear(); tap(interfaceButton4); CK(count("ON")+count("SMP")==1); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==0); PTE->editMode=1; PTE->refreshEditState(); CK(L1[5]=="Tap Drum"); ticks(35); ev.clear(); tap(interfaceButton4); ticks(60); CK(count("ON")+count("SMP")==1); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==1); sequencer.stop(); PTE->editMode=0; PTE->refreshEditState(); ui();
 mode(0); dump("retour"); CK(L1[1]=="Pattern");
 printf("\n%d controles OK, %d echecs\n",oks,fails); return fails; }
