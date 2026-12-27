#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <objidl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include <map>
#include <cstdint>
using std::wstring; using std::string; typedef std::vector<uint8_t> Bytes;
static HWND W,ed[5],date,lst,pic;static HFONT font;static wstring bannerPath;
static std::map<wstring,wstring> files; // имя в архиве -> путь
static Gdiplus::Image* img;
static Gdiplus::Image* logo;static HBRUSH bgB,fieldB;static DWORD dark,en;
struct Label{HWND h;const wchar_t*ru,*en;};static std::vector<Label> labels;
static const wchar_t* tr(const wchar_t*r,const wchar_t*e){return en?e:r;}
#define KEY L"Software\\SPPModdingTool"
static COLORREF bgC(){return dark?RGB(24,28,40):RGB(240,244,252);}
static COLORREF fieldC(){return dark?RGB(40,46,64):RGB(255,255,255);}
static COLORREF fgC(){return dark?RGB(235,238,248):RGB(20,30,55);}
static DWORD load(const wchar_t*n){DWORD v=0,s=4;RegGetValue(HKEY_CURRENT_USER,KEY,n,RRF_RT_REG_DWORD,0,&v,&s);return v!=0;}
static void save(const wchar_t*n,DWORD v){RegSetKeyValue(HKEY_CURRENT_USER,KEY,n,REG_DWORD,&v,4);}
#define VERSION L"1.0"
static std::vector<HWND> modPage,setPage,aboutPage;
static void page(int n){for(HWND h:modPage)ShowWindow(h,n==0?SW_SHOW:SW_HIDE);for(HWND h:setPage)ShowWindow(h,n==1?SW_SHOW:SW_HIDE);for(HWND h:aboutPage)ShowWindow(h,n==2?SW_SHOW:SW_HIDE);InvalidateRect(W,0,TRUE);}
static void apply(){
 DeleteObject(bgB);DeleteObject(fieldB);bgB=CreateSolidBrush(bgC());fieldB=CreateSolidBrush(fieldC());
 BOOL d=dark;DwmSetWindowAttribute(W,20,&d,sizeof d);
 for(auto&l:labels){SetWindowText(l.h,tr(l.ru,l.en));}
 for(HWND c=GetWindow(W,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SetWindowTheme(c,dark?L"DarkMode_Explorer":L"Explorer",0);
 RedrawWindow(W,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);}

static string u8(const wstring&s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),0,0,0,0);string r(n,0);WideCharToMultiByte(CP_UTF8,0,s.data(),s.size(),&r[0],n,0,0);return r;}
static wstring text(HWND h){int n=GetWindowTextLength(h);wstring s(n+1,0);GetWindowText(h,&s[0],n+1);s.resize(n);size_t a=s.find_first_not_of(L" \r\n\t"),b=s.find_last_not_of(L" \r\n\t");return a==wstring::npos?L"":s.substr(a,b-a+1);}
static void msg(const wstring&s){MessageBox(W,s.c_str(),L"Modding Tool",MB_ICONINFORMATION);}
static bool readFile(const wstring&p,Bytes&out){HANDLE h=CreateFile(p.c_str(),GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(h==INVALID_HANDLE_VALUE)return false;LARGE_INTEGER sz;DWORD got=0;bool ok=GetFileSizeEx(h,&sz)&&sz.QuadPart<(1LL<<29);if(ok){out.resize(sz.QuadPart);ok=ReadFile(h,out.data(),out.size(),&got,0)&&got==out.size();}CloseHandle(h);return ok;}

static uint32_t crc(const Bytes&d){uint32_t c=~0u;for(uint8_t x:d){c^=x;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^(c>>1):c>>1;}return ~c;}
static void put(Bytes&b,uint32_t v,int n){while(n--){b.push_back(v&255);v>>=8;}}
struct Zip{Bytes body,dir;int count=0;
 void add(const wstring&name,const Bytes&d){string n=u8(name);uint32_t off=body.size(),c=crc(d);
  auto common=[&](Bytes&b){put(b,20,2);put(b,0x800,2);put(b,0,2);put(b,0,2);put(b,33,2);put(b,c,4);put(b,d.size(),4);put(b,d.size(),4);put(b,n.size(),2);put(b,0,2);};
  put(body,0x04034b50,4);common(body);body.insert(body.end(),n.begin(),n.end());body.insert(body.end(),d.begin(),d.end());
  put(dir,0x02014b50,4);put(dir,20,2);common(dir);put(dir,0,2);put(dir,0,2);put(dir,0,2);put(dir,0,4);put(dir,off,4);dir.insert(dir.end(),n.begin(),n.end());count++;}
 Bytes finish(){Bytes r=body;r.insert(r.end(),dir.begin(),dir.end());put(r,0x06054b50,4);put(r,0,4);put(r,count,2);put(r,count,2);put(r,dir.size(),4);put(r,body.size(),4);put(r,0,2);return r;}};

static bool toPng(Bytes&out){CLSID png;CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}",&png);IStream*s=0;if(CreateStreamOnHGlobal(0,TRUE,&s))return false;bool ok=img->Save(s,&png,0)==Gdiplus::Ok;if(ok){STATSTG st;s->Stat(&st,STATFLAG_NONAME);out.resize(st.cbSize.QuadPart);LARGE_INTEGER z={};s->Seek(z,STREAM_SEEK_SET,0);ULONG got;s->Read(out.data(),out.size(),&got);ok=got==out.size();}s->Release();return ok;}

static wstring pick(bool save,const wchar_t*filter,const wstring&def=L""){static wchar_t buf[32768];lstrcpyn(buf,def.c_str(),32768);OPENFILENAME o={sizeof o};o.hwndOwner=W;o.lpstrFilter=filter;o.lpstrFile=buf;o.nMaxFile=32768;o.lpstrDefExt=save?L"zip":0;o.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileName(&o):GetOpenFileName(&o))?buf:L"";}
static void addFile(const wstring&name,const wstring&path){if(!files.count(name))SendMessage(lst,LB_ADDSTRING,0,(LPARAM)name.c_str());files[name]=path;}
static void addFiles(){static wchar_t buf[65536];buf[0]=0;OPENFILENAME o={sizeof o};o.hwndOwner=W;o.lpstrFile=buf;o.nMaxFile=65536;o.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileName(&o)){if(CommDlgExtendedError())msg(tr(L"Выбрано слишком много файлов. Добавьте их папкой.",L"Too many files selected. Add them as a folder."));return;}
 wstring first=buf;wchar_t*p=buf+first.size()+1;
 if(!*p){addFile(first.substr(first.find_last_of(L'\\')+1),first);return;}
 for(;*p;p+=lstrlen(p)+1)addFile(p,first+L"\\"+p);}
