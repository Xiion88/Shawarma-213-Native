// Optional WavePOS-55 D525 bridge. APIs verified against Nexa's 2011
// Cash Drawer sample; does not install drivers or change Windows security.
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include "password.hpp"
std::string shaFile(const std::wstring& p){
 HANDLE h=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return "";
 LARGE_INTEGER n{};if(!GetFileSizeEx(h,&n)||n.QuadPart<=0||n.QuadPart>2000000){CloseHandle(h);return "";}std::vector<unsigned char> b((size_t)n.QuadPart);DWORD nr=0;bool ok=ReadFile(h,b.data(),(DWORD)b.size(),&nr,nullptr)&&nr==b.size();CloseHandle(h);if(!ok)return "";
 BCRYPT_ALG_HANDLE a=nullptr;BCRYPT_HASH_HANDLE hh=nullptr;DWORD obj=0,got=0;if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,0)!=0)return "";
 if(BCryptGetProperty(a,BCRYPT_OBJECT_LENGTH,(PUCHAR)&obj,sizeof(obj),&got,0)!=0){BCryptCloseAlgorithmProvider(a,0);return "";}std::vector<unsigned char> o(obj),out(32);
 bool pass=BCryptCreateHash(a,&hh,o.data(),obj,nullptr,0,0)==0&&BCryptHashData(hh,b.data(),(ULONG)b.size(),0)==0&&BCryptFinishHash(hh,out.data(),32,0)==0;
 if(hh)BCryptDestroyHash(hh);BCryptCloseAlgorithmProvider(a,0);return pass?pos::hex(out.data(),out.size()):"";
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
 int argc=0;auto av=CommandLineToArgvW(GetCommandLineW(),&argc);if(!av||argc!=3){if(av)LocalFree(av);return 2;}std::wstring path=av[1],ch=av[2];LocalFree(av);if(ch!=L"1"&&ch!=L"2")return 2;
 // Pin official vendor sample and both accompanying driver files. No unverified library loaded.
 auto dir=path.substr(0,path.find_last_of(L"\\/"));
 if(shaFile(path)!="efef439cb7a246190ce963ae6252efb05d0b02bed427a1faa23996a028a71a5a")return 4;
 if(shaFile(dir+L"\\BS_I2cIo.sys")!="510e1f874aa92613807eab7cba0860bd79641d4ba4b07192142cacfa9581db02")return 4;
 if(shaFile(dir+L"\\BS_I2c64.sys")!="42e170a7ab1d2c160d60abfc906872f9cfd0c2ee169ed76f6acb3f83b3eeefdb")return 4;
 SetCurrentDirectoryW(dir.c_str());auto dll=LoadLibraryExW(path.c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);if(!dll)return 3;
 using Fn=int (__stdcall*)(int);auto get=(Fn)GetProcAddress(dll,"GetIOStatus"),set=(Fn)GetProcAddress(dll,"SetIOStatus");if(!get||!set){FreeLibrary(dll);return 3;}
 int c=ch==L"1"?1:2;int state=get(c);if(state==1){FreeLibrary(dll);return 0;}if(state!=0){FreeLibrary(dll);return 3;}int r=set(c);if(r==-1){FreeLibrary(dll);return 3;}
 for(int i=0;i<12;i++){Sleep(100);if(get(c)==1){FreeLibrary(dll);return 0;}}FreeLibrary(dll);return 5;
}
