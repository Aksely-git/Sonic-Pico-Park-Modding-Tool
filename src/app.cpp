#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <objidl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <winhttp.h>
#include "unity.h"
#include <string>
#include <vector>
#include <map>
#include <cstdint>
using std::wstring; using std::string; typedef std::vector<uint8_t> Bytes;
static HWND W,ed[5],date,lst,pic,gameLbl;static HFONT font;static wstring bannerPath;
static std::map<wstring,wstring> files; // имя в архиве -> путь
static Gdiplus::Image* img;
static Gdiplus::Image* logo;static HBRUSH bgB,fieldB;static DWORD dark,en;
struct Label{HWND h;const wchar_t*ru,*en;};static std::vector<Label> labels;
static const wchar_t* tr(const wchar_t*r,const wchar_t*e){return en?e:r;}
#define KEY L"Software\\SPPModdingTool"
// свои цвета (отдельно для светлой и тёмной темы); 0xFFFFFFFF = по умолчанию
static DWORD colors[2][4]={{~0u,~0u,~0u,~0u},{~0u,~0u,~0u,~0u}};
static const wchar_t*colorKeys[2][4]={{L"bg0",L"field0",L"text0",L"btn0"},{L"bg1",L"field1",L"text1",L"btn1"}};
static COLORREF color(int i,COLORREF def){DWORD c=colors[dark?1:0][i];return c==~0u?def:(COLORREF)c;}
static COLORREF bgC(){return color(0,dark?RGB(24,28,40):RGB(240,244,252));}
static COLORREF fieldC(){return color(1,dark?RGB(40,46,64):RGB(255,255,255));}
static COLORREF fgC(){return color(2,dark?RGB(235,238,248):RGB(20,30,55));}
static COLORREF btnC(){return color(3,dark?RGB(58,66,90):RGB(240,240,240));}
static void loadColors(){for(int t=0;t<2;t++)for(int i=0;i<4;i++){DWORD v,s=4;if(!RegGetValue(HKEY_CURRENT_USER,KEY,colorKeys[t][i],RRF_RT_REG_DWORD,0,&v,&s))colors[t][i]=v;}}
static DWORD load(const wchar_t*n){DWORD v=0,s=4;RegGetValue(HKEY_CURRENT_USER,KEY,n,RRF_RT_REG_DWORD,0,&v,&s);return v!=0;}
static void save(const wchar_t*n,DWORD v){RegSetKeyValue(HKEY_CURRENT_USER,KEY,n,REG_DWORD,&v,4);}
#define VERSION L"2.1"
static int curPage;
static std::vector<HWND> modPage,setPage,aboutPage,namePage,helpPage;
static void page(int n){curPage=n;for(HWND h:modPage)ShowWindow(h,n==0?SW_SHOW:SW_HIDE);for(HWND h:setPage)ShowWindow(h,n==1?SW_SHOW:SW_HIDE);for(HWND h:aboutPage)ShowWindow(h,n==2?SW_SHOW:SW_HIDE);for(HWND h:namePage)ShowWindow(h,n==3?SW_SHOW:SW_HIDE);for(HWND h:helpPage)ShowWindow(h,n==4?SW_SHOW:SW_HIDE);InvalidateRect(W,0,TRUE);}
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
static wstring gameDir;static TexMap textures;
static std::map<std::pair<wstring,wstring>,wstring> names;static HWND status;static HWND cbId,cbLang,edName,lstN,info;static Gdiplus::Image* prev;
static void scanGame(){textures.clear();charNames.clear();if(gameDir.empty())return;wstring dir=gameDir+L"\\sonic_pico_park_Data\\";WIN32_FIND_DATA f;HANDLE h=FindFirstFile((dir+L"*.assets").c_str(),&f);if(h==INVALID_HANDLE_VALUE)return;do{Bytes d;if(readFile(dir+f.cFileName,d))parseAssets(d,textures);}while(FindNextFile(h,&f));FindClose(h);}
// пустая строка: проблем нет
static wstring problem(const wstring&name,const wstring&path){
 wstring base=name.substr(name.find_last_of(L'/')+1);
 if(base.size()<5||lstrcmpi(base.c_str()+base.size()-4,L".png"))return tr(L"не PNG, менеджер пропустит",L"not a PNG, the manager skips it");
 for(auto&f:files)if(f.first!=name&&!lstrcmpi(f.first.substr(f.first.find_last_of(L'/')+1).c_str(),base.c_str()))return tr(L"есть файл с таким же именем",L"another file has the same name");
 if(textures.empty())return L"";
 auto it=textures.find(lowerA(u8(base.substr(0,base.size()-4))));
 if(it==textures.end())return tr(L"нет такой текстуры в игре",L"no such texture in the game");
 Bytes d;int w=0,h=0;if(!readFile(path,d)||!pngSize(d,w,h))return tr(L"повреждённый PNG",L"broken PNG");
 if(w!=it->second.first||h!=it->second.second){wchar_t b[96];wsprintf(b,tr(L"размер %dx%d, нужно %dx%d",L"size %dx%d, expected %dx%d"),w,h,it->second.first,it->second.second);return b;}
 return L"";}
