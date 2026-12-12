#pragma once
#include "Foundation.hpp"
namespace eleeveon::engine {
// Presentation state is independent of game-specific panel types.
enum class SceneState { Title, Gameplay, Overlay, Map };
inline SceneState resolveScene(bool title,bool overlay,bool map){
 if(title)return SceneState::Title;
 if(map)return SceneState::Map;
 if(overlay)return SceneState::Overlay;
 return SceneState::Gameplay;
}
inline const char* sceneName(SceneState s){switch(s){case SceneState::Title:return "title";case SceneState::Overlay:return "overlay";case SceneState::Map:return "map";default:return "gameplay";}}
inline bool advancesWorld(SceneState s){return s==SceneState::Gameplay;}
}
