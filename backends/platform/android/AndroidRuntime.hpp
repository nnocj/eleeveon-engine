#pragma once
namespace eleeveon::android {
// Stage APK assets into app-private storage, then select it as the game cwd.
void prepareRuntime();
void logStartupError(const char* message);
// Install after InitWindow; detach before CloseWindow. Raylib retains event ownership.
void attachLifecycle();
void detachLifecycle();
bool backgrounded(); // atomic; also read by audio worker
bool consumeLowMemory();
bool consumeResume();
bool tiltAvailable();
void setTiltActive(bool active);
void recenterTilt();
float tiltAxis();
int thermalStatus(); // -1 if unavailable (Android < 11 or unsupported device)

}