static void refresh(){SendMessage(lst,WM_SETREDRAW,FALSE,0);SendMessage(lst,LB_RESETCONTENT,0,0);
 for(auto&f:files){wstring e=problem(f.first,f.second),s=e.empty()?(textures.empty()?f.first:L"✓ "+f.first):L"✗ "+f.first+L" — "+e;SendMessage(lst,LB_ADDSTRING,0,(LPARAM)s.c_str());}
 if(status){int bad=0;for(auto&f:files)if(!problem(f.first,f.second).empty())bad++;
  wstring st=files.empty()?wstring(tr(L"Перетащите PNG-файлы или папку прямо в окно.",L"Drag PNG files or a folder into the window.")):tr(L"Файлов: ",L"Files: ")+std::to_wstring(files.size())+tr(L"   Проблем: ",L"   Problems: ")+std::to_wstring(bad);
  if(textures.empty())st+=tr(L"   (проверка текстур выключена: укажите папку игры в настройках)",L"   (texture check is off: set the game folder in Settings)");SetWindowText(status,st.c_str());}
 SendMessage(lst,WM_SETREDRAW,TRUE,0);InvalidateRect(lst,0,TRUE);
 if(gameLbl){wstring s=gameDir.empty()?wstring(tr(L"Не выбрана: проверка текстур выключена",L"Not set: texture check is off")):gameDir+(textures.empty()?tr(L"\nТекстуры не найдены",L"\nNo textures found"):tr(L"\nТекстуры прочитаны: ",L"\nTextures read: ")+std::to_wstring(textures.size()));SetWindowText(gameLbl,s.c_str());}}
static void addFile(const wstring&name,const wstring&path){files[name]=path;}
static void removeSelected(){std::vector<wstring>del;int i=0;for(auto&f:files)if(SendMessage(lst,LB_GETSEL,i++,0)>0)del.push_back(f.first);for(auto&n:del)files.erase(n);refresh();}
static void addFiles(){static wchar_t buf[65536];buf[0]=0;OPENFILENAME o={sizeof o};o.hwndOwner=W;o.lpstrFile=buf;o.nMaxFile=65536;o.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileName(&o)){if(CommDlgExtendedError())msg(tr(L"Выбрано слишком много файлов. Добавьте их папкой.",L"Too many files selected. Add them as a folder."));return;}
 wstring first=buf;wchar_t*p=buf+first.size()+1;
 if(!*p){addFile(first.substr(first.find_last_of(L'\\')+1),first);return;}
 for(;*p;p+=lstrlen(p)+1)addFile(p,first+L"\\"+p);}
static void walk(const wstring&dir,const wstring&rel){WIN32_FIND_DATA f;HANDLE h=FindFirstFile((dir+L"\\*").c_str(),&f);if(h==INVALID_HANDLE_VALUE)return;do{wstring n=f.cFileName;if(n==L"."||n==L".."||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)walk(dir+L"\\"+n,rel+n+L"/");else addFile(rel+n,dir+L"\\"+n);}while(FindNextFile(h,&f));FindClose(h);}
static void addFolder(){BROWSEINFO b={};b.hwndOwner=W;b.lpszTitle=tr(L"Папка с файлами мода",L"Folder with mod files");b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;PIDLIST_ABSOLUTE id=SHBrowseForFolder(&b);if(!id)return;wchar_t p[MAX_PATH];if(SHGetPathFromIDList(id,p)){wstring s=p;while(!s.empty()&&s.back()==L'\\')s.pop_back();walk(s,L"");}CoTaskMemFree(id);}

static wstring safe(wstring s){for(auto&c:s)if(c<32||wcschr(L"\\/:*?\"<>|",c))c=L'_';while(!s.empty()&&(s.back()==L'.'||s.back()==L' '))s.pop_back();return s;}
static string json(const wstring&w){string r="\"";for(unsigned char c:u8(w)){if(c=='"'||c=='\\'){r+='\\';r+=c;}else if(c=='\n')r+="\\n";else if(c=='\r'){}else if(c<32)r+=' ';else r+=c;}return r+"\"";}

static wstring chooseFolder(const wchar_t*title){BROWSEINFO b={};b.hwndOwner=W;b.lpszTitle=title;b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;PIDLIST_ABSOLUTE id=SHBrowseForFolder(&b);if(!id)return L"";wchar_t p[MAX_PATH]=L"";SHGetPathFromIDList(id,p);CoTaskMemFree(id);wstring s=p;while(!s.empty()&&s.back()==L'\\')s.pop_back();return s;}
static void drop(HDROP h){UINT n=DragQueryFile(h,0xFFFFFFFF,0,0);for(UINT i=0;i<n;i++){wchar_t p[MAX_PATH*4];if(!DragQueryFile(h,i,p,MAX_PATH*4))continue;wstring s=p;while(!s.empty()&&s.back()==L'\\')s.pop_back();wstring base=s.substr(s.find_last_of(L'\\')+1);DWORD a=GetFileAttributes(s.c_str());if(a==INVALID_FILE_ATTRIBUTES)continue;if(a&FILE_ATTRIBUTE_DIRECTORY)walk(s,base+L"/");else addFile(base,s);}DragFinish(h);refresh();}
static bool hasExt(const wstring&s,const wchar_t*e){return s.size()>4&&!lstrcmpi(s.c_str()+s.size()-4,e);}
// диалог сохранения мода: ZIP (для менеджера) или SPP
static wstring pickMod(const wstring&def){static wchar_t buf[32768];lstrcpyn(buf,def.c_str(),32768);OPENFILENAME o={sizeof o};o.hwndOwner=W;
 o.lpstrFilter=tr(L"ZIP — для импорта в менеджер\0*.zip\0SPP\0*.spp\0",L"ZIP — for importing into the manager\0*.zip\0SPP\0*.spp\0");o.nFilterIndex=1;o.lpstrFile=buf;o.nMaxFile=32768;o.lpstrDefExt=L"zip";o.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT;
 if(!GetSaveFileName(&o))return L"";wstring out=buf;if(!hasExt(out,L".zip")&&!hasExt(out,L".spp")){out+=o.nFilterIndex==2?L".spp":L".zip";
  if(GetFileAttributes(out.c_str())!=INVALID_FILE_ATTRIBUTES&&MessageBox(W,(out+tr(L"\nФайл уже есть. Заменить?",L"\nThe file exists. Replace it?")).c_str(),L"Modding Tool",MB_YESNO|MB_ICONWARNING)!=IDYES)return L"";}
 return out;}
