#pragma once
#include <dwmapi.h>
inline int workHz(POINT p){
 MONITORINFOEXW info{};info.cbSize=sizeof(info);DEVMODEW mode{};mode.dmSize=sizeof(mode);
 if(GetMonitorInfoW(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&info)
    &&EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode)&&mode.dmDisplayFrequency>=24&&mode.dmDisplayFrequency<=600)
    return int(mode.dmDisplayFrequency);
 return 60;
}
