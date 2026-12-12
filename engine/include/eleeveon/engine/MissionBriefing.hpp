#pragma once
#include <cmath>
namespace eleeveon::engine::space {
// Wall-clock cadence, independent of accelerated simulation time.
struct MissionBriefing {
 int previous=-1; double next=0;
 int update(bool active,int phase,double now){
  if(!active){previous=-1;next=0;return -1;}
  if(!std::isfinite(now)||phase<0||phase>=8)return -1;
  if(phase!=previous){previous=phase;next=now+45;return phase;}
  return -1;
 }
};
inline constexpr const char* briefingLines[]={
 "Mission control. Monitor altitude, velocity and fuel during ascent.",
 "Orbital operations. Select a destination with N, then M to request transfer.",
 "Outbound transfer in progress. Monitor fuel and trajectory.",
 "Destination orbit. Press H to request descent, or B to request return.",
 "Descent in progress. Monitor vertical speed and fuel.",
 "Return transfer in progress. Monitor fuel and arrival status.",
 "Home recovery in progress. Remain aboard until touchdown.",
 "Surface operations. Return to the spacecraft before requesting departure.",
 "Outbound departure scheduled.", "Departure burn complete. Outbound coast established.", "One quarter of the outbound transfer complete.", "Halfway to the destination.", "Three quarters of the outbound transfer complete.", "Ninety percent of the outbound coast complete. Prepare for arrival.",
 "Return departure scheduled.", "Return departure burn complete. Heading towards Zevotu.", "One quarter of the return transfer complete.", "Halfway home to Zevotu.", "Three quarters of the return transfer complete.", "Ninety percent of the return coast complete. Prepare for arrival.",
 "Passing ten kilometres altitude.", "Passing fifty kilometres altitude.", "Passing one hundred kilometres altitude.", "Lunar descent below ten kilometres.", "Lunar descent below one kilometre.", "Lunar descent below one hundred metres.", "Lunar ascent above one kilometre.", "Lunar ascent above ten kilometres.", "Lunar ascent above fifty kilometres.", "Home recovery below fifty kilometres.", "Home recovery below ten kilometres."};
struct AltitudeMilestones {
 int phase=-1, last=-1;
 int update(int p,double a){
  if(p!=phase){phase=p;last=-1;}
  if(!std::isfinite(a))return -1;
  int m=-1,base=0;
  switch(p){case 0:base=20;m=a>=100000?2:a>=50000?1:a>=10000?0:-1;break;
  case 4:base=23;m=a<=100?2:a<=1000?1:a<=10000?0:-1;break;
  case 8:base=26;m=a>=50000?2:a>=10000?1:a>=1000?0:-1;break;
  case 6:base=29;m=a<=10000?1:a<=50000?0:-1;break;default:return -1;}
  if(m<=last)return -1;last=m;return base+m;
 }
};
struct TransferMilestones {
 int last=-1; bool active=false, home=false;
 int update(bool running,bool returning,double progress,bool departed){
  if(!running){active=false;last=-1;return -1;}
  if(!active||home!=returning){active=true;home=returning;last=-1;}
  int m=!departed?0:progress>=.9?5:progress>=.75?4:progress>=.5?3:progress>=.25?2:1;
  if(m<=last)return -1;last=m;return 8+(home?6:0)+m;
 }
};

}