static void build(){
 wstring name=text(ed[0]),desc=text(ed[1]),ver=text(ed[2]),author=text(ed[3]),assets=safe(text(ed[4]));
 SYSTEMTIME t;DateTime_GetSystemtime(date,&t);wchar_t d[16];wsprintf(d,L"%04d-%02d-%02d",t.wYear,t.wMonth,t.wDay);
 if(!img||name.empty()||desc.empty()||ver.empty()||author.empty()||assets.empty()||(files.empty()&&names.empty())){msg(tr(L"Заполните все поля, выберите баннер и добавьте файлы мода.",L"Fill in all fields, choose a banner and add mod files."));return;}
 if(!hasExt(assets,L".spp")&&!hasExt(assets,L".zip"))assets+=L".spp";
 scanGame();refresh();{int bad=0;wstring list;for(auto&f:files){wstring e=problem(f.first,f.second);if(!e.empty()&&++bad<=8)list+=f.first+L" — "+e+L"\n";}
  if(bad&&MessageBox(W,(tr(L"Проблемные файлы: ",L"Problem files: ")+std::to_wstring(bad)+L"\n\n"+list+tr(L"\nВсё равно создать мод?",L"\nCreate the mod anyway?")).c_str(),L"Modding Tool",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;}
 Bytes banner;if(!toPng(banner)){msg(tr(L"Не удалось преобразовать баннер в PNG.",L"Could not convert the banner to PNG."));return;}
 Zip inner;uint64_t total=0;
 for(auto&f:files){Bytes data;if(!readFile(f.second,data)||(total+=data.size())>(1u<<29)||inner.count>=65000){msg(tr(L"Не удалось добавить файл (или мод больше 512 МБ):\n",L"Could not add the file (or the mod exceeds 512 MB):\n")+f.second);return;}inner.add(f.first,data);}
 string j="{\n  \"name\": "+json(name)+",\n  \"description\": "+json(desc)+",\n  \"version\": "+json(ver)+",\n  \"release_date\": "+json(d)+",\n  \"author\": "+json(author)+",\n  \"assets\": "+json(assets);
 if(!names.empty()){j+=",\n  \"labels\": {";wstring prevKey;bool first=true;for(auto&n:names){if(first||n.first.first!=prevKey){if(!first)j+="},";j+="\n    "+json(n.first.first)+": {";prevKey=n.first.first;}else j+=",";j+=json(n.first.second)+": "+json(n.second);first=false;}j+="}\n  }";}
 j+="\n}\n";
 Zip outer;outer.add(L"mod.json",Bytes(j.begin(),j.end()));outer.add(L"banner.png",banner);outer.add(assets,inner.finish());
 RegSetKeyValue(HKEY_CURRENT_USER,KEY,L"author",REG_SZ,author.c_str(),(author.size()+1)*2);
 wstring out=pickMod(safe(name));if(out.empty())return;
 Bytes z=outer.finish();HANDLE h=CreateFile(out.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);DWORD got=0;bool ok=h!=INVALID_HANDLE_VALUE&&WriteFile(h,z.data(),z.size(),&got,0)&&got==z.size();if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
 msg(ok?tr(L"Мод создан:\n",L"Mod created:\n")+out:tr(L"Не удалось сохранить файл.",L"Could not save the file."));}

static HWND mk(const wchar_t*cls,const wchar_t*t,DWORD style,int x,int y,int w,int h,int id=0){HWND c=CreateWindowEx(!lstrcmp(cls,L"EDIT")||!lstrcmp(cls,L"LISTBOX")?WS_EX_CLIENTEDGE:0,cls,t,WS_CHILD|WS_VISIBLE|style,x,y,w,h,W,(HMENU)(INT_PTR)id,0,0);SendMessage(c,WM_SETFONT,(WPARAM)font,1);return c;}
static wstring wide(const string&s){int n=MultiByteToWideChar(CP_UTF8,0,s.data(),s.size(),0,0);wstring r(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),s.size(),&r[0],n);return r;}
static wstring raw(HWND h){int n=GetWindowTextLength(h);wstring s(n+1,0);GetWindowText(h,&s[0],n+1);s.resize(n);return s;}
static Gdiplus::Image* loadImage(const wstring&path){Bytes d;if(!readFile(path,d)||d.empty())return 0;HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,d.size());memcpy(GlobalLock(mem),d.data(),d.size());GlobalUnlock(mem);IStream*s=0;CreateStreamOnHGlobal(mem,TRUE,&s);auto*i=Gdiplus::Image::FromStream(s);if(i&&i->GetLastStatus()!=Gdiplus::Ok){delete i;i=0;}return i;}
static void preview(){delete prev;prev=0;wstring t;int sel=SendMessage(lst,LB_GETCARETINDEX,0,0),i=0;
 for(auto&f:files)if(i++==sel){prev=loadImage(f.second);if(prev){wchar_t b[32];wsprintf(b,L"%u × %u",prev->GetWidth(),prev->GetHeight());t=b;}else t=tr(L"Нет предпросмотра",L"No preview");}
 SetWindowText(info,t.c_str());InvalidateRect(GetDlgItem(W,14),0,TRUE);}
