#pragma once
#include "../../src/MouseSdpProof.h"
// Native input does not run the USB bridge's periodic SDP check. Keep the
// existing Windows link alive only for the broker-assigned peripheral.
namespace MouseLink {
constexpr wchar_t Stop[]=L"Local\\GlideMouse.NativeLink.Stop";
inline bool Assigned(uint64_t address){
 constexpr auto key=L"SOFTWARE\\GlideMouse\\Handoff";
 DWORD mode=0,n=sizeof(mode);ULONGLONG target=0;
 if(RegGetValueW(HKEY_LOCAL_MACHINE,key,L"NativeMouseFeed",RRF_RT_REG_DWORD,nullptr,&mode,&n)||mode!=1)return false;
 n=sizeof(target);
 if(RegGetValueW(HKEY_LOCAL_MACHINE,key,L"DirectHidTarget",RRF_RT_REG_QWORD,nullptr,&target,&n)||target!=address)return false;
 wchar_t prefix[24];swprintf_s(prefix,L"%012llX.",address);
 auto name=std::wstring(prefix)+ConnectionPipe::UserSid();n=sizeof(mode);
 return !RegGetValueW(HKEY_LOCAL_MACHINE,key,name.c_str(),RRF_RT_REG_DWORD,nullptr,&mode,&n)&&mode==0;
}
inline void End(){
 HANDLE stop=OpenEventW(EVENT_MODIFY_STATE,FALSE,Stop);
 if(!stop)return;
 SetEvent(stop);CloseHandle(stop);
 for(int i=0;i<60;i++){
  HANDLE current=OpenEventW(SYNCHRONIZE,FALSE,Stop);
  if(!current)return;
  CloseHandle(current);Sleep(25);
 }
}
inline void Begin(){
 HANDLE existing=OpenEventW(SYNCHRONIZE,FALSE,Stop);
 if(existing){CloseHandle(existing);return;}
 wchar_t path[32768]{};if(!GetModuleFileNameW(nullptr,path,32768))return;
 auto args=std::wstring(L"\"")+path+L"\" --maintain";
 STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
 if(CreateProcessW(path,args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 }
}
inline int Run(uint64_t address){
 HANDLE stop=CreateEventW(nullptr,TRUE,FALSE,Stop);
 if(!stop)return 1;
 if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(stop);return 0;}
 MouseSdpProof proof;bool started=false;int lost=0;
 if(proof.Make())for(int attempt=0;;attempt++){
  if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT)break;
  if(!Assigned(address)){
   if(started||attempt>50)break;
  }else{
   BLUETOOTH_DEVICE_INFO current{sizeof(current)};
   if(MouseConnectionState::Query(address,current)==ERROR_SUCCESS&&current.fAuthenticated&&current.fConnected){
    if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT||!Assigned(address))break;
    started=true;lost=0;proof.Query(address);
   }else if((started&&++lost>=3)||(!started&&attempt>75))break;
  }
  if(WaitForSingleObject(stop,started&&!lost?1200:100)!=WAIT_TIMEOUT)break;
 }
 CloseHandle(stop);return 0;
}
}
