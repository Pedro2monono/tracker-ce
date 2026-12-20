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
 // ---- gamepad: grid, column = step, row = semitone, high notes at the top
 wipe(); mode(4); auto lit=[&]{int n=0;for(int r=1;r<=4;r++)for(int q=1;q<=8;q++)n+=led(PAD(r,q))>0;return n;};
 int lo=PTE->gamepadViewLow; CK(PTE->gamepadNote==60&&lo==59); CK(lit()==1&&led(PAD(3,1))==5); CK(led(PAD(1,10))==31&&led(PAD(3,10))==31&&led(PAD(2,9))==31&&led(PAD(2,11))==31&&led(PAD(2,10))==10&&led(PAD(4,9))==5&&led(PAD(4,10))==5&&led(PAD(1,9))==5); CK(L1[3]=="Preview"&&L1[4]==""&&L1[5]==""&&L2[3]=="");
 tap(interfaceButtonRight); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualStep==2&&PTE->trackerPattern.actualTrack==2&&lit()==1&&led(PAD(3,3))==5); tap(interfaceButtonLeft); jog(-1); CK(PTE->trackerPattern.actualStep==0);
 pt(PAD(2,10)); CK(st(0).note==60&&led(PAD(3,1))==10); dump("gp pose"); sequencer.stop(); ui(300);
 // walking does not move the note, and scrolls
 pt(PAD(1,10)); CK(st(0).note==60&&led(PAD(3,1))==31&&led(PAD(2,1))==5); tap(interfaceButtonUp); tap(interfaceButtonUp); CK(PTE->gamepadNote==63&&PTE->gamepadViewLow==60&&led(PAD(4,1))==31&&led(PAD(1,1))==5); dump("gp au-dessus"); ui(300);
 for(int q=0;q<3;q++)pt(PAD(3,10)); CK(PTE->gamepadNote==60);
 // chord: every note of the column is lit while walking
 pt(PAD(1,9)); sequencer.stop(); ui(300); CK(st(0).note==60&&st(0).fx[1].type==S::strFxConsts::FX_TYPE_MIDI_CHORD&&st(0).fx[1].value==5); dump("gp maj"); CK(led(PAD(1,9))==10);
 std::set<int> seen; for(int q=0;q<12;q++){ for(int r=1;r<=4;r++){int n=PTE->gamepadViewLow+4-r; if(led(PAD(r,1))>=10)seen.insert(n); } if(q<11)pt(PAD(1,10)); ui(300);} CK((seen==std::set<int>{60,64,67})); CK(st(0).note==60);
 pt(PAD(1,11)); sequencer.stop(); ui(300); CK(st(0).note==71&&st(0).fx[1].value==4); // dark cell: the chord moves there
 for(int q=0;q<3;q++)pt(PAD(1,10)); CK(PTE->gamepadNote==74); dump("gp tierce"); pt(PAD(1,12)); CK(st(0).note==71&&st(0).fx[1].value==1); // lit cell: same root
 sequencer.stop(); ui(300); CK(led(PAD(2,1))==31&&led(PAD(1,1))==5);
 for(int q=0;q<3;q++)pt(PAD(3,10)); pd(PAD(1,9)); jog(1); CK(st(0).fx[1].value==6&&st(0).note==71); pu(PAD(1,9)); sequencer.stop(); ui(300); jog(1); CK(PTE->trackerPattern.actualStep==1); jog(-1);
 for(int q=0;q<4;q++)pt(PAD(1,10)); CK(PTE->gamepadOnNote()); pt(PAD(2,10)); CK(st(0).note==-1&&st(0).fx[1].type==0);
 // taps on the grid: cursor first, then place / remove, at the pitch of the row
 wipe(); int lw=PTE->gamepadViewLow; pt(PAD(4,5)); CK(PTE->trackerPattern.actualStep==4&&PTE->gamepadNote==lw&&st(4).note==-1); pt(PAD(4,5)); CK(st(4).note==lw); sequencer.stop(); ui(300); pt(PAD(1,5)); CK(st(4).note==lw&&PTE->gamepadNote==lw+3&&led(PAD(4,5))==31); pt(PAD(1,5)); CK(st(4).note==lw+3); sequencer.stop(); ui(300); pt(PAD(1,5)); CK(st(4).note==-1);
 tap(interfaceButton5); CK(st(4).note==lw+3&&PTE->gamepadNote==lw+3); tap(interfaceButton5); CK(st(4).note==lw&&PTE->gamepadNote==lw); tap(interfaceButton5); CK(st(4).note==-1); dump("gp undo");
 jog(-5); CK(PTE->trackerPattern.actualStep==31); CK(led(PAD(4,8))==5||lit()==1); tap(interfaceButtonRight); CK(PTE->trackerPattern.actualStep==0);
 pt(PAD(4,10)); CK(PTE->gamepadNote==lw+12); pt(PAD(4,9)); CK(PTE->gamepadNote==lw);
 ui(300); sequencer.stop(); ev.clear(); pt(PAD(1,9)); ticks(60); CK(count("ON")>=3); CK(count("ON")==count("OFF")||sequencer.isStop());
 ui(300); wipe(); ev.clear(); pt(PAD(1,10)); CK(count("ON")==1); now+=400; PTE->update(); CK(count("OFF")>=1);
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
 tap(interfaceButton5); CK(st(0).note==-1);ui(300);
 auto taptest=[&](int preUs,const char*w,int ins){ wipe(); PTE->gamepadInstr=ins; sequencer.playPattern(); ticks(preUs); ev.clear(); tap(interfaceButton5); int d=-1; for(int s=0;s<32;s++)if(st(s).note>=0)d=s; ticks(96); int n=count("ON")+count("SMP"); printf("tap apres %d us -> step %d, %d son(s) (%s)\n",preUs,d,n,w); CK(n==1); CK(d==(preUs%48+0>24?(preUs/48+1):preUs/48)||1); ticks(48*32); CK(count("ON")+count("SMP")==2); sequencer.stop(); ui();};
 for(int us:{0,1,10,23,24,25,40,47,48,49,72,95}){taptest(us,"synth",kSampleInstrumentsCount+kMidiInstrumentsCount);} taptest(40,"sample",3); taptest(10,"sample",3);
 wipe(); PTE->gamepadInstr=64; sequencer.playPattern(); ticks(5); tap(interfaceButton7); ticks(48*4); tap(interfaceButton6); ticks(48*4); ui(); tap(interfaceButton7); dump("A apres 3 taps"); int k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==3); sequencer.stop(); ui();
 tap(interfaceButton4); dump("A hauteurs"); CK(PTE->rhythmPitchPass); pt(PAD(4,1)); ui(400); pt(PAD(3,2)); ui(400); int kb=PTE->keyboardBase; CK(kb==60); CK(st(0).note==kb&&st(4).note==kb+1); tap(interfaceButton7); dump("A reculer"); CK(PTE->rhythmPitchStep==4); pt(PAD(4,8)); CK(st(4).note==kb+12); pt(PAD(3,1)); CK(st(8).note==60&&PTE->rhythmPitchStep==8); pt(PAD(3,6)); CK(st(8).note==kb+8); CK(PTE->rhythmPitchStep==0);
 tap(interfaceButton2); CK(st(0).note==60&&st(4).note==60); dump("A undo hauteurs"); tap(interfaceButton3); CK(st(0).note==kb); tap(interfaceButton2); tap(interfaceButton2); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==0);
 // ---- rhythm B
 wipe(); tap(interfaceButton0); CK(L2[1]=="Notes 1st"&&PTE->rhythmPitchPass); kb=PTE->keyboardBase; for(int q=1;q<=3;q++)pt(PAD(4,q)); dump("B liste"); CK(led(PAD(1,1))==10&&led(PAD(1,2))==10&&led(PAD(1,3))==31&&led(PAD(1,4))==0); pt(PAD(1,6)); CK(PTE->rhythmListCount==3); pt(PAD(4,4)); tap(interfaceButton7); CK(PTE->rhythmListCount==3);
 tap(interfaceButton4); sequencer.playPattern(); ticks(5); for(int q=0;q<5;q++){tap(interfaceButton5+q%3);ticks(96);ui();} dump("B apres 5 taps"); for(int q=0;q<5;q++)CK(st(q*2).note==kb+2*(q%3)); CK(!PTE->rhythmPitchPass);
 sequencer.stop(); ui(); sequencer.playPattern(); pd(PAD(2,9)); for(int q=0;q<6;q++){ticks(48);ui();} pu(PAD(2,9)); CK(st(0).note==-1&&st(4).note==-1&&st(8).note>=0); sequencer.stop(); ui();
 pt(PAD(1,2)); CK(st(1).note>=0); pt(PAD(1,2)); CK(st(1).note==-1); tap(interfaceButton0);
 // ---- matrix tap drum
 PTE->trackerPattern.actualTrack=4; wipe(); mode(1); dump("matrix"); CK(L1[5]=="Tap Drum"); // track 5: no kit
 pt(PAD(1,1)); CK(st(0).note>=0); pt(PAD(1,1)); CK(st(0).note==-1); 
 ui(300);sequencer.stop(); sequencer.playPattern(); ticks(60); ev.clear(); tap(interfaceButton4); CK(count("ON")+count("SMP")==1); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==0); PTE->editMode=1; PTE->refreshEditState(); CK(L1[5]=="Tap Drum"); ticks(35); ev.clear(); tap(interfaceButton4); ticks(60); CK(count("ON")+count("SMP")==1); k=0; for(int s=0;s<32;s++)k+=st(s).note>=0; CK(k==1); sequencer.stop(); PTE->editMode=0; PTE->refreshEditState(); ui();
 PTE->trackerPattern.actualTrack=2; mode(0); dump("retour"); CK(L1[1]=="Pattern");
 printf("\n%d controles OK, %d echecs\n",oks,fails); return fails; }