// имена персонажей
static void refreshNames(){SendMessage(lstN,LB_RESETCONTENT,0,0);for(auto&n:names){wstring s=n.first.first+L"  ["+n.first.second+L"]  →  "+n.second;SendMessage(lstN,LB_ADDSTRING,0,(LPARAM)s.c_str());}}
static void fillIds(){wstring cur=raw(cbId),j=wide(charNames);SendMessage(cbId,CB_RESETCONTENT,0,0);size_t p=0;while((p=j.find(L"\"id\"",p))!=wstring::npos){p+=4;size_t a=j.find(L'"',j.find(L':',p)),b=a==wstring::npos?a:j.find(L'"',a+1);if(b==wstring::npos)break;SendMessage(cbId,CB_ADDSTRING,0,(LPARAM)j.substr(a+1,b-a-1).c_str());p=b+1;}SetWindowText(cbId,cur.c_str());}
static void addName(){wstring id=text(cbId),lang=raw(cbLang),v=text(edName);if(id.empty()||lang.empty()||v.empty()){msg(tr(L"Выберите персонажа, язык и введите новое имя.",L"Choose a character, a language and enter the new name."));return;}names[{id,lang}]=v;refreshNames();}
static void removeName(){int sel=SendMessage(lstN,LB_GETCURSEL,0,0),i=0;for(auto it=names.begin();it!=names.end();++it)if(i++==sel){names.erase(it);break;}refreshNames();}
// проект: строки вида ключ<TAB>значение...
static wstring esc(const wstring&s){wstring r;for(wchar_t c:s){if(c==L'\\')r+=L"\\\\";else if(c==L'\n')r+=L"\\n";else if(c==L'\t')r+=L"\\t";else if(c!=L'\r')r+=c;}return r;}
static std::vector<wstring> split(const wstring&l){std::vector<wstring>v(1);for(size_t i=0;i<l.size();i++){wchar_t c=l[i];if(c==L'\t')v.emplace_back();else if(c==L'\\'&&i+1<l.size()){wchar_t n=l[++i];if(n==L'n')v.back()+=L"\r\n";else v.back()+=n==L't'?L'\t':n;}else v.back()+=c;}return v;}
static const wchar_t* PROJ=L"SPP project\0*.sppproj\0";
static void saveProject(){wstring out=pick(true,PROJ,safe(text(ed[0]))+L".sppproj");if(out.empty())return;if(out.size()>4&&!lstrcmpi(out.c_str()+out.size()-4,L".zip"))out+=L".sppproj";
 SYSTEMTIME t;DateTime_GetSystemtime(date,&t);wchar_t d[16];wsprintf(d,L"%04d-%02d-%02d",t.wYear,t.wMonth,t.wDay);
 wstring s=L"sppproj\t1\n";for(int i=0;i<5;i++)s+=L"field\t"+std::to_wstring(i)+L"\t"+esc(raw(ed[i]))+L"\n";
 s+=wstring(L"date\t")+d+L"\nbanner\t"+esc(bannerPath)+L"\n";
 for(auto&f:files)s+=L"file\t"+esc(f.first)+L"\t"+esc(f.second)+L"\n";
 for(auto&n:names)s+=L"name\t"+esc(n.first.first)+L"\t"+esc(n.first.second)+L"\t"+esc(n.second)+L"\n";
 string b=u8(s);HANDLE h=CreateFile(out.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);DWORD got=0;bool ok=h!=INVALID_HANDLE_VALUE&&WriteFile(h,b.data(),b.size(),&got,0)&&got==b.size();if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
 msg(ok?tr(L"Проект сохранён.",L"Project saved."):tr(L"Не удалось сохранить файл.",L"Could not save the file."));}
static void loadProject(const wstring&in){Bytes d;if(!readFile(in,d)){msg(tr(L"Не удалось открыть проект.",L"Could not open the project."));return;}
 wstring s=wide(string(d.begin(),d.end()));if(s.compare(0,8,L"sppproj\t")){msg(tr(L"Это не файл проекта.",L"This is not a project file."));return;}
 files.clear();names.clear();bannerPath.clear();delete img;img=0;int missing=0;
 for(size_t a=0,b;a<s.size();a=b+1){b=s.find(L'\n',a);if(b==wstring::npos)b=s.size();auto v=split(s.substr(a,b-a));v.resize(4);
  if(v[0]==L"field"){int i=_wtoi(v[1].c_str());if(i>=0&&i<5)SetWindowText(ed[i],v[2].c_str());}
  else if(v[0]==L"date"&&v[1].size()==10){SYSTEMTIME t={};t.wYear=_wtoi(v[1].c_str());t.wMonth=_wtoi(v[1].c_str()+5);t.wDay=_wtoi(v[1].c_str()+8);DateTime_SetSystemtime(date,GDT_VALID,&t);}
  else if(v[0]==L"banner"&&!v[1].empty()){img=loadImage(v[1]);if(img)bannerPath=v[1];else missing++;}
  else if(v[0]==L"file"){if(GetFileAttributes(v[2].c_str())==INVALID_FILE_ATTRIBUTES)missing++;else files[v[1]]=v[2];}
  else if(v[0]==L"name")names[{v[1],v[2]}]=v[3];}
 refresh();refreshNames();preview();InvalidateRect(pic,0,TRUE);
 if(missing)msg(tr(L"Не найдено файлов: ",L"Missing files: ")+std::to_wstring(missing));}
// последний релиз на GitHub
static bool httpGet(const wchar_t*path,string&out,DWORD&code){bool ok=false;code=0;
 HINTERNET s=WinHttpOpen(L"SPPModdingTool/" VERSION,WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);if(!s)return false;WinHttpSetTimeouts(s,5000,5000,5000,5000);
 HINTERNET c=WinHttpConnect(s,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0),r=c?WinHttpOpenRequest(c,L"GET",path,0,0,0,WINHTTP_FLAG_SECURE):0;
 if(r&&WinHttpSendRequest(r,0,0,0,0,0,0)&&WinHttpReceiveResponse(r,0)){DWORD sz=sizeof code;WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&sz,0);
  char b[4096];DWORD got=0;ok=true;while(out.size()<(1<<20)){if(!WinHttpReadData(r,b,sizeof b,&got)){ok=false;break;}if(!got)break;out.append(b,got);}}
 if(r)WinHttpCloseHandle(r);if(c)WinHttpCloseHandle(c);WinHttpCloseHandle(s);return ok;}