static void walk(const wstring&dir,const wstring&rel){WIN32_FIND_DATA f;HANDLE h=FindFirstFile((dir+L"\\*").c_str(),&f);if(h==INVALID_HANDLE_VALUE)return;do{wstring n=f.cFileName;if(n==L"."||n==L".."||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)walk(dir+L"\\"+n,rel+n+L"/");else addFile(rel+n,dir+L"\\"+n);}while(FindNextFile(h,&f));FindClose(h);}
static void addFolder(){BROWSEINFO b={};b.hwndOwner=W;b.lpszTitle=tr(L"Папка с файлами мода",L"Folder with mod files");b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;PIDLIST_ABSOLUTE id=SHBrowseForFolder(&b);if(!id)return;wchar_t p[MAX_PATH];if(SHGetPathFromIDList(id,p)){wstring s=p;while(!s.empty()&&s.back()==L'\\')s.pop_back();walk(s,L"");}CoTaskMemFree(id);}

static wstring safe(wstring s){for(auto&c:s)if(c<32||wcschr(L"\\/:*?\"<>|",c))c=L'_';while(!s.empty()&&(s.back()==L'.'||s.back()==L' '))s.pop_back();return s;}
static string json(const wstring&w){string r="\"";for(unsigned char c:u8(w)){if(c=='"'||c=='\\'){r+='\\';r+=c;}else if(c=='\n')r+="\\n";else if(c=='\r'){}else if(c<32)r+=' ';else r+=c;}return r+"\"";}

