/* Il minimo di libreria di supporto: divisioni e copie di memoria. */
typedef unsigned u; typedef unsigned long long ull;
__attribute__((section(".iwram.div"),used)) static u udiv(u n,u d,u*rem){
  u q=0,b=1; if(!d){*rem=n;return 0;}
  while(d<n && !(d&0x80000000u)){d<<=1;b<<=1;}
  while(b){ if(n>=d){n-=d;q|=b;} d>>=1;b>>=1; }
  *rem=n; return q;
}
u __aeabi_uidiv(u n,u d){u r;return udiv(n,d,&r);}
int __aeabi_idiv(int n,int d){u r,q=udiv(n<0?-(u)n:(u)n,d<0?-(u)d:(u)d,&r);return (n<0)^(d<0)?-(int)q:(int)q;}
ull __aeabi_uidivmod(u n,u d){u r,q=udiv(n,d,&r);return (ull)r<<32|q;}
ull __aeabi_idivmod(int n,int d){u r,q=udiv(n<0?-(u)n:(u)n,d<0?-(u)d:(u)d,&r);
  if((n<0)^(d<0))q=-q; if(n<0)r=-r; return (ull)r<<32|q;}
void __aeabi_memcpy(void*d,const void*s,u n){char*a=d;const char*b=s;while(n--)*a++=*b++;}
void __aeabi_memcpy4(void*d,const void*s,u n){__aeabi_memcpy(d,s,n);}
void __aeabi_memcpy8(void*d,const void*s,u n){__aeabi_memcpy(d,s,n);}
void __aeabi_memset(void*d,u n,int c){char*a=d;while(n--)*a++=c;}
void __aeabi_memclr(void*d,u n){__aeabi_memset(d,n,0);}
void __aeabi_memclr4(void*d,u n){__aeabi_memset(d,n,0);}
void __aeabi_memclr8(void*d,u n){__aeabi_memset(d,n,0);}
void*memcpy(void*d,const void*s,__SIZE_TYPE__ n){__aeabi_memcpy(d,s,n);return d;}
void*memset(void*d,int c,__SIZE_TYPE__ n){__aeabi_memset(d,n,c);return d;}
/* in modalita' ARM il compilatore usa UMULL, quindi non richiama se stesso */
ull __aeabi_lmul(ull a,ull b){return a*b;}
/* LZ4 a blocco semplice, dalla cartuccia alla EWRAM (finale). Gira in ARM dalla IWRAM. */
__attribute__((section(".iwram.lz"),used,noinline)) void lz4(const unsigned char*s,const unsigned char*end,unsigned char*d){
  for(;;){ unsigned t=*s++,n=t>>4; if(n==15){unsigned c;do{c=*s++;n+=c;}while(c==255);} 
    while(n>=4){d[0]=s[0];d[1]=s[1];d[2]=s[2];d[3]=s[3];d+=4;s+=4;n-=4;} while(n--)*d++=*s++;
    if(s>=end)return; unsigned o=s[0]|s[1]<<8; s+=2; const unsigned char*m=d-o; n=t&15; if(n==15){unsigned c;do{c=*s++;n+=c;}while(c==255);} n+=4;
    while(n>=4){d[0]=m[0];d[1]=m[1];d[2]=m[2];d[3]=m[3];d+=4;m+=4;n-=4;} while(n--)*d++=*m++; } }