// сравнение версий вида 2.0 / v2.1.3
static int cmpVer(const wchar_t*a,const wchar_t*b){for(int i=0;i<4;i++){while(*a&&!iswdigit(*a))a++;while(*b&&!iswdigit(*b))b++;long x=wcstol(a,(wchar_t**)&a,10),y=wcstol(b,(wchar_t**)&b,10);if(x!=y)return x<y?-1:1;}return 0;}
static void checkUpdate(){string body;DWORD code;HCURSOR old=SetCursor(LoadCursor(0,IDC_WAIT));bool ok=httpGet(L"/repos/Aksely-git/Sonic-Pico-Park-Modding-Tool/releases/latest",body,code);SetCursor(old);
 wstring tag;if(ok&&code==200){wstring j=wide(body);size_t k=j.find(L"\"tag_name\"");if(k!=wstring::npos){size_t a=j.find(L'"',j.find(L':',k)),b=a==wstring::npos?a:j.find(L'"',a+1);if(b!=wstring::npos)tag=j.substr(a+1,b-a-1);}}
 if(tag.empty()){msg(tr(L"Не удалось проверить обновления. Проверьте интернет и наличие релиза на GitHub, затем повторите позже.",L"Could not check for updates. Check your connection and that a release exists on GitHub, then try again later."));return;}
 if(cmpVer(tag.c_str(),VERSION)<=0){msg(tr(L"У вас последняя версия: " VERSION,L"You have the latest version: " VERSION));return;}
 wstring q=tr(L"Доступна версия ",L"A new version is available: ")+tag+tr(L"\nОткрыть страницу загрузки?",L"\nOpen the download page?");
 if(MessageBox(W,q.c_str(),L"Modding Tool",MB_YESNO|MB_ICONINFORMATION)==IDYES)ShellExecute(W,L"open",L"https://github.com/Aksely-git/Sonic-Pico-Park-Modding-Tool/releases/latest",0,0,SW_SHOWNORMAL);}
