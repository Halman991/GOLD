#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdlib>
#include <sddl.h>
#include <urlmon.h>

namespace fs = std::filesystem;

static const wchar_t* CLASS_NAME = L"GOLDSetupWizard";
static const int ID_BACK=101, ID_NEXT=102, ID_CANCEL=103, ID_BROWSE=104, ID_UPDATE=105, ID_UNINSTALL=106;
static const int ID_PATH=201, ID_ASSOC_G=202, ID_ASSOC_TEST=203, ID_SCOPE_USER=204, ID_SCOPE_ALL=205, ID_SCOPE_CUSTOM=206;
static HWND g_window=nullptr, g_path=nullptr, g_status=nullptr;
static HFONT g_font=nullptr, g_titleFont=nullptr;
static int g_page=0;
static bool g_assocG=true, g_assocTest=true, g_allUsers=false, g_customLocation=false;
static std::wstring g_installDir;
static std::wstring g_error;
static bool g_existing=false;
static bool g_existingAllUsers=false;

static std::wstring ExeDir() {
    wchar_t b[32768]; DWORD n=GetModuleFileNameW(nullptr,b,32768);
    return n ? fs::path(std::wstring(b,n)).parent_path().wstring() : L".";
}
static bool ReadRegString(HKEY root,const std::wstring& key,const wchar_t* name,std::wstring& value) {
    HKEY h; if(RegOpenKeyExW(root,key.c_str(),0,KEY_QUERY_VALUE,&h)!=ERROR_SUCCESS)return false;
    DWORD type=0,bytes=0; LONG q=RegQueryValueExW(h,name,nullptr,&type,nullptr,&bytes);
    if(q!=ERROR_SUCCESS || (type!=REG_SZ && type!=REG_EXPAND_SZ) || bytes<sizeof(wchar_t)){RegCloseKey(h);return false;}
    std::vector<wchar_t> b(bytes/sizeof(wchar_t)+1);
    q=RegQueryValueExW(h,name,nullptr,&type,(BYTE*)b.data(),&bytes);RegCloseKey(h);
    if(q!=ERROR_SUCCESS)return false; value=b.data(); return !value.empty();
}
static bool DetectOne(HKEY hive,bool allUsers,std::wstring& folder) {
    std::wstring command;
    if(!ReadRegString(hive,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\GOLD",L"UninstallString",command))return false;
    size_t first=command.find(L'"'), last=command.find(L'"',first==std::wstring::npos?0:first+1);
    std::wstring exe;
    if(first!=std::wstring::npos && last!=std::wstring::npos && last>first) exe=command.substr(first+1,last-first-1);
    else exe=command;
    if(exe.empty())return false;
    folder=fs::path(exe).parent_path().wstring();
    if(folder.empty() || !fs::exists(fs::path(folder)/L"uninstall.exe"))return false;
    g_existingAllUsers=allUsers;g_allUsers=allUsers;g_installDir=folder;g_existing=true;return true;
}
static void DetectInstalled() {
    g_existing=false;g_existingAllUsers=false;
    std::wstring folder;
    if(DetectOne(HKEY_LOCAL_MACHINE,true,folder))return;
    DetectOne(HKEY_CURRENT_USER,false,folder);
}
static bool DownloadFile(const std::wstring& name,const fs::path& destination) {
    const std::wstring url=L"https://raw.githubusercontent.com/Halman991/GOLD/main/bin/"+name;
    HRESULT hr=URLDownloadToFileW(nullptr,url.c_str(),destination.c_str(),0,nullptr);
    return SUCCEEDED(hr) && fs::exists(destination) && fs::file_size(destination)>0;
}
static bool DownloadPayload(const fs::path& directory) {
    std::error_code ec;fs::create_directories(directory,ec);if(ec)return false;
    const wchar_t* files[]={L"gold.exe",L"uninstall.exe",L"gold.ico",L"goldtest.ico"};
    for(const wchar_t* file:files) {
        if(!DownloadFile(file,directory/file)){g_error=L"Could not download "+std::wstring(file)+L" from the GOLD GitHub repository. Check your internet connection and try again.";return false;}
    }
    return true;
}
static bool WriteTextFile(const fs::path& path,const wchar_t* content) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD bytes=0;BOOL ok=WriteFile(h,content,(DWORD)(wcslen(content)*sizeof(wchar_t)),&bytes,nullptr);CloseHandle(h);
    return ok!=FALSE;
}
static std::wstring DefaultInstallDir() {
    if(g_allUsers) {
        wchar_t p[MAX_PATH];
        if(SHGetFolderPathW(nullptr,CSIDL_PROGRAM_FILES,nullptr,SHGFP_TYPE_CURRENT,p)==S_OK)
            return std::wstring(p)+L"\\GOLD";
    }
    wchar_t* p=nullptr; size_t n=0;
    if (_wdupenv_s(&p,&n,L"LOCALAPPDATA")==0 && p) {
        std::wstring s=p; free(p); return s+L"\\Programs\\GOLD";
    }
    return L"C:\\GOLD";
}
static HWND AddControl(DWORD ex,const wchar_t* cls,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0) {
    HWND c=CreateWindowExW(ex,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,g_window,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    if(g_font) SendMessageW(c,WM_SETFONT,(WPARAM)g_font,TRUE);
    return c;
}
static void AddLabel(const wchar_t* text,int x,int y,int w,int h) {
    AddControl(0,L"STATIC",text,SS_LEFT,x,y,w,h);
}
static void ClearPage() {
    EnumChildWindows(g_window,[](HWND h,LPARAM)->BOOL{DestroyWindow(h);return TRUE;},0);
    g_path=nullptr;g_status=nullptr;
}
static void SetButtons() {
    if(g_page==5) {
        AddControl(0,L"BUTTON",L"Update",BS_DEFPUSHBUTTON,390,390,110,32,ID_UPDATE);
        AddControl(0,L"BUTTON",L"Uninstall",BS_PUSHBUTTON,510,390,110,32,ID_UNINSTALL);
        AddControl(0,L"BUTTON",L"Cancel",BS_PUSHBUTTON,270,390,105,32,ID_CANCEL);
        return;
    }
    AddControl(0,L"BUTTON",L"< Back",BS_PUSHBUTTON,340,390,90,32,ID_BACK);
    AddControl(0,L"BUTTON",g_page==3?L"Install":(g_page>=4?L"Finish":L"Next >"),BS_DEFPUSHBUTTON,440,390,110,32,ID_NEXT);
    if(g_page<4) AddControl(0,L"BUTTON",L"Cancel",BS_PUSHBUTTON,560,390,90,32,ID_CANCEL);
}
static void RenderPage() {
    ClearPage();
    HWND heading=AddControl(0,L"STATIC",L"GOLD Setup",SS_LEFT,28,20,600,36); if(g_titleFont) SendMessageW(heading,WM_SETFONT,(WPARAM)g_titleFont,TRUE);
    AddLabel(L"Native tools for the GOLD programming language",30,57,600,24);
    AddControl(0,L"STATIC",L"",SS_ETCHEDHORZ,28,91,620,2);

    if(g_page==0) {
        AddLabel(L"Welcome to GOLD",30,120,600,30);
        AddLabel(L"This wizard will install the GOLD command-line runtime and register",30,165,600,24);
        AddLabel(L"the file types you choose. No compiler or extra runtime is needed",30,190,600,24);
        AddLabel(L"to use the installed version.",30,215,600,24);
        AddLabel(L"Click Next to choose where GOLD should be installed.",30,285,600,24);
    } else if(g_page==1) {
        AddLabel(L"Choose installation folder",30,110,600,28);
        AddControl(0,L"BUTTON",L"On this user only",BS_AUTORADIOBUTTON|WS_GROUP|WS_TABSTOP,42,148,560,26,ID_SCOPE_USER);
        AddControl(0,L"BUTTON",L"On every user",BS_AUTORADIOBUTTON|WS_TABSTOP,42,182,560,26,ID_SCOPE_ALL);
        AddControl(0,L"BUTTON",L"Custom location",BS_AUTORADIOBUTTON|WS_TABSTOP,42,216,560,26,ID_SCOPE_CUSTOM);
        SendMessageW(GetDlgItem(g_window,ID_SCOPE_USER),BM_SETCHECK,(!g_allUsers&&!g_customLocation)?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(GetDlgItem(g_window,ID_SCOPE_ALL),BM_SETCHECK,g_allUsers?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(GetDlgItem(g_window,ID_SCOPE_CUSTOM),BM_SETCHECK,g_customLocation?BST_CHECKED:BST_UNCHECKED,0);
        AddLabel(L"Installation path:",30,260,600,22);
        g_path=AddControl(WS_EX_CLIENTEDGE,L"EDIT",g_installDir.c_str(),ES_AUTOHSCROLL|WS_TABSTOP,30,287,500,28,ID_PATH);
        AddControl(0,L"BUTTON",L"Browse...",BS_PUSHBUTTON|WS_TABSTOP,540,286,105,30,ID_BROWSE);
        AddLabel(L"User-only and all-user choices use their standard Windows folders.",30,330,620,22);
        AddLabel(L"Custom location lets you choose any folder.",30,353,620,22);
    } else if(g_page==2) {
        AddLabel(L"File associations",30,115,600,28);
        AddLabel(L"Choose which file types should use GOLD's custom icons.",30,155,600,22);
        AddControl(0,L"BUTTON",L"GOLD source files (*.g)",BS_AUTOCHECKBOX|WS_TABSTOP,42,196,520,28,ID_ASSOC_G);
        SendMessageW(GetDlgItem(g_window,ID_ASSOC_G),BM_SETCHECK,g_assocG?BST_CHECKED:BST_UNCHECKED,0);
        AddControl(0,L"BUTTON",L"GOLD test files (*.g.test)",BS_AUTOCHECKBOX|WS_TABSTOP,42,236,520,28,ID_ASSOC_TEST);
        SendMessageW(GetDlgItem(g_window,ID_ASSOC_TEST),BM_SETCHECK,g_assocTest?BST_CHECKED:BST_UNCHECKED,0);
        AddLabel(L"Windows treats .g.test as the .test extension. Its icon setting",30,292,600,22);
        AddLabel(L"therefore also applies to other .test files on this account.",30,315,600,22);
    } else if(g_page==3) {
        AddLabel(L"Ready to install GOLD",30,120,600,28);
        AddLabel(L"Installation folder:",30,170,600,22);
        AddLabel(g_installDir.c_str(),48,198,590,25);
        AddLabel(g_allUsers?L"File associations and PATH will be registered for all users.":L"File associations and PATH will be registered for your Windows user.",30,245,600,22);
        AddLabel(L"Click Install to copy the runtime, icons, and register GOLD.",30,280,600,22);
    } else if(g_page==5) {
        AddLabel(L"GOLD is already installed",30,120,600,32);
        AddLabel(g_existingAllUsers?L"Detected installation: On every user":L"Detected installation: On this user only",30,170,600,24);
        AddLabel(L"Installation folder:",30,210,600,22);
        AddLabel(g_installDir.c_str(),48,238,590,25);
        AddLabel(L"Choose Update to download the latest runtime and icons from GitHub.",30,290,620,24);
        AddLabel(L"Choose Uninstall to remove this GOLD installation.",30,320,620,24);
    } else {
        AddLabel(L"GOLD was installed successfully!",30,125,600,32);
        AddLabel(L"The GOLD runtime and icons are now installed.",30,180,600,24);
        AddLabel(L"Open a new Command Prompt and try:",30,225,600,24);
        AddLabel(L"gold version",50,260,300,26);
        AddLabel(L"gold Test",50,290,300,26);
        AddLabel(L"You can now close this wizard.",30,335,600,22);
        AddLabel(L"Windows may require selecting GOLD in Default Apps for .g and .test.",30,358,620,22);
    }
    SetButtons();
    if(g_page==0) EnableWindow(GetDlgItem(g_window,ID_BACK),FALSE);
    if(g_page>=4) { EnableWindow(GetDlgItem(g_window,ID_BACK),FALSE); SetWindowTextW(GetDlgItem(g_window,ID_NEXT),L"Finish"); }
}
static bool SetRegString(HKEY root,const std::wstring& key,const wchar_t* name,const std::wstring& value) {
    HKEY h; if(RegCreateKeyExW(root,key.c_str(),0,nullptr,0,KEY_SET_VALUE,nullptr,&h,nullptr)!=ERROR_SUCCESS)return false;
    LONG r=RegSetValueExW(h,name,0,REG_SZ,(const BYTE*)value.c_str(),(DWORD)((value.size()+1)*sizeof(wchar_t)));
    RegCloseKey(h);return r==ERROR_SUCCESS;
}
static bool RegisterProg(HKEY root,const std::wstring& ext,const std::wstring& prog,const std::wstring& description,const std::wstring& icon,const std::wstring& command) {
    std::wstring base=L"Software\\Classes\\";
    if(!SetRegString(root,base+ext,nullptr,prog))return false;
    if(!SetRegString(root,base+ext+L"\\DefaultIcon",nullptr,icon+L",0"))return false;
    if(!SetRegString(root,base+ext+L"\\OpenWithProgids",prog.c_str(),L""))return false;
    if(!SetRegString(root,base+prog,nullptr,description))return false;
    if(!SetRegString(root,base+prog+L"\\DefaultIcon",nullptr,icon+L",0"))return false;
    if(!SetRegString(root,base+prog+L"\\shell\\open\\command",nullptr,command))return false;
    return true;
}
static bool RegisterCapabilities(HKEY root,const std::wstring& bin) {
    const std::wstring base=L"Software\\GOLD\\Capabilities";
    if(!SetRegString(root,base,L"ApplicationName",L"GOLD Programming Language"))return false;
    if(!SetRegString(root,base,L"ApplicationDescription",L"GOLD source and test files"))return false;
    if(!SetRegString(root,base+L"\\FileAssociations",L".g",L"GOLD.Source"))return false;
    if(!SetRegString(root,base+L"\\FileAssociations",L".test",L"GOLD.TestFile"))return false;
    if(!SetRegString(root,L"Software\\RegisteredApplications",L"GOLD",base))return false;
    // Register the executable as an Open With candidate as well.
    std::wstring app=L"Software\\Classes\\Applications\\gold.exe";
    if(!SetRegString(root,app+L"\\DefaultIcon",nullptr,(bin+L"\\gold.ico")+L",0"))return false;
    if(!SetRegString(root,app+L"\\SupportedTypes",L".g",L""))return false;
    if(!SetRegString(root,app+L"\\SupportedTypes",L".test",L""))return false;
    std::wstring openCommand=L"\"" + bin + L"\\gold.exe\" run \"%1\"";
    if(!SetRegString(root,app+L"\\shell\\open\\command",nullptr,openCommand))return false;
    return true;
}
static bool AddToPath(bool machine,const std::wstring& dir) {
    HKEY root=machine?HKEY_LOCAL_MACHINE:HKEY_CURRENT_USER;
    const wchar_t* key=machine?L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment":L"Environment";
    HKEY h; if(RegOpenKeyExW(root,key,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&h)!=ERROR_SUCCESS) {
        if(RegCreateKeyExW(root,key,0,nullptr,0,KEY_SET_VALUE,nullptr,&h,nullptr)!=ERROR_SUCCESS)return false;
    }
    DWORD type=0,bytes=0;RegQueryValueExW(h,L"Path",nullptr,&type,nullptr,&bytes);
    std::wstring path;
    if(bytes && (type==REG_SZ||type==REG_EXPAND_SZ)) {
        std::vector<wchar_t> b(bytes/sizeof(wchar_t)+1);RegQueryValueExW(h,L"Path",nullptr,&type,(BYTE*)b.data(),&bytes);path=b.data();
    }
    bool found=false;size_t pos=0;
    while(pos<=path.size()){size_t e=path.find(L';',pos);if(e==std::wstring::npos)e=path.size();if(_wcsicmp(path.substr(pos,e-pos).c_str(),dir.c_str())==0)found=true;if(e==path.size())break;pos=e+1;}
    if(!found){if(!path.empty()&&path.back()!=L';')path+=L';';path+=dir;}
    LONG r=RegSetValueExW(h,L"Path",0,REG_EXPAND_SZ,(const BYTE*)path.c_str(),(DWORD)((path.size()+1)*sizeof(wchar_t)));
    RegCloseKey(h);return r==ERROR_SUCCESS;
}
static bool IsElevated() {
    BOOL elevated=FALSE;HANDLE token=nullptr;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return false;
    TOKEN_ELEVATION info{};DWORD size=0;
    BOOL ok=GetTokenInformation(token,TokenElevation,&info,sizeof(info),&size);
    CloseHandle(token);return ok&&info.TokenIsElevated;
}
static bool RelaunchElevated(const wchar_t* parameters=L"--all-users") {
    std::wstring exe=ExeDir()+L"\\goldsetup.exe";
    SHELLEXECUTEINFOW sei{};sei.cbSize=sizeof(sei);sei.fMask=SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb=L"runas";sei.lpFile=exe.c_str();sei.lpParameters=parameters;
    sei.nShow=SW_SHOWNORMAL;
    if(!ShellExecuteExW(&sei))return false;
    if(sei.hProcess)CloseHandle(sei.hProcess);
    return true;
}
static bool UpdateExisting() {
    fs::path temp=fs::temp_directory_path()/L"GOLD-update-payload";
    if(!DownloadPayload(temp))return false;
    fs::path bin=fs::path(g_installDir)/L"bin";
    std::error_code ec;fs::create_directories(bin,ec);if(ec){g_error=L"Could not access the GOLD installation folder.";return false;}
    const wchar_t* files[]={L"gold.exe",L"gold.ico",L"goldtest.ico"};
    for(const wchar_t* file:files) {
        if(!CopyFileW((temp/file).c_str(),(bin/file).c_str(),FALSE)){g_error=L"Could not update "+std::wstring(file)+L". Close programs using GOLD and try again.";return false;}
    }
    if(!CopyFileW((temp/L"uninstall.exe").c_str(),(fs::path(g_installDir)/L"uninstall.exe").c_str(),FALSE)){g_error=L"Could not update uninstall.exe.";return false;}
    SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);
    return true;
}
static bool Install() {
    fs::path payload=fs::temp_directory_path()/L"GOLD-install-payload";
    if(!DownloadPayload(payload))return false;
    std::wstring src=payload.wstring();
    fs::path root(g_installDir), bin=root/L"bin";
    std::error_code ec;fs::create_directories(bin,ec);if(ec){g_error=L"Could not create the installation folder.";return false;}
    auto copy=[&](const fs::path& a,const fs::path& b)->bool{
        if(!fs::exists(a)){g_error=L"Required installer file is missing: "+a.wstring();return false;}
        fs::copy_file(a,b,fs::copy_options::overwrite_existing,ec);
        if(ec){g_error=L"Could not copy: "+a.filename().wstring();return false;}return true;
    };
    if(!copy(fs::path(src)/L"gold.exe",bin/L"gold.exe"))return false;
    if(!copy(fs::path(src)/L"gold.ico",bin/L"gold.ico"))return false;
    if(!copy(fs::path(src)/L"goldtest.ico",bin/L"goldtest.ico"))return false;
    if(!copy(fs::path(src)/L"uninstall.exe",root/L"uninstall.exe"))return false;
    if(!WriteTextFile(root/L"gold.cmd",L"@echo off\r\n\"%~dp0bin\\gold.exe\" %*\r\n")){g_error=L"Could not create gold.cmd.";return false;}
    if(!WriteTextFile(root/L"gpkg.cmd",L"@echo off\r\n\"%~dp0bin\\gold.exe\" gpkg %*\r\n")){g_error=L"Could not create gpkg.cmd.";return false;}

    // The command wrappers are installed at the root, so PATH must contain that folder.
    if(!AddToPath(g_allUsers,root.wstring())) {
        g_error=L"Could not update the Windows PATH.";
        return false;
    }

    std::wstring exe=(bin/L"gold.exe").wstring();
    HKEY assocRoot=g_allUsers?HKEY_LOCAL_MACHINE:HKEY_CURRENT_USER;
    if(g_assocG && !RegisterProg(assocRoot,L".g",L"GOLD.Source",L"GOLD Source File",(bin/L"gold.ico").wstring(),L"\""+exe+L"\" run \"%1\"")) {
        g_error=L"Could not register the .g file association.";return false;
    }
    if(g_assocTest && !RegisterProg(assocRoot,L".test",L"GOLD.TestFile",L"GOLD Test File",(bin/L"goldtest.ico").wstring(),L"\""+exe+L"\" Test \"%1\"")) {
        g_error=L"Could not register the .test file association.";return false;
    }
    if(!RegisterCapabilities(assocRoot,bin.wstring())) { g_error=L"Could not register GOLD in Windows Default Apps."; return false; }
    HKEY uninstallKey; HKEY uninstallHive=g_allUsers?HKEY_LOCAL_MACHINE:HKEY_CURRENT_USER;
    if(RegCreateKeyExW(uninstallHive,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\GOLD",0,nullptr,0,KEY_SET_VALUE,nullptr,&uninstallKey,nullptr)==ERROR_SUCCESS) {
        std::wstring uninstallCommand=std::wstring(1,L'\"')+(root/L"uninstall.exe").wstring()+std::wstring(1,L'\"');
        RegSetValueExW(uninstallKey,L"DisplayName",0,REG_SZ,(const BYTE*)L"GOLD Programming Language",(DWORD)(sizeof(L"GOLD Programming Language")));
        RegSetValueExW(uninstallKey,L"DisplayVersion",0,REG_SZ,(const BYTE*)L"0.2.0-dev",(DWORD)(sizeof(L"0.2.0-dev")));
        RegSetValueExW(uninstallKey,L"UninstallString",0,REG_SZ,(const BYTE*)uninstallCommand.c_str(),(DWORD)((uninstallCommand.size()+1)*sizeof(wchar_t)));
        DWORD scope=g_allUsers?1:0;RegSetValueExW(uninstallKey,L"AllUsers",0,REG_DWORD,(const BYTE*)&scope,sizeof(scope));
        RegCloseKey(uninstallKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)L"Environment",SMTO_ABORTIFHUNG,3000,nullptr);
    SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);
    return true;
}
static void Browse() {
    BROWSEINFOW bi{};bi.hwndOwner=g_window;bi.lpszTitle=L"Choose the GOLD installation folder";bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&bi);if(!pid)return;
    wchar_t path[MAX_PATH];if(SHGetPathFromIDListW(pid,path)){g_installDir=path;SetWindowTextW(g_path,g_installDir.c_str());}
    CoTaskMemFree(pid);
}
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    switch(m) {
    case WM_CREATE: {
        g_window=h;DetectInstalled();if(g_existing)g_page=5;g_font=CreateFontW(18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        g_titleFont=CreateFontW(25,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        std::wstring icon=ExeDir()+L"\\gold.ico";HICON hi=(HICON)LoadImageW(nullptr,icon.c_str(),IMAGE_ICON,32,32,LR_LOADFROMFILE);
        if(hi){SendMessageW(h,WM_SETICON,ICON_BIG,(LPARAM)hi);SendMessageW(h,WM_SETICON,ICON_SMALL,(LPARAM)hi);}
        RenderPage();return 0;
    }
    case WM_COMMAND:
        switch(LOWORD(w)) {
        case ID_CANCEL: DestroyWindow(h);return 0;
        case ID_UPDATE:
            if(g_existingAllUsers&&!IsElevated()) {
                if(!RelaunchElevated(L"--update-all-users")){MessageBoxW(h,L"Administrator approval was cancelled. GOLD was not updated.",L"GOLD Setup",MB_ICONWARNING);return 0;}
                DestroyWindow(h);return 0;
            }
            if(!UpdateExisting()){MessageBoxW(h,g_error.c_str(),L"GOLD Update Error",MB_ICONERROR);return 0;}
            MessageBoxW(h,L"GOLD has been updated successfully.",L"GOLD Setup",MB_OK|MB_ICONINFORMATION);DestroyWindow(h);return 0;
        case ID_UNINSTALL: {
            fs::path uninstaller=fs::path(g_installDir)/L"uninstall.exe";
            if(!fs::exists(uninstaller)){MessageBoxW(h,L"The GOLD uninstaller was not found.",L"GOLD Setup",MB_ICONERROR);return 0;}
            ShellExecuteW(h,L"open",uninstaller.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
            DestroyWindow(h);return 0;
        }
        case ID_BROWSE: Browse();return 0;
        case ID_SCOPE_USER:
            if(HIWORD(w)==BN_CLICKED){g_allUsers=false;g_customLocation=false;g_installDir=DefaultInstallDir();if(g_path)SetWindowTextW(g_path,g_installDir.c_str());}return 0;
        case ID_SCOPE_ALL:
            if(HIWORD(w)==BN_CLICKED){g_allUsers=true;g_customLocation=false;g_installDir=DefaultInstallDir();if(g_path)SetWindowTextW(g_path,g_installDir.c_str());}return 0;
        case ID_SCOPE_CUSTOM:
            if(HIWORD(w)==BN_CLICKED){g_allUsers=false;g_customLocation=true;}return 0;
        case ID_BACK:
            if(g_page>0&&g_page<3){if(g_page==1){g_allUsers=SendMessageW(GetDlgItem(h,ID_SCOPE_ALL),BM_GETCHECK,0,0)==BST_CHECKED;g_customLocation=SendMessageW(GetDlgItem(h,ID_SCOPE_CUSTOM),BM_GETCHECK,0,0)==BST_CHECKED;}if(g_page==2){g_assocG=SendMessageW(GetDlgItem(h,ID_ASSOC_G),BM_GETCHECK,0,0)==BST_CHECKED;g_assocTest=SendMessageW(GetDlgItem(h,ID_ASSOC_TEST),BM_GETCHECK,0,0)==BST_CHECKED;}g_page--;RenderPage();}return 0;
        case ID_NEXT:
            if(g_page==0){g_page=1;RenderPage();return 0;}
            if(g_page==1){wchar_t b[32768];GetWindowTextW(g_path,b,32768);g_installDir=b;g_allUsers=SendMessageW(GetDlgItem(h,ID_SCOPE_ALL),BM_GETCHECK,0,0)==BST_CHECKED;g_customLocation=SendMessageW(GetDlgItem(h,ID_SCOPE_CUSTOM),BM_GETCHECK,0,0)==BST_CHECKED;if(g_installDir.empty()){MessageBoxW(h,L"Choose an installation folder first.",L"GOLD Setup",MB_ICONWARNING);return 0;}if(g_allUsers&&!IsElevated()){if(!RelaunchElevated()){MessageBoxW(h,L"Administrator approval was cancelled or could not be requested.",L"GOLD Setup",MB_ICONWARNING);return 0;}DestroyWindow(h);return 0;}g_page=2;RenderPage();return 0;}
            if(g_page==2){g_assocG=SendMessageW(GetDlgItem(h,ID_ASSOC_G),BM_GETCHECK,0,0)==BST_CHECKED;g_assocTest=SendMessageW(GetDlgItem(h,ID_ASSOC_TEST),BM_GETCHECK,0,0)==BST_CHECKED;g_page=3;RenderPage();return 0;}
            if(g_page==3){if(!Install()){MessageBoxW(h,g_error.c_str(),L"GOLD Setup Error",MB_ICONERROR);return 0;}g_page=4;RenderPage();ShellExecuteW(nullptr,L"open",L"ms-settings:defaultapps",nullptr,nullptr,SW_SHOWNORMAL);return 0;}
            DestroyWindow(h);return 0;
        }
        break;
    case WM_CTLCOLORSTATIC: {
        HDC dc=(HDC)w;SetBkMode(dc,TRANSPARENT);return (LRESULT)GetStockObject(WHITE_BRUSH);
    }
    case WM_DESTROY:
        if(g_font)DeleteObject(g_font);if(g_titleFont)DeleteObject(g_titleFont);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR commandLine,int show) {
    // The elevated relaunch must retain the selected all-users scope.
    if(commandLine && wcsstr(commandLine,L"--all-users")) g_allUsers=true;
    if(commandLine && wcsstr(commandLine,L"--update-all-users")) g_allUsers=true;
    g_installDir=DefaultInstallDir();
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=WndProc;wc.hInstance=inst;wc.lpszClassName=CLASS_NAME;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);wc.style=CS_HREDRAW|CS_VREDRAW;
    RegisterClassExW(&wc);
    HWND h=CreateWindowExW(0,CLASS_NAME,L"GOLD Setup",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,700,490,nullptr,nullptr,inst,nullptr);
    if(!h)return 1;ShowWindow(h,show);UpdateWindow(h);
    MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return (int)msg.wParam;
}