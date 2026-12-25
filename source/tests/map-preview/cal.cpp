#include "bottom_screen.h"
#include <cstdio>
#include <string>
#include <vector>
int main(int,char**v){std::vector<uint8_t> m(0x800000);FILE*f=fopen(v[1],"rb");if(!fread(m.data(),1,m.size(),f))return 1;fclose(f);
 std::vector<uint16_t> px(320*204);recomp3ds::panel::Canvas to{px.data(),320,204};int n=0;
 auto show=[&](bool fresh,int x,int y){bottom_screen::picture(m.data(),to,3,fresh,x,y);std::string o="cal"+std::to_string(n++)+".ppm";FILE*f=fopen(o.c_str(),"wb");fprintf(f,"P6 320 204 255\n");for(uint16_t t:px){unsigned char q[3]={(unsigned char)((t>>11)*255/31),(unsigned char)((t>>5&63)*255/63),(unsigned char)((t&31)*255/31)};fwrite(q,1,3,f);}fclose(f);};
 auto set=[&](uint32_t a,int b){m[(a&0x7fffff)^3]=(uint8_t)b;};
 show(true,-1,-1); show(false,3+45*0+20,39+20*3+9); show(false,3+45+20,39+20*3+9); show(false,300,5); show(false,300,5); show(false,300,5); show(false,3+45*2,39+20*4+5);
 set(0x80182DB1,4);set(0x80158260,29);set(0x801FAD90,0);set(0x801FB5CA,20);set(0x80204BEA,4);show(true,-1,-1);   // winter 29, a Sunday, night
 set(0x80158260,30);set(0x801FAD90,0);show(true,-1,-1);}
