#pragma once
#include <hidsdi.h>
#include <hidpi.h>
#include <map>
#include <thread>
#include "TouchpadGestureEngine.h"
#include "WorkspaceSwipeIpc.h"
#pragma comment(lib,"hid.lib")
// Raw digitizer contacts -> WacOS IPC. No keyboard injection, hooks, driver changes,
// or interference with one/two-finger pointer, scroll, zoom, taps and dragging.
namespace PrecisionTouchpad {
inline constexpr wchar_t Key[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\PrecisionTouchPad";
inline constexpr const wchar_t* Values[]={L"ThreeFingerSlideEnabled",L"FourFingerSlideEnabled",L"ThreeFingerUp",L"ThreeFingerDown",L"ThreeFingerLeft",L"ThreeFingerRight",L"FourFingerUp",L"FourFingerDown",L"FourFingerLeft",L"FourFingerRight"};
struct Saved {bool present=false;DWORD value=0;};
struct Device {
 std::vector<BYTE> preparsed;
 std::vector<HIDP_VALUE_CAPS> values;
 TouchpadGestures::Engine engine;
 WorkspaceSwipe::Engine swipe{3,4,45.0,3.0};
 ULONGLONG lastSwipe=0;
};
struct State {
 HANDLE stop=nullptr;
 std::wstring profile;
 std::map<HANDLE,Device> devices;
 std::array<Saved,10> saved{};
 bool owned=false;
 unsigned long long frames=0,gestures=0;
 unsigned maxContacts=0;
};
inline void Notify(){DWORD_PTR result=0;SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,reinterpret_cast<LPARAM>(Key),SMTO_ABORTIFHUNG,100,&result);}
inline void Status(State& s){
 static ULONGLONG last=0;auto now=GetTickCount64();if(now-last<500)return;last=now;
 auto p=s.profile.substr(0,s.profile.find_last_of(L"\\/"))+L"\\touchpad-status.ini";
 WritePrivateProfileStringW(L"Touchpad",L"NativeGestures",s.owned?L"1":L"0",p.c_str());
 WritePrivateProfileStringW(L"Touchpad",L"Frames",std::to_wstring(s.frames).c_str(),p.c_str());
 WritePrivateProfileStringW(L"Touchpad",L"Gestures",std::to_wstring(s.gestures).c_str(),p.c_str());
 WritePrivateProfileStringW(L"Touchpad",L"MaxContacts",std::to_wstring(s.maxContacts).c_str(),p.c_str());
}
inline void Release(State& s){
 if(!s.owned)return;HKEY k=nullptr;
 if(RegOpenKeyExW(HKEY_CURRENT_USER,Key,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&k)==ERROR_SUCCESS){
  for(size_t i=0;i<s.saved.size();i++){DWORD current=0,size=sizeof(current),type=0;
   // Preserve later manual changes rather than overwriting them at shutdown.
   if(RegQueryValueExW(k,Values[i],nullptr,&type,reinterpret_cast<BYTE*>(&current),&size)==ERROR_SUCCESS&&type==REG_DWORD&&current==0){
    if(s.saved[i].present)RegSetValueExW(k,Values[i],0,REG_DWORD,reinterpret_cast<const BYTE*>(&s.saved[i].value),sizeof(DWORD));
    else RegDeleteValueW(k,Values[i]);
   }
  }RegCloseKey(k);
 }s.owned=false;Notify();Status(s);
 WritePrivateProfileStringW(L"Original",L"Active",L"0",(s.profile.substr(0,s.profile.find_last_of(L"\\/"))+L"\\touchpad-native-backup.ini").c_str());
}
inline bool Acquire(State& s){
 if(s.owned)return true;HKEY k=nullptr;
 if(RegOpenKeyExW(HKEY_CURRENT_USER,Key,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&k)!=ERROR_SUCCESS)return false;
 for(size_t i=0;i<s.saved.size();i++){DWORD size=sizeof(DWORD),type=0;s.saved[i]={};
  s.saved[i].present=RegQueryValueExW(k,Values[i],nullptr,&type,reinterpret_cast<BYTE*>(&s.saved[i].value),&size)==ERROR_SUCCESS&&type==REG_DWORD;
  if(!s.saved[i].present&&type!=0){RegCloseKey(k);return false;}
 }
 // Persist a recovery copy before touching the live gesture assignment.
 auto backup=s.profile.substr(0,s.profile.find_last_of(L"\\/"))+L"\\touchpad-native-backup.ini";
 if(GetPrivateProfileIntW(L"Original",L"Active",0,backup.c_str())==1){
  for(size_t i=0;i<s.saved.size();i++){wchar_t text[40]{};GetPrivateProfileStringW(L"Original",Values[i],L"absent",text,40,backup.c_str());s.saved[i].present=wcscmp(text,L"absent")!=0;s.saved[i].value=wcstoul(text,nullptr,10);}
 }else for(size_t i=0;i<s.saved.size();i++)WritePrivateProfileStringW(L"Original",Values[i],s.saved[i].present?std::to_wstring(s.saved[i].value).c_str():L"absent",backup.c_str());
 WritePrivateProfileStringW(L"Original",L"Active",L"1",backup.c_str());
 DWORD zero=0;s.owned=true;
 for(auto name:Values)if(RegSetValueExW(k,name,0,REG_DWORD,reinterpret_cast<const BYTE*>(&zero),sizeof(zero))!=ERROR_SUCCESS){RegCloseKey(k);Release(s);return false;}
 RegCloseKey(k);Notify();Status(s);return true;
}
inline Device* GetDevice(State& s,HANDLE handle){
 auto it=s.devices.find(handle);if(it!=s.devices.end())return &it->second;
 RID_DEVICE_INFO info{};info.cbSize=sizeof(info);UINT size=sizeof(info);
 if(GetRawInputDeviceInfoW(handle,RIDI_DEVICEINFO,&info,&size)==UINT(-1)||info.dwType!=RIM_TYPEHID||info.hid.usUsagePage!=13||info.hid.usUsage!=5)return nullptr;
 Device d;size=0;GetRawInputDeviceInfoW(handle,RIDI_PREPARSEDDATA,nullptr,&size);if(size==0||size>1024*1024)return nullptr;
 d.preparsed.resize(size);if(GetRawInputDeviceInfoW(handle,RIDI_PREPARSEDDATA,d.preparsed.data(),&size)==UINT(-1))return nullptr;
 auto pp=reinterpret_cast<PHIDP_PREPARSED_DATA>(d.preparsed.data());HIDP_CAPS caps{};if(HidP_GetCaps(pp,&caps)!=HIDP_STATUS_SUCCESS)return nullptr;
 USHORT count=caps.NumberInputValueCaps;d.values.resize(count);if(HidP_GetValueCaps(HidP_Input,d.values.data(),&count,pp)!=HIDP_STATUS_SUCCESS)return nullptr;
 d.values.resize(count);return &s.devices.emplace(handle,std::move(d)).first->second;
}
inline void Report(State& s,Device& d,char* bytes,ULONG length){
 auto pp=reinterpret_cast<PHIDP_PREPARSED_DATA>(d.preparsed.data());std::vector<TouchpadGestures::Contact> contacts;
 for(auto id:d.values){if(id.UsagePage!=13||id.IsRange||id.NotRange.Usage!=0x51||id.ReportID!=BYTE(bytes[0]))continue;
  USAGE usages[32]{};ULONG n=32;if(HidP_GetUsages(HidP_Input,13,id.LinkCollection,usages,&n,pp,bytes,length)!=HIDP_STATUS_SUCCESS)continue;
  bool tip=false,confidence=true;for(ULONG i=0;i<n;i++)if(usages[i]==0x42)tip=true;
  // Confidence is optional; when present it must be asserted (palm rejection).
  HIDP_BUTTON_CAPS bc{};USHORT bcCount=1;
  if(HidP_GetSpecificButtonCaps(HidP_Input,13,id.LinkCollection,0x47,&bc,&bcCount,pp)==HIDP_STATUS_SUCCESS){confidence=false;for(ULONG i=0;i<n;i++)if(usages[i]==0x47)confidence=true;}
  if(!tip||!confidence)continue;
  ULONG identifier=0,x=0,y=0;const HIDP_VALUE_CAPS *xc=nullptr,*yc=nullptr;
  for(auto& c:d.values)if(c.ReportID==id.ReportID&&c.LinkCollection==id.LinkCollection&&c.UsagePage==1&&!c.IsRange){if(c.NotRange.Usage==0x30)xc=&c;if(c.NotRange.Usage==0x31)yc=&c;}
  if(!xc||!yc||xc->LogicalMax<=xc->LogicalMin||yc->LogicalMax<=yc->LogicalMin)continue;
  if(HidP_GetUsageValue(HidP_Input,13,id.LinkCollection,0x51,&identifier,pp,bytes,length)!=HIDP_STATUS_SUCCESS||HidP_GetUsageValue(HidP_Input,1,id.LinkCollection,0x30,&x,pp,bytes,length)!=HIDP_STATUS_SUCCESS||HidP_GetUsageValue(HidP_Input,1,id.LinkCollection,0x31,&y,pp,bytes,length)!=HIDP_STATUS_SUCCESS)continue;
  auto mm=[](ULONG value,const HIDP_VALUE_CAPS& c){int exp=int(c.UnitsExp&15);if(exp>=8)exp-=16;double width=double(c.PhysicalMax-c.PhysicalMin)*std::pow(10.,exp);if((c.Units&15)==1)width*=10.;else if((c.Units&15)==3)width*=25.4;else return -1.;return (double(value)-c.LogicalMin)/(c.LogicalMax-c.LogicalMin)*width;};
  double px=mm(x,*xc),py=mm(y,*yc);if(px<0||py<0)continue;contacts.push_back({identifier,px,py});
 }
 s.frames++;s.maxContacts=std::max(s.maxContacts,unsigned(contacts.size()));
 auto action=d.engine.Frame(contacts,double(GetTickCount64()));
 HWND workspace=FindWindowW(L"ShellMensagens",nullptr);
 if(WorkspaceSwipe::Supported(workspace)){
  std::vector<WorkspaceSwipe::Contact> points;for(auto p:contacts)points.push_back({p.id,p.x,p.y});
  const auto now=GetTickCount64();auto event=d.swipe.Frame(points,now/1000.);
  if(event.phase!=WorkspaceSwipe::Phase::None&&(event.phase!=WorkspaceSwipe::Phase::Update||now-d.lastSwipe>=8)){
   WorkspaceSwipe::Send(event);d.lastSwipe=now;
  }
  if(d.swipe.Claimed()||event.phase!=WorkspaceSwipe::Phase::None)return;
 }else d.swipe.Reset();
 if(action==TouchpadGestures::Action::None)return;
 HWND shell=FindWindowW(L"ShellMensagens",nullptr);if(!shell)return;
 const WPARAM panel=action==TouchpadGestures::Action::Overview?20:action==TouchpadGestures::Action::Previous?21:action==TouchpadGestures::Action::Next?22:23;
 if(PostMessageW(shell,RegisterWindowMessageW(L"ShellAbrirPainel"),panel,0)){s.gestures++;WritePrivateProfileStringW(L"Touchpad",L"LastAction",std::to_wstring(panel).c_str(),(s.profile.substr(0,s.profile.find_last_of(L"\\/"))+L"\\touchpad-status.ini").c_str());}
}
inline LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(m==WM_NCCREATE){s=reinterpret_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
 if(s&&m==WM_INPUT&&s->owned){UINT size=0;GetRawInputData(reinterpret_cast<HRAWINPUT>(l),RID_INPUT,nullptr,&size,sizeof(RAWINPUTHEADER));
  if(size>=sizeof(RAWINPUTHEADER)&&size<=1024*1024){std::vector<BYTE> data(size);if(GetRawInputData(reinterpret_cast<HRAWINPUT>(l),RID_INPUT,data.data(),&size,sizeof(RAWINPUTHEADER))==size){auto raw=reinterpret_cast<RAWINPUT*>(data.data());
   if(raw->header.dwType==RIM_TYPEHID){auto& hid=raw->data.hid;const size_t start=offsetof(RAWINPUT,data)+offsetof(RAWHID,bRawData);if(hid.dwSizeHid&&start+size_t(hid.dwSizeHid)*hid.dwCount<=size)if(auto d=GetDevice(*s,raw->header.hDevice))for(DWORD i=0;i<hid.dwCount;i++)Report(*s,*d,reinterpret_cast<char*>(hid.bRawData+i*hid.dwSizeHid),hid.dwSizeHid);}
  }}
 }
 return DefWindowProcW(h,m,w,l);
}
inline std::thread Start(HANDLE stop,const std::wstring& profile){return std::thread([stop,profile]{
 State s;s.stop=stop;s.profile=profile;WNDCLASSW c{};c.hInstance=GetModuleHandleW(nullptr);c.lpfnWndProc=Proc;c.lpszClassName=L"WacOSPrecisionTouchpad";RegisterClassW(&c);
 HWND h=CreateWindowExW(0,c.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,c.hInstance,&s);if(!h)return;
 RAWINPUTDEVICE device{13,5,RIDEV_INPUTSINK,h};if(!RegisterRawInputDevices(&device,1,sizeof(device))){DestroyWindow(h);return;}
 UINT n=0;GetRawInputDeviceList(nullptr,&n,sizeof(RAWINPUTDEVICELIST));std::vector<RAWINPUTDEVICELIST> list(n);if(GetRawInputDeviceList(list.data(),&n,sizeof(RAWINPUTDEVICELIST))!=UINT(-1))for(auto d:list)if(d.dwType==RIM_TYPEHID)GetDevice(s,d.hDevice);
 while(WaitForSingleObject(stop,0)==WAIT_TIMEOUT){
  if(!s.devices.empty()&&FindWindowW(L"ShellMensagens",nullptr))Acquire(s);else Release(s);
  auto wait=MsgWaitForMultipleObjects(1,&stop,FALSE,500,QS_ALLINPUT);if(wait==WAIT_OBJECT_0)break;
  MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}Status(s);
 }
 Release(s);device.dwFlags=RIDEV_REMOVE;device.hwndTarget=nullptr;RegisterRawInputDevices(&device,1,sizeof(device));DestroyWindow(h);
 });}
}
