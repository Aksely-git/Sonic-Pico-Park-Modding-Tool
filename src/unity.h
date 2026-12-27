// Чтение имён и размеров Texture2D из файлов Unity (*.assets)
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
typedef std::map<std::string,std::pair<int,int>> TexMap; // имя в нижнем регистре
static std::string charNames; // JSON из CharNameText
static std::string lowerA(std::string s){for(char&c:s)if(c>='A'&&c<='Z')c+=32;return s;}
struct Rd{const uint8_t*d;size_t n,p;bool be,ok;
 uint64_t u(int k){if(!ok||p>n||n-p<(size_t)k){ok=false;return 0;}uint64_t v=0;for(int i=0;i<k;i++)v|=(uint64_t)d[p+i]<<8*(be?k-1-i:i);p+=k;return v;}
 void skip(uint64_t k){if(!ok||k>n-p)ok=false;else p+=k;}
 void align(){skip((4-p%4)%4);}};
static bool parseAssets(const std::vector<uint8_t>&f,TexMap&out){
 Rd r={f.data(),f.size(),0,true,true};
 r.u(4);r.u(4);uint32_t ver=r.u(4);uint64_t data=r.u(4);bool big=r.u(1)!=0;r.skip(3);
 if(ver<17||ver>30||big)return false;
 if(ver>=22){r.u(4);r.u(8);data=r.u(8);r.u(8);}
 r.be=false;while(r.ok&&r.u(1)){} r.u(4);bool tree=r.u(1)!=0;
 uint32_t nt=r.u(4);if(nt>100000)return false;std::vector<int>cls;
 for(uint32_t i=0;i<nt&&r.ok;i++){int id=(int)r.u(4);r.u(1);r.u(2);cls.push_back(id);if(id==114)r.skip(16);r.skip(16);
  if(tree){uint64_t nodes=r.u(4),str=r.u(4);r.skip(nodes*(ver>=19?32:24));r.skip(str);if(ver>=21){uint64_t deps=r.u(4);r.skip(deps*4);}}}
 uint32_t no=r.u(4);
 for(uint32_t i=0;i<no&&r.ok;i++){r.align();r.u(8);uint64_t start=r.u(ver>=22?8:4);uint32_t size=r.u(4),type=r.u(4);
  if(!r.ok||type>=cls.size()||(cls[type]!=28&&cls[type]!=49))continue;
  uint64_t at=data+start;if(at>f.size()||size>f.size()-at||size<4)continue;
  Rd o={f.data()+at,size,0,false,true};uint32_t len=o.u(4);if(len>256||len>size-4)continue;
  std::string name((const char*)o.d+4,len);o.skip(len);o.align();
  if(cls[type]==49){uint32_t l=o.u(4);if(o.ok&&name=="CharNameText"&&l<=o.n-o.p)charNames.assign((const char*)o.d+o.p,l);continue;}
  o.u(4);int w=(int)o.u(4),h=(int)o.u(4);
  if(o.ok&&w>0&&h>0)out.emplace(lowerA(name),std::make_pair(w,h));}
 return r.ok;}
static bool pngSize(const std::vector<uint8_t>&d,int&w,int&h){
 if(d.size()<24||memcmp(d.data(),"\x89PNG\r\n\x1a\n",8)||memcmp(d.data()+12,"IHDR",4))return false;
 Rd r={d.data(),d.size(),16,true,true};w=(int)r.u(4);h=(int)r.u(4);return r.ok;}
