#include "meter_history.hpp"
#include "analysis_stage.hpp"
#include "neural_mix.hpp"
#include <cassert>
#include <iostream>
using namespace cmx;
static bool near(double a,double b){return std::abs(a-b)<1e-8;}
int main(){
 MeterSampleTimeline timeline;
 assert(near(timeline.begin(100),0)); timeline.advance(44100,44100);
 assert(near(timeline.begin(115),1)); // huge render gap must not change media time
 assert(near(meterWallOrigin.load(),100)); timeline.advance(48000,48000);
 assert(near(timeline.begin(130),2));
 assert(near(meterTarget(4,true,999,500,100),3.5));
 assert(near(meterTarget(4,true,999,-500,100),4.5));
 assert(near(meterTarget(0,false,107,500,100),3.5));
 assert(meterTarget(0,false,107,-6000,-1)<0);
 timeline.reset();assert(near(timeline.begin(400),0));assert(near(meterWallOrigin.load(),400));
 for(unsigned fs:{44100u,48000u,96000u}){
  timeline.reset(); AnalysisStage master;master.reset();clearInstrumentMeters();NeuralMix mix(fs);Settings s;s.instrumentSolo=1u<<1;s.headroomDb=0;s.front=1;
  unsigned hop=fs/60; unsigned n=hop*8+23;
  // Deliberately split frames at irregular positions. Pulse occupies one measurement frame.
  unsigned pos=0; double wall=200;
  for(unsigned block:{hop/2,hop+7,hop*2+19,hop*3, n-(hop/2+hop+7+hop*2+19+hop*3)}){
   std::vector<float> pcm(size_t(block)*2*7,0);std::vector<double> out(block*6);
   for(unsigned i=0;i<block;i++)if(pos+i>=hop*3&&pos+i<hop*4)pcm[(block+i)*2]=pcm[(block+i)*2+1]=.5f;
   double t=timeline.begin(wall);mix.beginMeters(7,false,t);for(unsigned i=0;i<block;i++){auto z=mix.tick(pcm.data(),block,i,7,s,false);for(unsigned j=0;j<6;j++)out[i*6+j]=z[j];}
   master.process(out.data(),block,6,0x60f,fs,false,-1,100,0,t);timeline.advance(block,fs);pos+=block;wall+=2.7;
  }
  assert(pos==n);assert(analysisFrames.count==8&&instrumentMeterQueue.count==8);
  for(unsigned i=0;i<8;i++){double t=double(i*hop)/fs;assert(near(analysisFrames.at(i).time,t));assert(near(instrumentMeterQueue.at(i).time,t));}
  MeterReadCursor a,b;double peakA=-1,peakB=-1;auto t=double(hop*3+1)/fs;
  assert(readMeterHistory(analysisFrames,a,t,0,[&](const AnalysisSnapshot& f,bool){peakA=f.peak[0];}));
  assert(readMeterHistory(instrumentMeterQueue,b,t,0,[&](const InstrumentMeterSnapshot& f,bool){peakB=f.directPeak[1][0];}));
  assert(near(peakA,.5)&&near(peakB,.5));
  master.reset();clearInstrumentMeters();timeline.reset();assert(analysisFrames.empty()&&instrumentMeterQueue.empty());assert(near(timeline.begin(999),0));
 }
 std::cout<<"Playback meter: signed offset, fallback, mixed rates, irregular bursts, partial frames, pulse alignment Master/Direct, reset PASS\n";
}
