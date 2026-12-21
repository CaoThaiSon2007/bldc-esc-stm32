/* sim_main.c - chay NGUYEN VAN Core/Src/esc_control.c voi mo hinh mach + motor.
 * Bien dich va cach dung: xem muc 6 trong README.md
 * Mo hinh: 6 FET (Rds) + diode than (Vf), motor BEMF hinh sin, ma sat + cogging,
 * tu bus 490 uF, nguon lab gioi han dong (khong hut dong ve), RS1 + INA169 + loc RC, nhieu ADC. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esc_config.h"
#include "esc_control.h"
#include "hw.h"

#define PI 3.14159265358979
/* ---- thong so mo phong (co the doi qua dong lenh ten=gia_tri) ---- */
static double Vs = 12.0, Ilim = 2.0, Rs = 0.05;          /* nguon lab */
static double R = 0.045, L = 12e-6;                      /* moi pha */
static double Rds = 0.020, Vf = 0.75, Rd = 0.015;
static double J = 4e-6, Tc = 1.5e-3, Tcog = 1.0e-3, Tv = 2.5e-3 / 1466.0; /* N.m, N.m.s/rad */
static double th0 = 0.3, Ibuck = 0.06, Ioff = 0.0, thr_us = 1400, tend = 4.0;
static int quiet = 0; static double lock_at = -1, rl_open = 0, stop_at = -1, again_at = -1, vdrop_at = -1;

/* ---- trang thai "phan cung" ---- */
enum { PF, PH, PL, PC };
static int mode[3], moe, sd = 1, ch, tim_on, led_;
static uint16_t ccr_sh, ccr, ccr4;
static uint64_t t_tick;                                   /* 1/72 us */
static uint64_t tim_next;
static double ia[3], va[3], vbus, w, th, vlp, isup;
static int rc_new; static uint16_t rc_val;
static long shoot = 0;

void hw_power_enable(void){ sd = 0; moe = 1; }
void hw_power_kill(void){ moe = 0; sd = 1; mode[0]=mode[1]=mode[2]=PF; }
void hw_all_off(void){ mode[0]=mode[1]=mode[2]=PF; }
void hw_low_on(uint8_t p){ hw_all_off(); mode[p]=PL; }
static void setm(int p,int m){ if((mode[p]==PH&&m==PL)||(mode[p]==PL&&m==PH)) shoot++; mode[p]=m; }
void hw_apply_step(uint8_t s){
    static const int H[6]={0,0,1,1,2,2}, Lw[6]={1,2,2,0,0,1};
    for(int p=0;p<3;p++) setm(p, p==H[s]?PH:(p==Lw[s]?PL:PF)); }
void hw_complementary(void){ mode[0]=mode[1]=mode[2]=PC; }
void hw_set_ccr(uint16_t c){ ccr_sh=c; }
void hw_timer_start(uint32_t us){ tim_on=1; tim_next=t_tick+us*72ull; }
void hw_timer_next(uint32_t us){ tim_next+=us*72ull; }
void hw_timer_stop(void){ tim_on=0; }
uint16_t hw_time_us(void){ return (uint16_t)(t_tick/72); }
void hw_adc_phase(uint8_t p){ ch=p; }
int hw_rc_read(uint16_t*u){ if(!rc_new) return 0; rc_new=0; *u=rc_val; return 1; }
void hw_led(int o){ led_=o; }
uint32_t hw_lock(void){ return 0; } void hw_unlock(uint32_t k){ (void)k; }

static double sn[3], sc;                                  /* sin goc dien, cap nhat moi 2 us */
static const double KE = 30/PI/MOTOR_KV/1.7320508;       /* V.s/rad moi pha */
static double e_of(int p){ return w*KE*sn[p]; }
static double rnd(void){ return (rand()/(double)RAND_MAX-0.5); }
static uint16_t adc(double v){ double c=v/3.3*4095+rnd()*4; return c<0?0:(c>4095?4095:(uint16_t)c); }

