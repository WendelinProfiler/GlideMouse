#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bluetoothapis.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <cstdio>
#include <string>
using namespace winrt;using namespace Windows::Devices::Enumeration;
int wmain(){init_apartment();wchar_t folder[MAX_PATH]{},target[32]{};GetEnvironmentVariableW(L"LOCALAPPDATA",folder,MAX_PATH);std::wstring ini=std::wstring(folder)+L"\\IslandMagicMouse\\settings.ini";GetPrivateProfileStringW(L"Mouse",L"Address",L"0",target,32,ini.c_str());auto address=wcstoull(target,nullptr,16);BLUETOOTH_FIND_RADIO_PARAMS p{sizeof(p)};HANDLE radio=nullptr;auto found=BluetoothFindFirstRadio(&p,&radio);if(!found)return 1;int result=1;do{BLUETOOTH_RADIO_INFO info{sizeof(info)};if(BluetoothGetRadioInfo(radio,&info)==ERROR_SUCCESS){wchar_t id[128];swprintf_s(id,L"Bluetooth#Bluetooth%012llx-%012llx",info.address.ullLong,address);auto start=GetTickCount64();try{auto op=DeviceInformation::CreateFromIdAsync(id,{L"System.Devices.Aep.DeviceAddress"},DeviceInformationKind::AssociationEndpoint);while(op.Status()==Windows::Foundation::AsyncStatus::Started&&GetTickCount64()-start<10000)Sleep(50);if(op.Status()==Windows::Foundation::AsyncStatus::Completed){auto item=op.GetResults();if(item){printf("direct_endpoint=1 elapsed_ms=%llu canPair=%d paired=%d kind=%u\n",GetTickCount64()-start,item.Pairing().CanPair(),item.Pairing().IsPaired(),unsigned(item.Kind()));result=0;}}else{op.Cancel();printf("direct_endpoint_timeout elapsed_ms=%llu\n",GetTickCount64()-start);}}catch(hresult_error const&e){printf("direct_endpoint_error=%08lx elapsed_ms=%llu\n",unsigned long(e.code().value),GetTickCount64()-start);}}CloseHandle(radio);radio=nullptr;if(!result)break;}while(BluetoothFindNextRadio(found,&radio));BluetoothFindRadioClose(found);return result;}
