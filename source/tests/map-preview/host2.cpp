#include "bottom_screen.h"
#include <cstdio>
#include <string>
#include <vector>
int main(int c,char**v){std::vector<uint8_t> m(0x800000);FILE*f=fopen(v[1],"rb");if(!fread(m.data(),1,m.size(),f))return 1;fclose(f);
 std::vector<uint16_t> px(320*204);recomp3ds::panel::Canvas to{px.data(),320,204};
 for(int i=0;i<300;i++)bottom_screen::picture(m.data(),to,0,false,-1,-1);
 auto out=[&](const std::string&n){FILE*f=fopen(n.c_str(),"wb");fprintf(f,"P6 320 204 255\n");for(uint16_t t:px){unsigned char o[3]={(unsigned char)((t>>11)*255/31),(unsigned char)((t>>5&63)*255/63),(unsigned char)((t&31)*255/31)};fwrite(o,1,3,f);}fclose(f);};
 for(int p=0;p<4;p++){int r=bottom_screen::picture(m.data(),to,p,true,-1,-1);if(r<0){puts("no picture");return 1;}out(std::string(v[2])+std::to_string(p)+".ppm");}
 for(int k=1;k<6;k++){bottom_screen::picture(m.data(),to,3,false,300,50);out(std::string(v[2])+"g"+std::to_string(k)+".ppm");}}
