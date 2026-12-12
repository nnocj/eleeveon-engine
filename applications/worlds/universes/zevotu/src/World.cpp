#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace labadi {
namespace {constexpr float EnvironmentWidth=3600.f,EnvironmentHeight=2600.f;}

static const std::vector<Area> WORLD = {
 {"Torman Village","OLD SITE - Heritage coast",{
    {"calabash","Gourd Garden","Traditional gourd vines and heritage",{255,182},57,1},
    {"archive","Old Archive","Compensation records",{630,215},66,2},
    {"dealer","Car Dealership","Used vehicle for 350 coins",{790,445},72,3},
    {"market","Torman Market","Trading and village crafts",{480,465},65,4}}},
 {"Labadi Beach","OLD SITE - Coastal district",{
    {"club","Beach Club","Nightlife and social gatherings",{735,220},72,5},
    {"apartments","Ocean Apartments","Affluent waterfront residences",{580,420},75,6},
    {"job","Cafe","Casual work and refreshments",{280,275},70,7}}},
 {"New Site","NEW SITE - Forest & settlements",{
    {"ridge","Mountain Trail","Clues to Bruku",{755,170},75,8},
    {"station","Transport Terminal","Cross-island connections",{330,440},70,9},
    {"mines","Mining Office","Industrial contracts",{605,480},72,10}}},
 {"Community Park","OLD SITE - Everyday life",{
    {"football","Football Pitch","Community match",{530,335},85,11},
    {"fieldjob","Community Workshop","Earn a little money",{260,205},70,12}}}
};
const std::vector<Area>& World::areas(){return WORLD;}
const Area& World::currentArea()const{return WORLD.at(state.area);}
World::World(){
 state.characters={
 {"naa","Elder Naa","Village elder",0,{345,320},{345,320},0.1f,7,17},
 {"kojo","Kojo","Torman acquaintance",0,{600,355},{600,355},0.8f,9,19},
 {"esi","Esi","Visitor with connections",1,{590,285},{590,285},0.3f,12,22},
 {"ama","Ama","Cafe employee",1,{300,375},{300,375},0.6f,8,18},
 {"mensah","Mensah","Former clerk",2,{460,310},{460,310},0.5f,10,17},
 {"yawo","Yawo","Rural guide",2,{700,330},{700,330},0.7f,7,17},
 {"kwame","Kwame","Football organizer",3,{425,335},{425,335},0.2f,15,19},
 {"akua","Akua","Workshop manager",3,{270,310},{270,310},0.9f,9,17}
 };
 state.evidence={{"gourds","Gourd heritage","The old garden predates industrial development."},{"archive","Compensation ledger","Ledger suggests missing entries in the relocation payments."},{"witness","Witness testimony","The former clerk remembers disputed records."},{"bruku","Bruku observation","A guide reports inconsistent navigation readings."},{"outlaw","Transport offer","A profitable but suspicious delivery proposal."}};
 journal("Welcome","Your story begins","The world continues around you. Keep your own notes, meet people, and choose your direction.");
 updateCharacters();
}






















} // namespace labadi