static void build(){
 wstring name=text(ed[0]),desc=text(ed[1]),ver=text(ed[2]),author=text(ed[3]),assets=safe(text(ed[4]));
 SYSTEMTIME t;DateTime_GetSystemtime(date,&t);wchar_t d[16];wsprintf(d,L"%04d-%02d-%02d",t.wYear,t.wMonth,t.wDay);
 if(assets.size()>=4&&!lstrcmpi(assets.c_str()+assets.size()-4,L".zip"))assets.resize(assets.size()-4);
 if(!img||name.empty()||desc.empty()||ver.empty()||author.empty()||assets.empty()||files.empty()){msg(tr(L"Заполните все поля, выберите баннер и добавьте файлы мода.",L"Fill in all fields, choose a banner and add mod files."));return;}
 assets+=L".zip";
 Bytes banner;if(!toPng(banner)){msg(tr(L"Не удалось преобразовать баннер в PNG.",L"Could not convert the banner to PNG."));return;}
 Zip inner;uint64_t total=0;
 for(auto&f:files){Bytes data;if(!readFile(f.second,data)||(total+=data.size())>(1u<<29)||inner.count>=65000){msg(tr(L"Не удалось добавить файл (или мод больше 512 МБ):\n",L"Could not add the file (or the mod exceeds 512 MB):\n")+f.second);return;}inner.add(f.first,data);}
 string j="{\n  \"name\": "+json(name)+",\n  \"description\": "+json(desc)+",\n  \"version\": "+json(ver)+",\n  \"release_date\": "+json(d)+",\n  \"author\": "+json(author)+",\n  \"assets\": "+json(assets)+"\n}\n";
 Zip outer;outer.add(L"mod.json",Bytes(j.begin(),j.end()));outer.add(L"banner.png",banner);outer.add(assets,inner.finish());
 wstring out=pick(true,L"ZIP\0*.zip\0",safe(name)+L".zip");if(out.empty())return;
 Bytes z=outer.finish();HANDLE h=CreateFile(out.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);DWORD got=0;bool ok=h!=INVALID_HANDLE_VALUE&&WriteFile(h,z.data(),z.size(),&got,0)&&got==z.size();if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
 msg(ok?tr(L"Мод создан:\n",L"Mod created:\n")+out:tr(L"Не удалось сохранить файл.",L"Could not save the file."));}