static void plant(double dt, int on)
{
    double v[3], r[3], e[3], ib=0, T=0, vn=0; int cond[3], nc=0;
    static int k8; if((k8++&7)==0){ for(int p=0;p<3;p++) sn[p]=sin(MOTOR_POLE_PAIRS*th-p*2*PI/3); sc=sin(84*th); }
    if(!moe&&w==0&&ia[0]==0&&ia[1]==0&&ia[2]==0){ va[0]=va[1]=va[2]=0; goto supply; }
    for(int p=0;p<3;p++){
        e[p]=e_of(p); cond[p]=1; v[p]=0; r[p]=R;
        int hi=0, lo=0;
        if(moe&&!sd){ if(mode[p]==PH) hi=on; else if(mode[p]==PL) lo=1; else if(mode[p]==PC){hi=on;lo=!on;} }
        if(hi){ v[p]=vbus; r[p]+=Rds; } else if(lo){ v[p]=0; r[p]+=Rds; }
        else if(ia[p]>1e-9){ v[p]=-Vf; r[p]+=Rd; } else if(ia[p]<-1e-9){ v[p]=vbus+Vf; r[p]+=Rd; }
        else cond[p]=0;
    }
    for(int it=0;it<3;it++){                              /* pha ho co the bi diode kep */
        double s=0; nc=0; for(int p=0;p<3;p++) if(cond[p]){ s+=v[p]-r[p]*ia[p]-e[p]; nc++; }
        if(nc==0){ double m=fmin(e[0],fmin(e[1],e[2])); vn=m<-Vf? -Vf-m:0; break; } /* tha troi */
        vn=s/nc; int ch2=0;
        for(int p=0;p<3;p++) if(!cond[p]){ double x=vn+e[p];
            if(x<-Vf){ cond[p]=1; v[p]=-Vf; r[p]=R+Rd; ch2=1; } else if(x>vbus+Vf){ cond[p]=1; v[p]=vbus+Vf; r[p]=R+Rd; ch2=1; } }
        if(!ch2) break;
    }
    for(int p=0;p<3;p++){
        if(nc<2||!cond[p]){ ia[p]=0; va[p]=vn+e[p]; continue; }
        double old=ia[p]; ia[p]+=dt/L*(v[p]-r[p]*ia[p]-e[p]-vn);
        int hi=moe&&!sd&&mode[p]==PH&&on, lo=moe&&!sd&&mode[p]==PL;
        if(!hi&&!lo&&mode[p]!=PC&&old*ia[p]<0) ia[p]=0;   /* diode tat */
        va[p]=v[p]-(r[p]-R)*ia[p];
        if(v[p]>vbus*0.5) ib+=ia[p];
    }
    { double s=ia[0]+ia[1]+ia[2]; int k=0; for(int p=0;p<3;p++) if(ia[p]!=0) k++; if(k) for(int p=0;p<3;p++) if(ia[p]!=0) ia[p]-=s/k; }
    for(int p=0;p<3;p++) T+=KE*sn[p]*ia[p];
    T-=Tcog*sc; T-=Tv*w;
    if(fabs(w)<0.5&&fabs(T)<Tc) w=0; else { double nw=w+dt/J*(T-(w>0?Tc:(w<0?-Tc:(T>0?Tc:-Tc)))); if(w*nw<0) nw=0; w=nw; }
    if(lock_at>=0 && t_tick/72e6>lock_at) w=0;
    th+=w*dt;
supply:
    /* nguon lab: khong hut dong ve, gioi han dong */
    isup=(Vs-vbus)/Rs; if(isup<0) isup=0; if(isup>Ilim) isup=Ilim;
    vbus+=dt/490e-6*(isup-ib-Ibuck);
    double vs=isup*0.010+Ioff*0.010, io=vs>0? vs/1022.0:0; /* INA169 */
    double vt=rl_open>0? 2.4 : io*20000.0; vlp+=dt/94e-6*(vt-vlp);
}

