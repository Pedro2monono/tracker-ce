#include "mtStructs.h"
#include "patternEditor/patternEditor.h"
#include "fileManager.h"
#include "mtAudioEngine.h"
#include "mtPadsBacklight.h"
#include "mtSequencer.h"
#include "core/titleBar.h"
#include "core/interfacePopups.h"
#include "TrackerImpl.h"
#include <cstdio>
#include <string>
#include <vector>
#include <map>
#include <set>
enumStepPopups InterfacePopups::getStepPopupState(){return stepPopupState;}
static std::string T,R; static std::map<int,std::string> L1,L2; static std::map<int,bool> shown; static std::set<int> btn; static bool trace=false;
static std::vector<std::string> ev; static unsigned long now=0;
void log(const char*f,int a,int b,int c){char s[80];sprintf(s,f,a,b,c);ev.push_back(s); if(trace)puts(s);}
struct Tm: Timer { uint32_t millis()override{return now;} uint32_t micros()override{return now*1000;} void delay(int)override{} uint32_t clockCycles()override{return 0;} uint32_t clockCyclesPerUs()override{return 1;} };
std::vector<elapsedMillis*> elapsedMillis::uninitializedObjects; std::vector<unsigned long> elapsedMillis::startValue;
static Tm tm_; Timer* elapsedMillis::timer=&tm_;
void TitleBar::setTitle(const char*t){T=t;} void TitleBar::setRightLabel(const char*t){R=t;}
void cDisplay::setControlText(hControl h,const char*t){L1[h]=t;} void cDisplay::setControlText2(hControl h,const char*t){L2[h]=t;}
void cDisplay::setControlShow(hControl h){shown[h]=1;} void cDisplay::setControlHide(hControl h){shown[h]=0;}
bool Buttons::isButtonPressed(int b){return btn.count(b);}
static int perc_=-1; bool audioEngine::isPercSynth(uint8_t i){return i==perc_;}
void sendMidiNoteOn(uint8_t n,uint8_t v,uint8_t ch,bool s){log("ON %d ch%d syn%d",n,ch,s);}
void sendMidiNoteOff(uint8_t n,uint8_t v,uint8_t ch,bool s){log("OFF %d ch%d syn%d",n,ch,s);}
uint8_t playerEngine::noteOn(uint8_t i,int8_t n,int8_t v,uint8_t,uint8_t,uint8_t t2,uint8_t v2){log(t2==Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE?"SMP %d ins%d sl%d":"SMP %d ins%d tr%d",n,i,t2==Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE?v2:(int)(this-instrumentPlayer));return 0;}
#define PTE (&patternEditor)
using S=Sequencer;
static InputProcessor* ip; static Buttons bt; static TitleBar tb_;
static int fails=0,oks=0;
#define CK(c,...) do{ if(c){oks++;}else{fails++;printf("ECHEC l%d: %s | T='%s' R='%s'\n",__LINE__,#c,T.c_str(),R.c_str());} }while(0)
static S::strPattern* pat(){return sequencer.getPatternToUI();}
static auto& st(int s){return pat()->track[PTE->trackerPattern.actualTrack].step[s];}
static void press(int b){btn.insert(b);ip->processButtonsInput(b,buttonPress);} static void rel(int b){btn.erase(b);ip->processButtonsInput(b,buttonRelease);}
static void tap(int b){press(b);rel(b);}
static void pd(int p){ip->processPadsInput(p,buttonPress,127);} static void pu(int p){ip->processPadsInput(p,buttonRelease,0);} static void pt(int p){pd(p);pu(p);}
static void jog(int v){ for(;v;v+=v>0?-1:1) ip->pots[interfacePot0].funct1(v>0?1:-1);} 
static int PAD(int r,int c){return (r-1)*12+c-1;}  // 1-based like the docs
static void ui(int ms=25){now+=ms;PTE->update();}
static void ticks(int us){ for(int i=0;i<us*12;i++){sequencer.tick_uStep();} }
static void shiftPat(){press(interfaceButtonShift);tap(interfaceButtonPattern);rel(interfaceButtonShift);}
static int led(int p){return padsBacklight.backLayer[p];}
static void wipe(){ while(!sequencer.isStop())sequencer.stop(); for(int s=0;s<128;s++){auto&x=st(s);x.note=-1;x.instrument=0;x.fx[0]={0,0};x.fx[1]={0,0};x.volume=-1;x.micromove=-1;} PTE->trackerPattern.actualStep=0; ui(); ev.clear();}
static int count(const char*p){int n=0;for(auto&e:ev)n+=e.rfind(p,0)==0;return n;}
static void mode(int m){ if(PTE->getPadMode()==m)return; shiftPat(); PTE->padModeListPos=m; shiftPat(); ui(); ev.clear(); CK(PTE->getPadMode()==m);}
static void dump(const char*w){printf("%-34s [%s] [%s] F:",w,T.c_str(),R.c_str());for(int i=0;i<8;i++)printf(" %s/%s |",L1[i+1].c_str(),L2[i+1].c_str());puts("");}
struct Ld: Leds { void setLed(int,bool,int)override{} };
static Ld leds_;
#include "tests.inc"
