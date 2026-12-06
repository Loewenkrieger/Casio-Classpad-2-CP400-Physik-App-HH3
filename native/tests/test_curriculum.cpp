// SPDX-License-Identifier: GPL-3.0-or-later
#include "app.hpp"
#include "knowledge.hpp"
#include "small_font.hpp"
#include "browse_helpers.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

using namespace physik;
namespace {
unsigned checks=0;
void need(bool ok,const std::string& why){++checks;if(!ok){std::cerr<<"FAIL CURRICULUM: "<<why<<'\n';std::exit(1);}}
void choose(App& app,int index){need(index>=0&&static_cast<size_t>(index)<app.labels().size(),"menu index");while(app.selected<index)app.key(Down);while(app.selected>index)app.key(Up);app.key(Enter);}
void choose(App& app,const std::string& title){const auto names=app.labels();const auto it=std::find(names.begin(),names.end(),title);need(it!=names.end(),"menu "+title);choose(app,it-names.begin());}
void save(const std::string& id,const std::vector<uint16_t>& frame){
  std::ofstream out("build/preview/"+id+".ppm",std::ios::binary);out<<"P6\n304 320\n255\n";
  for(int y=68;y<388;++y)for(int x=8;x<312;++x){const auto p=frame[y*320+x];out.put(((p>>11)&31)*255/31);out.put(((p>>5)&63)*255/63);out.put((p&31)*255/31);}
  need(out.good(),"own diagram preview");
}
}
int main(){
  std::filesystem::create_directories("build/preview");Store store("build/package/");
  std::vector<uint16_t> frame(320*528);Canvas canvas(frame.data());
  unsigned own=0;std::string error;
  for(unsigned i=0;i<mediaIndex.count;++i){Value row;need(store.row(mediaIndex,i,row),store.error());
    const auto id=row.items[0].text;if(id.rfind("b9_",0)!=0)continue;
    Media media;std::vector<uint8_t> bytes;need(store.media(id,media)&&store.imageData(media,bytes),store.error());
    frame.assign(frame.size(),0xffff);need(drawMedia(canvas,media,bytes,error),error);save(id,frame);++own;
    std::istringstream input(std::string(bytes.begin(),bytes.end()));std::string line;
    while(std::getline(input,line))if(line.rfind("T ",0)==0){
      std::istringstream args(line.substr(2));int x,y,color;args>>x>>y>>color;std::string label;std::getline(args,label);if(!label.empty())label.erase(0,1);
      need(x>=0&&y>=0&&x+canvas.width(label,true)<=304&&y+smallfont::height<=320,"unclipped label "+id+": "+label);
    }
  }
  need(own==41,"41 own curriculum diagrams");
  std::set<uint32_t> illustrated;
  for(uint32_t i=52;i<75;++i){std::string text;std::vector<std::string> ids;
    need(supplementLoad(store,i,text,ids,error)&&!ids.empty(),"new theory with associated diagrams");
    for(const auto& id:ids){Media media;need(store.media(id,media),"valid article-media reference");}illustrated.insert(i);
  }
  need(illustrated.size()==23,"23 new theory cards covering 15 lesson topics");
  App app("build/package/");choose(app,"Theorie");need(app.labels().front()=="00 Kinematik","no private menu");
  std::vector<int> path;need(browse_test::find(store,0,NavigationKind::NativeArticle,52,path,error,0,10),error);
  for(size_t i=0;i+1<path.size();++i)choose(app,path[i]);
  while(app.selected<path.back())app.key(Down);
  app.draw(canvas);const auto selected=frame;app.key(Enter);
  need(app.page==App::Article,"public theory card opens");app.key(Back);app.draw(canvas);need(frame==selected,"article selection and scroll preserved");
  app.key(Enter);app.key(Down);const int scroll=app.scroll;app.key(Enter);need(app.page==App::Image,"theory illustrations through EXE");
  for(int i=0;i<20;++i){app.key(Right);app.draw(canvas);need(app.page==App::Image,"twenty own media switches");}
  app.key(Back);need(app.page==App::Article&&app.scroll==scroll,"image return preserves theory position");
  for(unsigned i=0;i<8&&app.page!=App::Home;++i)app.key(Back);
  need(app.page==App::Home,"deep back to home");
  choose(app,"Formeln A-Z");for(const auto& name:app.labels())need(name.find("Aufgabe")==std::string::npos,"no task in alphabetical quantities");
  std::cout<<"PASS CURRICULUM: "<<checks<<" checks; 41 own diagrams; 23 illustrated articles; public theory navigation; 20 media switches\n";
}