int main(int c,char**a)
{
    struct{const char*n;double*v;}P[]={{"Vs",&Vs},{"Ilim",&Ilim},{"R",&R},{"L",&L},{"J",&J},{"Tc",&Tc},{"Tcog",&Tcog},{"Vf",&Vf},{"th0",&th0},{"Ioff",&Ioff},{"thr",&thr_us},{"tend",&tend},{"lock",&lock_at},{"rlopen",&rl_open},{"stop",&stop_at},{"again",&again_at},{"vdrop",&vdrop_at}};
    double lost=-1;
    for(int i=1;i<c;i++){ char*q=strchr(a[i],'='); if(!q){quiet=1;continue;} *q=0; int ok=0;
        for(unsigned k=0;k<sizeof P/sizeof*P;k++) if(!strcmp(a[i],P[k].n)){*P[k].v=atof(q+1);ok=1;}
        if(!strcmp(a[i],"lost")){lost=atof(q+1);ok=1;} if(!ok){fprintf(stderr,"khong ro %s\n",a[i]);return 2;} }
    th=th0/MOTOR_POLE_PAIRS; vbus=0; esc_init();
    const int DT=18; double dt=DT/72e6;                   /* 0,25 us */
    uint64_t N=(uint64_t)(tend*72e6/DT); int cnt=0; uint64_t ms=0; double ip=0, rms=0; long nr=0; double wsum=0,bs=0; long nw=0; int prev=-1; double wmin=1e9,wmax=0;
    if(!quiet) printf("t_s,state,fault,vbus,ibus_A,duty,rpm_cmd,rpm_that,ipha_dinh_A,rpm_coast\n");
    for(uint64_t n=0;n<N;n++){
        t_tick=n*DT; double t=t_tick/72e6;
        if(vdrop_at>=0&&t>vdrop_at) Vs=10.0;
        if(cnt==0){ ccr=ccr_sh; int x=ccr/2; if(x<(int)CCR_SETTLE)x=CCR_SETTLE; if(x>(int)ccr-(int)CCR_SAMPLE)x=ccr-CCR_SAMPLE; if(x<1)x=1; if(ccr==0)x=PWM_PERIOD/2; ccr4=x; }
        plant(dt, cnt<ccr);
        for(int p=0;p<3;p++) if(fabs(ia[p])>ip) ip=fabs(ia[p]);
        if(esc.state==ST_RUN&&t>tend-0.5){ rms+=ia[0]*ia[0]; nr++; wsum+=w; bs+=isup; nw++; if(w<wmin)wmin=w; if(w>wmax)wmax=w; }
        if(cnt<=ccr4&&ccr4<cnt+DT){ double vb=0,f[3]; for(int p=0;p<3;p++){ vb+=va[p]/3; }
            for(int p=0;p<3;p++) f[p]=(va[p]+vb/11.0*1.0)/12.0; /* 10k tu pha + 10k tu COM, 1k xuong GND */
            static double bsi; bsi=vlp; esc_adc_sample(adc(f[ch]),adc(vb/11),adc(bsi),adc(vbus/11)); }
        cnt+=DT; if(cnt>=(int)PWM_PERIOD) cnt=0;
        if(tim_on&&t_tick>=tim_next) esc_step_timer();
        if(n%(72000/DT)==0){ ms++;
            if(ms%20==0&&!(lost>=0&&t>lost)){ rc_new=1; rc_val=(t<1.6)?1000:(uint16_t)thr_us; if(stop_at>=0&&t>stop_at&&!(again_at>=0&&t>again_at)) rc_val=1000; }
            esc_tick_1ms();
            if((int)esc.state!=prev||(ms%250==0)){ prev=esc.state;
                if(!quiet) printf("%.3f,%d,%d,%.2f,%.3f,%.4f,%.0f,%.0f,%.2f,%.0f\n",t,esc.state,esc.fault,vbus,esc.ibus_ma/1000,esc.duty,esc.rpm_cmd,w*30/PI,ip,esc.rpm_coast);
                ip=0; } }
    }
    double rpm=nw?wsum/nw*30/PI:0;
    printf("KQ state=%d fault=%d rpm_cmd=%.0f rpm_that=%.0f (%.0f-%.0f) Ipha_rms=%.2f Ipha_dinh=%.2f Ibus=%.2f rpm_before=%.0f rpm_coast=%.0f shoot=%ld %s\n",esc.state,esc.fault,esc.rpm_cmd,rpm,nw?wmin*30/PI:0,nw?wmax*30/PI:0,nr?sqrt(rms/nr):0,ip,nw?bs/nw:0,esc.rpm_before,esc.rpm_coast,shoot,
        (esc.state==ST_RUN&&fabs(rpm-esc.rpm_cmd)<0.03*esc.rpm_cmd)?"DONG_BO":"KHONG_DONG_BO");
    return 0;
}
