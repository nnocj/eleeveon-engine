#include "eleeveon/engine/UndergroundWalk.hpp"
#include "eleeveon/engine/Presentation.hpp"
#pragma once
#include "World.hpp"
#include "eleeveon/engine/PlayerPreferences.hpp"
#include "eleeveon/engine/Speedometer.hpp"
#include "eleeveon/engine/AudioPreferences.hpp"
#include "eleeveon/engine/MapViewport.hpp"
#include "eleeveon/engine/PlanetarySurveyView.hpp"
#include "eleeveon/engine/GlobalGPSView.hpp"
#include "eleeveon/engine/SurfaceMapControls.hpp"
#include "eleeveon/engine/NavigationMap.hpp"
#include "Scene3D.hpp"
#include "eleeveon/engine/TerminalService.hpp"
#include "eleeveon/engine/BoosterService.hpp"
#include "eleeveon/engine/UpperStageHandling.hpp"
#include "eleeveon/engine/TowerAccess.hpp"
#include "eleeveon/engine/TerminalTow.hpp"
#include "eleeveon/engine/InlandTransport.hpp"
#include "eleeveon/engine/AerospaceView.hpp"
#include "Environment.hpp"
#include "Atlas.hpp"
#include "SpriteLibrary.hpp"
#include "raylib.h"
#include <string>

namespace labadi {
enum class Panel {None,Help,Menu,Travel,Notebook,Calendar,Investigation,Story,Settings,Dialogue,WriteNote,AudioSettings,Quick,QuickVehicles,QuickBoats,QuickUnderground,QuickPlaces,PlayerSettings};
class Game {
 World world_;
 Environment environment_;
 Atlas atlas_;
 SpriteLibrary sprites_;
 Scene3D scene3d_;
 eleeveon::engine::space::View aerospace_;
 int facing_=0;
 Vector2 cruisePosition_{12780.f,13500.f};
 bool atlasReady_=false;
 bool coverOpen_=true;
 float cinematicTime_=0;
 bool montageDone_=false;
 eleeveon::engine::Presentation presentation_;
 Texture2D cover_{};
 bool coverLoaded_=false;
 bool mapOpen_=false;
 eleeveon::engine::planet::stream::SurveyView terrainSurvey_;
 eleeveon::engine::planet::chart::GPSView globalGPS_;
 bool surveyGPSOpen_=false;
 bool aerospaceMapOnly_=false;
 bool parkedSpacecraft_=false;
 eleeveon::engine::space::MarineRecovery marineRecovery_;
 eleeveon::engine::space::TowerAccess towerAccess_;
 eleeveon::engine::space::TerminalService terminalService_;
 eleeveon::engine::space::TerminalTow terminalTow_;
 eleeveon::engine::space::InlandTransport inlandTransport_;
 eleeveon::engine::space::BoosterService boosterService_;
 eleeveon::engine::space::UpperStageHandling upperHandling_;
 bool upperHandlingClear(double x,double z)const;
 bool stackHandlingClear(double x,double z)const;
 bool boosterServiceOpen_=false;
 bool boosterServiceNearby()const;
 bool boosterServiceClear()const;
 bool terminalServiceOpen_=false;
 bool terminalServiceNearby()const;
 void updateTerminalService(float dt);
 void inputTerminalService();
 void drawTerminalService()const;
 bool flightLocalMap()const;
 Vector2 flightMapPosition()const;
 Vector2 trackedFlightMapPosition()const;
 void drawFlightSurfaceMap()const;
 void inputFlightSurfaceMap(float dt);
 bool exitSpacecraft();
 void updateParkedRecovery(float dt);
 void openSpaceHelp();
 eleeveon::engine::MapViewport mapView_;
 eleeveon::engine::SurfaceMapControls mapControls_;
 eleeveon::engine::UndergroundWalk underground_;
 int minimapSize_=0;
 eleeveon::engine::Speedometer speedometer_;
 bool speedometerAvailable()const;
 eleeveon::engine::SpeedReading speedometerReading()const;
 bool draggingMap_=false;
 Vector2 mapDragOffset_{};
 void recoverPlayer();
 eleeveon::engine::NavigationMap navigation_;
 float mapBearing_=180;
 Rectangle minimapBounds()const;
 eleeveon::engine::PlayerPreferences preferences_;
 bool musicEnabled_=true;
 float volume_=0.3f;
 eleeveon::engine::AudioPreferences audioPreferences_;
 double messageUntil_=0;
 std::string lastMessage_;
 int loadedArea_=-1;
 Music ambient_{};
 bool audioReady_=false;
 Panel panel_=Panel::Menu;
 bool showDebug_=false;
 int selected_=0;
 int scroll_=0;
 std::string currentInteraction_;
 std::string textInput_;
 float motion_=0;
public:
 void run();
private:
 void input(float dt);
 void draw();
 void drawScene()const;
 void drawCover()const;
 void drawHud()const;
 void drawPanel()const;
 void drawPerson(const Character& c)const;
 void saveCruiseLocation()const;
 void loadCruiseLocation();
 void open(Panel p);
 void interact();
 void select(int digit);
};
}