static void openProject(){wstring in=pick(false,PROJ);if(!in.empty())loadProject(in);}
static LOGFONT defFont;
static void useFont(const LOGFONT&lf){HFONT old=font;font=CreateFontIndirect(&lf);for(HWND c=GetWindow(W,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SendMessage(c,WM_SETFONT,(WPARAM)font,1);DeleteObject(old);InvalidateRect(W,0,TRUE);}
static void pickColor(int i){static COLORREF custom[16];int t=dark?1:0;CHOOSECOLOR c={sizeof c};c.hwndOwner=W;c.lpCustColors=custom;c.rgbResult=i==0?bgC():i==1?fieldC():i==2?fgC():btnC();c.Flags=CC_RGBINIT|CC_FULLOPEN;if(!ChooseColor(&c))return;colors[t][i]=c.rgbResult;save(colorKeys[t][i],c.rgbResult);apply();}
// размер шрифта остаётся системным, чтобы подписи помещались в окно
static void pickFont(){LOGFONT lf;GetObject(font,sizeof lf,&lf);CHOOSEFONT c={sizeof c};c.hwndOwner=W;c.lpLogFont=&lf;c.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_NOSIZESEL|CF_NOVERTFONTS;if(!ChooseFont(&c))return;lf.lfHeight=defFont.lfHeight;lf.lfWidth=0;RegSetKeyValue(HKEY_CURRENT_USER,KEY,L"font",REG_BINARY,&lf,sizeof lf);useFont(lf);}
static void resetLook(){for(int t=0;t<2;t++)for(int i=0;i<4;i++){colors[t][i]=~0u;RegDeleteKeyValue(HKEY_CURRENT_USER,KEY,colorKeys[t][i]);}RegDeleteKeyValue(HKEY_CURRENT_USER,KEY,L"font");useFont(defFont);apply();}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_COMMAND&&LOWORD(w)==13&&HIWORD(w)==LBN_SELCHANGE){preview();return 0;}
 if(m==WM_DROPFILES){if(curPage==0)drop((HDROP)w);else DragFinish((HDROP)w);return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(m==WM_ERASEBKGND){RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,bgB);return 1;}
 if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX){bool f=m!=WM_CTLCOLORSTATIC;SetTextColor((HDC)w,fgC());SetBkColor((HDC)w,f?fieldC():bgC());return (LRESULT)(f?fieldB:bgB);}
 if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);if(logo){RECT r;GetClientRect(h,&r);double s=r.right/760.0,k=(double)logo->GetHeight()/logo->GetWidth();Gdiplus::Graphics g(dc);g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
  g.DrawImage(logo,int(8*s),int(8*s),int(64*s),int(64*k*s));
  if(curPage==2)g.DrawImage(logo,int(280*s),int(390*s),int(200*s),int(200*k*s));}EndPaint(h,&ps);return 0;}
 if(m==WM_DRAWITEM){auto d=(DRAWITEMSTRUCT*)l;RECT q=d->rcItem;
  if(d->CtlType==ODT_BUTTON){int id=d->CtlID;bool down=(d->itemState&ODS_SELECTED)||(id==8&&curPage==0)||(id==9&&curPage==1)||(id==10&&curPage==2)||(id==20&&curPage==3)||(id==21&&curPage==4);
   COLORREF face=btnC();if(down)face=RGB(GetRValue(face)*85/100,GetGValue(face)*85/100,GetBValue(face)*85/100);
   COLORREF hi=dark?RGB(112,122,150):RGB(255,255,255),lo=dark?RGB(8,10,16):RGB(105,105,105);
   auto fill=[&](int l,int t,int r,int b,COLORREF c){RECT x={l,t,r,b};SetDCBrushColor(d->hDC,c);FillRect(d->hDC,&x,(HBRUSH)GetStockObject(DC_BRUSH));};
   fill(q.left,q.top,q.right,q.bottom,face);
   COLORREF tl=down?lo:hi,br=down?hi:lo;
   fill(q.left,q.top,q.right,q.top+2,tl);fill(q.left,q.top,q.left+2,q.bottom,tl);fill(q.left,q.bottom-2,q.right,q.bottom,br);fill(q.right-2,q.top,q.right,q.bottom,br);
   wchar_t t[80];GetWindowText(d->hwndItem,t,80);SelectObject(d->hDC,font);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,colors[dark?1:0][3]==~0u?fgC():(GetRValue(face)*3+GetGValue(face)*6+GetBValue(face)>1400?RGB(0,0,0):RGB(255,255,255)));RECT tr_=q;if(down)OffsetRect(&tr_,1,1);DrawText(d->hDC,t,-1,&tr_,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
   if(d->itemState&ODS_FOCUS){InflateRect(&q,-4,-4);DrawFocusRect(d->hDC,&q);}return 1;}
  if(d->CtlID==14){FillRect(d->hDC,&q,fieldB);if(prev&&prev->GetWidth()&&prev->GetHeight()){double k=(double)q.right/prev->GetWidth(),k2=(double)q.bottom/prev->GetHeight();if(k2<k)k=k2;int pw=int(prev->GetWidth()*k),ph=int(prev->GetHeight()*k);Gdiplus::Graphics g(d->hDC);g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);g.DrawImage(prev,(q.right-pw)/2,(q.bottom-ph)/2,pw,ph);}return 1;}
  FillRect(d->hDC,&q,bgB);if(img&&img->GetWidth()&&img->GetHeight()){double k=(double)q.right/img->GetWidth(),k2=(double)q.bottom/img->GetHeight();if(k2<k)k=k2;Gdiplus::Graphics g(d->hDC);g.DrawImage(img,0,0,int(img->GetWidth()*k),int(img->GetHeight()*k));}return 1;}
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED)switch(LOWORD(w)){
  case 1:{wstring p=pick(false,tr(L"Картинки\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0",L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0"));if(p.empty())break;auto*n=Gdiplus::Image::FromFile(p.c_str());if(!n||n->GetLastStatus()!=Gdiplus::Ok){delete n;msg(tr(L"Не удалось открыть картинку.",L"Could not open the image."));break;}delete img;img=n;bannerPath=p;InvalidateRect(pic,0,TRUE);break;}
  case 2:addFiles();refresh();break;case 3:addFolder();refresh();break;
  case 11:removeSelected();preview();break;
  case 20:page(3);fillIds();break;case 21:page(4);break;
  case 26:checkUpdate();break;
  case 30:case 31:case 32:case 33:pickColor(LOWORD(w)-30);break;
  case 34:pickFont();break;case 35:resetLook();break;
  case 22:saveProject();break;case 23:openProject();break;case 24:addName();break;case 25:removeName();break;
  case 12:{wstring s=chooseFolder(tr(L"Папка игры (где sonic_pico_park.exe)",L"Game folder (with sonic_pico_park.exe)"));if(s.empty())break;gameDir=s;RegSetKeyValue(HKEY_CURRENT_USER,KEY,L"game",REG_SZ,s.c_str(),(s.size()+1)*2);scanGame();refresh();if(textures.empty())msg(tr(L"Текстуры не найдены. Выберите папку, где лежит sonic_pico_park.exe.",L"No textures found. Choose the folder with sonic_pico_park.exe."));break;}
  case 4:files.clear();refresh();preview();break;
  case 5:build();break;
  case 8:page(0);break;
  case 10:page(2);break;
  case 9:page(1);break;
  case 6:dark=!dark;save(L"dark",dark);apply();break;
  case 7:en=!en;save(L"en",en);apply();refresh();break;}
 return DefWindowProc(h,m,w,l);}

int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int show){
 SetProcessDPIAware();OleInitialize(0);INITCOMMONCONTROLSEX ic={sizeof ic,ICC_DATE_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
 Gdiplus::GdiplusStartupInput gi;ULONG_PTR tok;Gdiplus::GdiplusStartup(&tok,&gi,0);
 NONCLIENTMETRICS nm={sizeof nm};SystemParametersInfo(SPI_GETNONCLIENTMETRICS,sizeof nm,&nm,0);font=CreateFontIndirect(&nm.lfMessageFont);
 HDC dc=GetDC(0);double s=GetDeviceCaps(dc,LOGPIXELSY)/96.0;ReleaseDC(0,dc);
 WNDCLASS wc={};wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName=L"sppmt";wc.hCursor=LoadCursor(0,IDC_ARROW);wc.hIcon=LoadIcon(hi,MAKEINTRESOURCE(1));dark=load(L"dark");loadColors();en=load(L"en");bgB=CreateSolidBrush(bgC());fieldB=CreateSolidBrush(fieldC());
 HRSRC res=FindResource(hi,MAKEINTRESOURCE(2),RT_RCDATA);DWORD ln=SizeofResource(hi,res);HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,ln);memcpy(GlobalLock(mem),LockResource(LoadResource(hi,res)),ln);GlobalUnlock(mem);IStream*ls=0;CreateStreamOnHGlobal(mem,TRUE,&ls);logo=Gdiplus::Image::FromStream(ls);RegisterClass(&wc);
 auto S=[&](int v){return int(v*s);};RECT r={0,0,S(760),S(600)};DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;AdjustWindowRect(&r,st,0);
 W=CreateWindow(L"sppmt",L"Sonic Pico Park Modding Tool",st,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,hi,0);
 auto C=[&](const wchar_t*c,const wchar_t*t,DWORD f,int x,int y,int w,int h,int id=0){y+=56-(y>=165?20:0)-(y>=550?35:0);if(h==110)h=90;if(h==125)h=90;if(!lstrcmp(c,L"BUTTON"))f=(f&WS_TABSTOP)|BS_OWNERDRAW;return mk(c,t,f,S(x),S(y),S(w),S(h),id);};
 auto L=[&](HWND c,const wchar_t*r,const wchar_t*e){labels.push_back({c,r,e});};
 auto add=[&](std::vector<HWND>*v,const wchar_t*cls,const wchar_t*t,DWORD f,int x,int y,int w,int h,int id=0){HWND c=mk(cls,t,f,S(x),S(y),S(w),S(h),id);if(v)v->push_back(c);return c;};
 DWORD B=WS_TABSTOP|BS_OWNERDRAW;
 add(0,L"STATIC",L"SPP Modding Tool",0,80,24,115,20);
 auto tab=[&](int x,int w,int id,const wchar_t*r,const wchar_t*e){L(add(0,L"BUTTON",L"",B,x,18,w,32,id),r,e);};
 tab(200,70,8,L"Мод",L"Mod");tab(274,80,20,L"Имена",L"Names");tab(358,100,9,L"Настройки",L"Settings");tab(462,110,21,L"Инструкция",L"Guide");tab(576,120,10,L"О программе",L"About");
 add(0,L"STATIC",L"",SS_ETCHEDHORZ,0,64,760,2);
 // вкладка «Мод»: слева сведения, справа файлы
 auto*M=&modPage;
 L(add(M,L"BUTTON",L"",B,10,74,175,28,23),L"Открыть проект…",L"Open project…");L(add(M,L"BUTTON",L"",B,190,74,180,28,22),L"Сохранить проект",L"Save project");
 pic=add(M,L"STATIC",L"",SS_OWNERDRAW,10,110,360,96);L(add(M,L"BUTTON",L"",B,10,210,360,28,1),L"Выбрать баннер…",L"Choose banner…");
 const wchar_t*ru[]={L"Название",L"Описание",L"Версия мода",L"Автор",L"Имя архива"},*eng[]={L"Name",L"Description",L"Mod version",L"Author",L"Archive name"};int ys[]={248,278,358,418,448};
 for(int i=0;i<5;i++){L(add(M,L"STATIC",L"",0,10,ys[i]+4,98,20),ru[i],eng[i]);ed[i]=add(M,L"EDIT",i==2?L"1.0.0":i==4?L"assets.spp":L"",WS_TABSTOP|(i==1?ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL:ES_AUTOHSCROLL),110,ys[i],260,i==1?72:24);
  if(i==2){L(add(M,L"STATIC",L"",0,10,392,98,20),L"Дата выхода",L"Release date");date=add(M,DATETIMEPICK_CLASS,L"",WS_TABSTOP,110,388,260,24);DateTime_SetFormat(date,L"yyyy-MM-dd");}}
 L(add(M,L"BUTTON",L"",B,390,74,87,28,2),L"+ Файлы",L"+ Files");L(add(M,L"BUTTON",L"",B,481,74,87,28,3),L"+ Папка",L"+ Folder");L(add(M,L"BUTTON",L"",B,572,74,87,28,11),L"Удалить",L"Remove");L(add(M,L"BUTTON",L"",B,663,74,87,28,4),L"Очистить",L"Clear");
 lst=add(M,L"LISTBOX",L"",WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOINTEGRALHEIGHT|LBS_EXTENDEDSEL|LBS_NOTIFY,390,110,360,260,13);SendMessage(lst,LB_SETHORIZONTALEXTENT,S(900),0);
 add(M,L"STATIC",L"",SS_OWNERDRAW,390,376,360,96,14);info=add(M,L"STATIC",L"",SS_CENTER,390,476,360,18);
 status=add(M,L"STATIC",L"",SS_CENTER,10,506,740,20);
 L(add(M,L"BUTTON",L"",B,10,536,740,50,5),L"Создать мод",L"Create mod");
 {wchar_t g[256]=L"";DWORD sz=sizeof g;if(!RegGetValue(HKEY_CURRENT_USER,KEY,L"author",RRF_RT_REG_SZ,0,g,&sz))SetWindowText(ed[3],g);}
 // настройки
 auto*O=&setPage;
 L(add(O,L"STATIC",L"",0,30,91,140,20),L"Тема",L"Theme");L(add(O,L"BUTTON",L"",B,190,86,220,30,6),L"Сменить тему",L"Toggle theme");
 L(add(O,L"STATIC",L"",0,30,131,140,20),L"Язык",L"Language");L(add(O,L"BUTTON",L"",B,190,126,220,30,7),L"English",L"Русский");
 L(add(O,L"STATIC",L"",0,30,171,140,20),L"Папка игры",L"Game folder");L(add(O,L"BUTTON",L"",B,190,166,220,30,12),L"Выбрать папку…",L"Choose folder…");
 gameLbl=add(O,L"STATIC",L"",0,190,206,550,90);
 L(add(O,L"STATIC",L"",0,30,311,140,20),L"Цвета",L"Colors");
 L(add(O,L"BUTTON",L"",B,190,306,105,30,30),L"Фон",L"Background");L(add(O,L"BUTTON",L"",B,303,306,105,30,31),L"Поля",L"Fields");L(add(O,L"BUTTON",L"",B,416,306,105,30,32),L"Текст",L"Text");L(add(O,L"BUTTON",L"",B,529,306,105,30,33),L"Кнопки",L"Buttons");
 L(add(O,L"STATIC",L"",0,30,351,140,20),L"Шрифт",L"Font");L(add(O,L"BUTTON",L"",B,190,346,220,30,34),L"Выбрать шрифт…",L"Choose font…");
 L(add(O,L"BUTTON",L"",B,190,394,220,30,35),L"Сбросить оформление",L"Reset appearance");
 // имена персонажей
 auto*N=&namePage;
 L(add(N,L"STATIC",L"",0,10,81,150,20),L"Персонаж (ID)",L"Character (ID)");cbId=add(N,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWN|WS_VSCROLL,170,78,350,300);
 L(add(N,L"STATIC",L"",0,10,117,150,20),L"Язык в игре",L"Game language");cbLang=add(N,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,170,114,120,300);
 const wchar_t*lg[]={L"ru",L"en",L"ja",L"fr",L"it",L"de",L"es",L"ko",L"zh-Hant",L"zh-Hans",L"pl",L"tr",L"pt",L"th"};for(auto x:lg)SendMessage(cbLang,CB_ADDSTRING,0,(LPARAM)x);SendMessage(cbLang,CB_SETCURSEL,0,0);
 L(add(N,L"STATIC",L"",0,10,153,150,20),L"Новое имя",L"New name");edName=add(N,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,170,150,350,24);
 L(add(N,L"BUTTON",L"",B,530,148,105,28,24),L"Добавить",L"Add");L(add(N,L"BUTTON",L"",B,645,148,105,28,25),L"Удалить",L"Remove");
 lstN=add(N,L"LISTBOX",L"",WS_VSCROLL|LBS_NOINTEGRALHEIGHT,10,190,740,396);
 L(add(&helpPage,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL,10,74,740,514),
  L"КАК СОЗДАТЬ МОД\r\n\r\n1. В «Настройках» нажмите «Выбрать папку…» и укажите папку с sonic_pico_park.exe. Это включает проверку текстур и список персонажей.\r\n2. На вкладке «Мод» выберите баннер и заполните все поля.\r\n3. Добавьте PNG кнопками или перетащите файлы и папки в окно.\r\n4. Исправьте файлы с пометкой ✗. Имя и размер PNG должны совпадать с текстурой игры.\r\n5. Нажмите «Создать мод» и сохраните мод как ZIP (или SPP).\r\n6. В SPP Mod Manager импортируйте ZIP (файл .spp менеджер не примет), включите мод, нажмите «Применить» и запустите игру.\r\n\r\nФАЙЛЫ\r\n\r\nЩёлкните по файлу, чтобы увидеть предпросмотр. Чтобы убрать отдельные файлы, выделите их и нажмите «Удалить» или Delete.\r\n\r\nИМЕНА ПЕРСОНАЖЕЙ\r\n\r\nНа вкладке «Имена» выберите ID персонажа и язык, введите новое имя и нажмите «Добавить имя».\r\n\r\nПРОЕКТЫ\r\n\r\n«Сохранить проект» запоминает поля, баннер, список файлов и имена. Сами файлы в проект не копируются, поэтому не перемещайте их. Для обновления откройте проект, измените версию и создайте мод заново.",
  L"HOW TO MAKE A MOD\r\n\r\n1. In Settings, click Choose folder and select the folder with sonic_pico_park.exe. This enables the texture check and the character list.\r\n2. On the Mod tab, choose a banner and fill in all fields.\r\n3. Add PNG files with the buttons or drag files and folders into the window.\r\n4. Fix files marked ✗. A PNG must match the name and size of the game texture.\r\n5. Click Create mod and save the mod as ZIP (or SPP).\r\n6. In SPP Mod Manager, import the ZIP (the manager does not accept .spp), enable the mod, click Apply and launch the game.\r\n\r\nFILES\r\n\r\nClick a file to preview it. To remove some files, select them and click Remove or press Delete.\r\n\r\nCHARACTER NAMES\r\n\r\nOn the Names tab, choose a character ID and a language, enter the new name and click Add name.\r\n\r\nPROJECTS\r\n\r\nSave project stores the fields, banner, file list and names. The files are not copied into the project, so do not move them. To update a mod, open the project, change the version and create the mod again.");
 {wchar_t g[1024]=L"";DWORD sz=sizeof g;if(!RegGetValue(HKEY_CURRENT_USER,KEY,L"game",RRF_RT_REG_SZ,0,g,&sz))gameDir=g;}
 DragAcceptFiles(W,TRUE);scanGame();refresh();refreshNames();
 auto A=[&](int y,const wchar_t*r,const wchar_t*e){HWND c=add(&aboutPage,L"STATIC",L"",SS_CENTER,10,y,740,24);L(c,r,e);};
 auto D=[&](int y,int h,const wchar_t*r,const wchar_t*e){HWND c=add(&aboutPage,L"STATIC",L"",SS_CENTER,80,y,600,h);L(c,r,e);};
 A(90,L"Sonic Pico Park Modding Tool",L"Sonic Pico Park Modding Tool");A(125,L"Версия " VERSION,L"Version " VERSION);A(155,L"Автор: Aksely_",L"Author: Aksely_");
 D(200,100,L"Программа для создания модов Sonic Pico Park. Она собирает баннер, сведения о моде и ваши файлы в архив ZIP или SPP. ZIP можно импортировать в Sonic Pico Park Mod Manager.",
  L"A tool for making Sonic Pico Park mods. It packs a banner, mod details and your files into a ZIP or SPP archive. The ZIP can be imported into Sonic Pico Park Mod Manager.");
 D(320,48,L"Программа создана с использованием ИИ (Claude от Anthropic).",L"This program was made with the help of AI (Claude by Anthropic).");
 L(add(&aboutPage,L"BUTTON",L"",B,270,556,220,30,26),L"Проверить обновления",L"Check for updates");
 page(0);
 defFont=nm.lfMessageFont;{LOGFONT lf;DWORD sz=sizeof lf;if(!RegGetValue(HKEY_CURRENT_USER,KEY,L"font",RRF_RT_REG_BINARY,0,&lf,&sz)&&sz==sizeof lf)useFont(lf);}
 apply();
 ShowWindow(W,show);
 {int argc=0;LPWSTR*argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(argv){if(argc>1){wchar_t full[32768];DWORD n=GetFullPathName(argv[1],32768,full,0);if(n&&n<32768)loadProject(full);}LocalFree(argv);}}MSG m;while(GetMessage(&m,0,0,0)>0)if(m.message==WM_KEYDOWN&&(GetKeyState(VK_CONTROL)&0x8000)&&curPage==0&&(m.wParam=='S'||m.wParam=='O')){if(m.wParam=='S')saveProject();else openProject();}else if(m.message==WM_KEYDOWN&&m.wParam==VK_DELETE&&m.hwnd==lst){removeSelected();preview();}else if(!IsDialogMessage(W,&m)){TranslateMessage(&m);DispatchMessage(&m);}
 delete img;delete prev;delete logo;Gdiplus::GdiplusShutdown(tok);OleUninitialize();return 0;}
