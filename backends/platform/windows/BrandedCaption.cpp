// Windows-only translation unit: keep Win32 types away from raylib headers.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <chrono>
namespace eleeveon {
void updateBrandedCaption(void* handle) {
    if (!handle) return;
    using Clock=std::chrono::steady_clock;
    static auto next=Clock::time_point{};
    if (Clock::now()<next) return;
    next=Clock::now()+std::chrono::seconds(1);
    static HMODULE dwm=LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return;
    using SetAttr=HRESULT (WINAPI*)(HWND,DWORD,LPCVOID,DWORD);
    static auto set=reinterpret_cast<SetAttr>(GetProcAddress(dwm,"DwmSetWindowAttribute"));
    if (!set) return;
    DWORD light=1, size=sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
    BOOL dark=light==0;
    HWND hwnd=static_cast<HWND>(handle);
    if (FAILED(set(hwnd,20,&dark,sizeof(dark)))) set(hwnd,19,&dark,sizeof(dark));
    COLORREF caption=dark?RGB(23,35,48):RGB(242,245,248), text=dark?RGB(234,241,247):RGB(24,44,61), border=dark?RGB(48,69,87):RGB(206,218,228);
    set(hwnd,35,&caption,sizeof(caption)); set(hwnd,36,&text,sizeof(text)); set(hwnd,34,&border,sizeof(border));
}
}
