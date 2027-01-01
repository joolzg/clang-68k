/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Frames beyond the 16-bit displacement, and the frame and return address builtins */
extern void abort(void);
typedef unsigned char u8;
__attribute__((noinline)) void fill(u8*p,unsigned n,int v){while(n--)*p++=v++;}
__attribute__((noinline)) long big(long a,long b,long c,long d){ volatile long before=a; u8 x[40000]; volatile short s=b; u8 y[50000]; volatile long after=c; long long q=a; double f=b;
 fill(x,sizeof x,1); fill(y,sizeof y,2); q=q*c; f=f+d; s++; before+=2; after-=1;
 if(x[0]!=1||x[39999]!=(u8)(1+39999)||y[0]!=2||y[49999]!=(u8)(2+49999))abort();
 return before+s+after+(long)q+(long)f+x[a]+y[b]; }
__attribute__((noinline)) long many(long*p){ u8 x[70000]; long a=p[0],b=p[1],c=p[2],d=p[3],e=p[4],f=p[5],g=p[6],h=p[7],i=p[8],j=p[9],k=p[10],l=p[11],m=p[12],n=p[13],o=p[14]; int t;
 fill(x,sizeof x,3); for(t=0;t<5;t++){a+=b^x[c+t];b+=c;c+=d&7;d+=e;e+=f;f+=g;g+=h;h+=i;i+=j;j+=k;k+=l;l+=m;m+=n;n+=o;o+=a;}
 return a^b^c^d^e^f^g^h^i^j^k^l^m^n^o^x[60000]; }
struct big{ u8 a[36000]; long z; };
__attribute__((noinline)) long byval(struct big s,long last){ s.a[5]+=last; return s.a[5]+s.z*last; }
__attribute__((noinline)) long dyn(int n){ u8 x[40000]; u8 *p=__builtin_alloca(n); fill(x,sizeof x,4); fill(p,n,9); return x[39999]+p[n-1]+x[n]; }
__attribute__((noinline)) void*fa(void){return __builtin_frame_address(0);}
__attribute__((noinline)) void*ra0(void){return __builtin_return_address(0);}
void*volatile sink; 
__attribute__((noinline)) int inner(void*f,void*r){ int ok=__builtin_frame_address(1)==f&&__builtin_return_address(1)==r; __asm__ volatile(""); return ok; }
__attribute__((noinline)) int outer(void){ int ok=inner(__builtin_frame_address(0),__builtin_return_address(0)); __asm__ volatile("");return ok; }
static struct big g;
/* All registers in use, and the spill slots are behind a big argument */
__attribute__((noinline)) long spill(int n,long*p){ struct big s=g; long a=p[0],b=p[1],c=p[2],d=p[3],e=p[4],f=p[5],h=p[7],i=p[8],j=p[9],k=p[10],l=p[11],m=p[12],o=p[13],q=p[14];
 while(n--){a+=b;b+=c;c+=d;d+=e;e+=f;f+=h;h+=i;i+=j;j+=k;k+=l;l+=m;m+=o;o+=q;q+=a;} return byval(s,a)^b^c^d^e^f^h^i^j^k^l^m^o^q; }
int main(void){ long p[15]; int i; long r; for(i=0;i<15;i++)p[i]=i*3+1;
 r=big(3,7,11,13); { long w=(3+2)+(7+1)+(11-1)+33+20+(u8)(1+3)+(u8)(2+7); if(r!=w)abort(); }
 { long a=1,b=4,c=7,d=10,e=13,f=16,G=19,h=22,ii=25,j=28,k=31,l=34,m=37,n=40,o=43; int t; for(t=0;t<5;t++){a+=b^(u8)(3+c+t);b+=c;c+=d&7;d+=e;e+=f;f+=G;G+=h;h+=ii;ii+=j;j+=k;k+=l;l+=m;m+=n;n+=o;o+=a;}
   if(many(p)!=(a^b^c^d^e^f^G^h^ii^j^k^l^m^n^o^(u8)(3+60000)))abort(); }
 g.a[5]=6; g.z=9; if(byval(g,4)!=10+36)abort();
 { long a=1,b=4,c=7,d=10,e=13,f=16,h=22,ii=25,j=28,k=31,l=34,m=37,o=40,q=43; int n; for(n=0;n<9;n++){a+=b;b+=c;c+=d;d+=e;e+=f;f+=h;h+=ii;ii+=j;j+=k;k+=l;l+=m;m+=o;o+=q;q+=a;}
   if(spill(9,p)!=((long)(unsigned char)(6+a)+9*a^b^c^d^e^f^h^ii^j^k^l^m^o^q))abort(); }
 if(dyn(100)!=(u8)(4+39999)+(u8)(9+99)+(u8)(4+100))abort();
 if(!fa()||!ra0()||!outer())abort(); return 0; }