static HWND mk(const wchar_t*cls,const wchar_t*t,DWORD style,int x,int y,int w,int h,int id=0){HWND c=CreateWindowEx(!lstrcmp(cls,L"EDIT")||!lstrcmp(cls,L"LISTBOX")?WS_EX_CLIENTEDGE:0,cls,t,WS_CHILD|WS_VISIBLE|style,x,y,w,h,W,(HMENU)(INT_PTR)id,0,0);SendMessage(c,WM_SETFONT,(WPARAM)font,1);return c;}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(m==WM_ERASEBKGND){RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,bgB);return 1;}
 if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX){bool f=m!=WM_CTLCOLORSTATIC;SetTextColor((HDC)w,fgC());SetBkColor((HDC)w,f?fieldC():bgC());return (LRESULT)(f?fieldB:bgB);}
 if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);if(logo){RECT r;GetClientRect(h,&r);int z=r.right*48/440,o=r.right*10/440;Gdiplus::Graphics g(dc);g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);g.DrawImage(logo,o,o,z,z);}EndPaint(h,&ps);return 0;}
 if(m==WM_DRAWITEM){auto d=(DRAWITEMSTRUCT*)l;RECT q=d->rcItem;
  FillRect(d->hDC,&q,bgB);if(img&&img->GetWidth()&&img->GetHeight()){double k=(double)q.right/img->GetWidth(),k2=(double)q.bottom/img->GetHeight();if(k2<k)k=k2;Gdiplus::Graphics g(d->hDC);g.DrawImage(img,0,0,int(img->GetWidth()*k),int(img->GetHeight()*k));}return 1;}
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED)switch(LOWORD(w)){
  case 1:{wstring p=pick(false,tr(L"Картинки\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0",L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0"));if(p.empty())break;auto*n=Gdiplus::Image::FromFile(p.c_str());if(!n||n->GetLastStatus()!=Gdiplus::Ok){delete n;msg(tr(L"Не удалось открыть картинку.",L"Could not open the image."));break;}delete img;img=n;InvalidateRect(pic,0,TRUE);break;}
  case 2:addFiles();break;case 3:addFolder();break;
  case 4:files.clear();SendMessage(lst,LB_RESETCONTENT,0,0);break;
  case 5:build();break;
  case 8:page(0);break;
  case 10:page(2);break;
  case 9:page(1);break;
  case 6:dark=!dark;save(L"dark",dark);apply();break;
  case 7:en=!en;save(L"en",en);apply();break;}
 return DefWindowProc(h,m,w,l);}

int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int show){
 SetProcessDPIAware();OleInitialize(0);INITCOMMONCONTROLSEX ic={sizeof ic,ICC_DATE_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
 Gdiplus::GdiplusStartupInput gi;ULONG_PTR tok;Gdiplus::GdiplusStartup(&tok,&gi,0);
 NONCLIENTMETRICS nm={sizeof nm};SystemParametersInfo(SPI_GETNONCLIENTMETRICS,sizeof nm,&nm,0);font=CreateFontIndirect(&nm.lfMessageFont);
 HDC dc=GetDC(0);double s=GetDeviceCaps(dc,LOGPIXELSY)/96.0;ReleaseDC(0,dc);
 WNDCLASS wc={};wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName=L"sppmt";wc.hCursor=LoadCursor(0,IDC_ARROW);wc.hIcon=LoadIcon(hi,MAKEINTRESOURCE(1));dark=load(L"dark");en=load(L"en");bgB=CreateSolidBrush(bgC());fieldB=CreateSolidBrush(fieldC());
 HRSRC res=FindResource(hi,MAKEINTRESOURCE(2),RT_RCDATA);DWORD ln=SizeofResource(hi,res);HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,ln);memcpy(GlobalLock(mem),LockResource(LoadResource(hi,res)),ln);GlobalUnlock(mem);IStream*ls=0;CreateStreamOnHGlobal(mem,TRUE,&ls);logo=Gdiplus::Image::FromStream(ls);RegisterClass(&wc);
 auto S=[&](int v){return int(v*s);};RECT r={0,0,S(440),S(610)};DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;AdjustWindowRect(&r,st,0);
 W=CreateWindow(L"sppmt",L"Sonic Pico Park Modding Tool",st,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,hi,0);
 auto C=[&](const wchar_t*c,const wchar_t*t,DWORD f,int x,int y,int w,int h,int id=0){y+=56-(y>=165?20:0)-(y>=550?35:0);if(h==110)h=90;if(h==125)h=90;return mk(c,t,f,S(x),S(y),S(w),S(h),id);};
 auto L=[&](HWND c,const wchar_t*r,const wchar_t*e){labels.push_back({c,r,e});};
 mk(L"STATIC",L"SPP Modding Tool",0,S(68),S(24),S(120),S(20));
 auto tab=[&](int x,int w,int id,const wchar_t*r,const wchar_t*e){HWND t=mk(L"BUTTON",L"",WS_TABSTOP|BS_AUTORADIOBUTTON|BS_PUSHLIKE|(id==8?WS_GROUP:0),S(x),S(20),S(w),S(28),id);L(t,r,e);return t;};
 SendMessage(tab(195,50,8,L"Мод",L"Mod"),BM_SETCHECK,BST_CHECKED,0);tab(248,80,9,L"Настройки",L"Settings");tab(331,99,10,L"О программе",L"About");
 HWND last=GetWindow(GetWindow(W,GW_CHILD),GW_HWNDLAST);
 L(C(L"BUTTON",L"",WS_TABSTOP,10,10,150,28,1),L"Выбрать баннер…",L"Choose banner…");pic=C(L"STATIC",L"",SS_OWNERDRAW,10,45,420,110);
 const wchar_t*ru[]={L"Название",L"Описание",L"Версия",L"Автор",L"Имя архива"},*eng[]={L"Name",L"Description",L"Version",L"Author",L"Archive name"};int ys[]={165,195,265,325,355};
 for(int i=0;i<5;i++){L(C(L"STATIC",L"",0,10,ys[i]+4,95,20),ru[i],eng[i]);ed[i]=C(L"EDIT",i==2?L"1.0.0":i==4?L"assets.zip":L"",WS_TABSTOP|(i==1?ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL:ES_AUTOHSCROLL),110,ys[i],320,i==1?62:24);}
 L(C(L"STATIC",L"",0,10,299,95,20),L"Дата выхода",L"Release date");date=C(DATETIMEPICK_CLASS,L"",WS_TABSTOP,110,295,320,24);DateTime_SetFormat(date,L"yyyy-MM-dd");
 L(C(L"BUTTON",L"",WS_TABSTOP,10,390,135,28,2),L"Добавить файлы…",L"Add files…");L(C(L"BUTTON",L"",WS_TABSTOP,152,390,135,28,3),L"Добавить папку…",L"Add folder…");L(C(L"BUTTON",L"",WS_TABSTOP,295,390,135,28,4),L"Очистить",L"Clear");
 lst=C(L"LISTBOX",L"",WS_VSCROLL|WS_HSCROLL|LBS_NOINTEGRALHEIGHT|LBS_NOSEL,10,425,420,125);SendMessage(lst,LB_SETHORIZONTALEXTENT,S(900),0);
 L(C(L"BUTTON",L"",WS_TABSTOP,10,560,420,40,5),L"Создать мод",L"Create mod");
 for(HWND c=GetWindow(last,GW_HWNDNEXT);c;c=GetWindow(c,GW_HWNDNEXT))modPage.push_back(c);
 auto P=[&](const wchar_t*cls,DWORD f,int x,int y,int w,int id,const wchar_t*r,const wchar_t*e){HWND c=mk(cls,L"",f,S(x),S(y),S(w),S(28),id);L(c,r,e);setPage.push_back(c);};
 P(L"STATIC",0,10,85,150,0,L"Тема",L"Theme");P(L"BUTTON",WS_TABSTOP|WS_GROUP,170,80,200,6,L"Сменить тему",L"Toggle theme");
 P(L"STATIC",0,10,125,150,0,L"Язык",L"Language");P(L"BUTTON",WS_TABSTOP,170,120,200,7,L"English",L"Русский");
 auto A=[&](int y,const wchar_t*r,const wchar_t*e){HWND c=mk(L"STATIC",L"",SS_CENTER,S(10),S(y),S(420),S(24));L(c,r,e);aboutPage.push_back(c);};
 A(90,L"Sonic Pico Park Modding Tool",L"Sonic Pico Park Modding Tool");
 A(125,L"Версия " VERSION,L"Version " VERSION);
 A(155,L"Автор: Aksely_",L"Author: Aksely_");
 auto D=[&](int y,int h,const wchar_t*r,const wchar_t*e){HWND c=mk(L"STATIC",L"",SS_CENTER,S(20),S(y),S(400),S(h));L(c,r,e);aboutPage.push_back(c);};
 D(200,100,L"Программа для создания модов Sonic Pico Park. Она собирает баннер, сведения о моде и ваши файлы в ZIP-архив, который можно импортировать в Sonic Pico Park Mod Manager.",
  L"A tool for making Sonic Pico Park mods. It packs a banner, mod details and your files into a ZIP archive that can be imported into Sonic Pico Park Mod Manager.");
 D(320,48,L"Программа создана с использованием ИИ (Claude от Anthropic).",L"This program was made with the help of AI (Claude by Anthropic).");
 page(0);
 apply();
 ShowWindow(W,show);MSG m;while(GetMessage(&m,0,0,0)>0)if(!IsDialogMessage(W,&m)){TranslateMessage(&m);DispatchMessage(&m);}
 delete img;delete logo;Gdiplus::GdiplusShutdown(tok);OleUninitialize();return 0;}
