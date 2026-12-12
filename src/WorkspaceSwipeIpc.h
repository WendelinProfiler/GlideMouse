#pragma once
#include <windows.h>
#include "WorkspaceSwipe.h"
namespace WorkspaceSwipe {
inline bool Supported(HWND shell){
 return shell&&GetPropW(shell,L"WacOSWorkspaceSwipe")!=nullptr;
}
inline bool Send(const Event& event){
 if(event.phase==Phase::None)return false;
 HWND shell=FindWindowW(L"ShellMensagens",nullptr);
 if(!shell)return false;
 return PostMessageW(shell,RegisterWindowMessageW(L"ShellWorkspaceSwipe"),WPARAM(event.phase),LPARAM(LONG(std::clamp(event.progress,-1.2,1.2)*100000.)))!=FALSE;
}
}
