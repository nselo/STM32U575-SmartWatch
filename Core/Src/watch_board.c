/* Group5 board support. I2C1 is accessed only in the foreground. */
#include "watch_board.h"
#include "main.h"
#include "i2c.h"
#include "rtc.h"
#include "user_app.h"
#include "bsp_sht20.h"
#include "max30102.h"
#include <math.h>
#include <string.h>

enum { TOUCH=0x38, MPU_ADDR=0x69, AP=0x1e, MAX_ADDR=I2C_WRITE_ADDR/2, TIMEOUT=6 };
static WatchOutputs outputs;
/* PC6, 20 ms periods. SysTick is the only writer of the phase. */
static volatile uint32_t demand;
void watch_fan_tick(void)
{
    static unsigned phase,boost;
    uint32_t target=demand;
    if(!target){phase=boost=0;return;}
    if(target&256U){
        boost=350;
        demand=target&255U;
    }
    GPIOC->BSRR=(boost || phase<(target&255U)) ? GPIO_PIN_6 : ((uint32_t)GPIO_PIN_6<<16);
    if(boost) --boost;
    if(++phase==20) phase=0;
}
static uint32_t clickStart;
static int clicking;
static WatchEnvironment env={-999,-999,-999};

uint32_t watch_ms(void) { return HAL_GetTick(); }

static int rd(uint8_t dev,uint8_t reg,uint8_t *dst,uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1,dev<<1,reg,I2C_MEMADD_SIZE_8BIT,dst,len,TIMEOUT)==HAL_OK;
}
static int wr(uint8_t dev,uint8_t reg,uint8_t v)
{
    return HAL_I2C_Mem_Write(&hi2c1,dev<<1,reg,I2C_MEMADD_SIZE_8BIT,&v,1,TIMEOUT)==HAL_OK;
}

int watch_touch(int32_t *x,int32_t *y)
{
    /* FT6336G TD_STATUS, P1_XH/XL and P1_YH/YL in one transaction. */
    uint8_t b[5];
    if(!rd(TOUCH,2,b,5) || !(b[0]&15) || (b[1]>>6)==1) return 0;
    int px=((b[1]&15)<<8)|b[2], py=((b[3]&15)<<8)|b[4];
    if(px>=240 || py>=320) return 0;
    *x=319-py;
    *y=px;
    return 1;
}

void watch_init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef io={0};
    io.Pin=GPIO_PIN_6|GPIO_PIN_4|GPIO_PIN_7|GPIO_PIN_13;
    io.Mode=GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_WritePin(GPIOC,io.Pin,GPIO_PIN_RESET);
    HAL_GPIO_Init(GPIOC,&io);
    io.Pin=LCD_RST_Pin;
    HAL_GPIO_Init(LCD_RST_GPIO_Port,&io);
    /* Poll FT6336G from sampleTouch instead of sharing I2C with EXTI. */
    HAL_NVIC_DisableIRQ(EXTI5_IRQn);
}

WatchOutputs watch_get_outputs(void) { return outputs; }
void watch_apply(WatchOutputs s)
{
    if(s.fan<0 || s.fan>100) return;
    if(s.fan!=outputs.fan){
        uint32_t mask=__get_PRIMASK();
        __disable_irq();
        if(!s.fan){
            demand=0;
            HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6,GPIO_PIN_RESET);
        } else {
            /* Keep the startup flag across rapid slider changes. */
            demand=(s.fan+4)/5 | (outputs.fan ? (demand&256U) : 256U);
        }
        __set_PRIMASK(mask);
    }
    outputs=s;
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,(s.beep||clicking)?GPIO_PIN_SET:GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,s.motor?GPIO_PIN_SET:GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_4,s.led1?GPIO_PIN_SET:GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,s.led3?GPIO_PIN_SET:GPIO_PIN_RESET);
}

void watch_click(void)
{
    clickStart=watch_ms();
    clicking=1;
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,GPIO_PIN_SET);
}
void watch_service(void)
{
    if(clicking && watch_ms()-clickStart>=35) {
        clicking=0;
        HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,outputs.beep?GPIO_PIN_SET:GPIO_PIN_RESET);
    }
}

int watch_clock(int *d)
{
    RTC_TimeTypeDef t={0};
    RTC_DateTypeDef a={0};
    if(HAL_RTC_GetTime(&hrtc,&t,RTC_FORMAT_BIN)!=HAL_OK ||
       HAL_RTC_GetDate(&hrtc,&a,RTC_FORMAT_BIN)!=HAL_OK) return -1;
    d[0]=2000+a.Year; d[1]=a.Month; d[2]=a.Date;
    d[3]=t.Hours; d[4]=t.Minutes;
    return t.Seconds;
}
int watch_set_clock(const int *d)
{
    return watch_set_seconds(d,0);
}
int watch_set_seconds(const int *d,int seconds)
{
    if(seconds<0 || seconds>59) return 0;
    static const int shift[]={0,3,2,5,0,3,5,1,4,6,2,4};
    if(d[0]<2000 || d[0]>2099 || d[1]<1 || d[1]>12 || d[2]<1 || d[2]>31 ||
       d[3]<0 || d[3]>23 || d[4]<0 || d[4]>59) return 0;
    int y=d[0]-(d[1]<3);
    int week=(y+y/4-y/100+y/400+shift[d[1]-1]+d[2])%7;
    RTC_DateTypeDef a={0};
    a.Year=d[0]-2000; a.Month=d[1]; a.Date=d[2]; a.WeekDay=week?week:7;
    RTC_TimeTypeDef t={0};
    t.Hours=d[3]; t.Minutes=d[4]; t.Seconds=seconds;
    if(HAL_RTC_SetDate(&hrtc,&a,RTC_FORMAT_BIN)!=HAL_OK ||
       HAL_RTC_SetTime(&hrtc,&t,RTC_FORMAT_BIN)!=HAL_OK) return 0;
    Update_System_Time();
    return 1;
}

/* Static tilt only. No DMP load or gyro integration needed. */
int watch_level(int *x10,int *y10,int calibrate)
{
    static uint8_t addr;
    static uint32_t last;
    static int ready,ox,oy,ax,ay;
    uint32_t now=watch_ms();
    uint8_t b[6];
    if(!addr) {
        if(last && now-last<800) return 0;
        last=now;
        for(int a=MPU_ADDR;a>=0x68;--a) {
            if(rd(a,0x75,b,1) && (b[0]&0x7e)==0x68 &&
               wr(a,0x6b,1) && wr(a,0x1a,4) && wr(a,0x1c,0)) {addr=a;break;}
        }
        return 0;
    }
    if(now-last>=40) {
        last=now;
        if(!rd(addr,0x3b,b,6)) {addr=0;ready=0;return 0;}
        float x=(int16_t)((b[0]<<8)|b[1]), y=(int16_t)((b[2]<<8)|b[3]);
        float z=(int16_t)((b[4]<<8)|b[5]);
        if(x*x+y*y+z*z<1000000.f) {ready=0;return 0;}
        int u=(int)roundf(572.9578f*atan2f(x,sqrtf(y*y+z*z)));
        int v=(int)roundf(572.9578f*atan2f(y,sqrtf(x*x+z*z)));
        ax=ready?(ax*3+u)/4:u;
        ay=ready?(ay*3+v)/4:v;
        ready=1;
    }
    if(!ready) return 0;
    if(calibrate){ox=ax;oy=ay;}
    *x10=ax-ox; *y10=ay-oy;
    return 1;
}

static int sht_read(uint16_t *value)
{
    uint8_t b[3],crc=0;
    if(HAL_I2C_Master_Receive(&hi2c1,SHT20_ADDR_READ,b,3,TIMEOUT)!=HAL_OK) return 0;
    for(int i=0;i<2;i++){
        crc^=b[i];
        for(int k=0;k<8;k++) crc=(uint8_t)((crc<<1)^((crc&128)?0x31:0));
    }
    *value=((b[0]<<8)|b[1])&0xfffc;
    return crc==b[2];
}
WatchEnvironment watch_environment(void)
{
    static uint32_t last,alsTime;
    static int phase,alsOn;
    uint32_t now=watch_ms();
    uint16_t raw;
    uint8_t b[2],cmd;
    if(!alsOn && (!alsTime || now-alsTime>=1000)){
        alsTime=now;
        /* AP3216C ALS only, range 0 = 0.35 lux per count. */
        alsOn=wr(AP,0x10,0) && wr(AP,0,1);
    } else if(alsOn && now-alsTime>=400){
        alsTime=now;
        if(rd(AP,0x0c,b,2)) env.lux=(((b[1]<<8)|b[0])*35+50)/100;
        else {env.lux=-999;alsOn=0;}
    }
    if(!phase && (!last || now-last>=1000)){
        last=now;
        cmd=SHT20_NOHOLD_M_READ_T;
        if(HAL_I2C_Master_Transmit(&hi2c1,SHT20_ADDR_WRITE,&cmd,1,TIMEOUT)==HAL_OK) phase=1;
        else env.temperature10=env.humidity=-999;
    } else if(phase==1 && now-last>=95){
        env.temperature10=sht_read(&raw)?(int)roundf(1757.2f*raw/65536.f-468.5f):-999;
        cmd=SHT20_NOHOLD_M_READ_RH;
        last=now;
        phase=HAL_I2C_Master_Transmit(&hi2c1,SHT20_ADDR_WRITE,&cmd,1,TIMEOUT)==HAL_OK?2:0;
        if(!phase) env.humidity=-999;
    } else if(phase==2 && now-last>=40){
        last=now;
        phase=0;
        if(sht_read(&raw)){
            int rh=(125*raw+32768)/65536-6;
            env.humidity=rh<0?0:(rh>100?100:rh);
        } else env.humidity=-999;
    }
    return env;
}

/* Course MAXREFDES117 algorithm uses 200 samples at 100 Hz. */
extern void maxim_heart_rate_and_oxygen_saturation(uint32_t*,int32_t,uint32_t*,int32_t*,int8_t*,int32_t*,int8_t*);
static WatchPulse pulse;
static uint32_t ir[200],red[200],lastRead;
static int count,active;
static void clear_window(void)
{
    count=0;
    memset(&pulse,0,sizeof pulse);
}
int watch_sampling(void){return active;}
int watch_measure(int enable)
{
    uint8_t id;
    clear_window();
    if(active) wr(MAX_ADDR,9,0x80);
    active=0;
    if(!enable || !rd(MAX_ADDR,0xff,&id,1) || id!=0x15 || !wr(MAX_ADDR,9,0x80)) return 0;
    static const uint8_t config[][2]={
        {4,0},{5,0},{6,0},{8,0x10},{10,0x27},{12,0x24},{13,0x24},{9,3}
    };
    for(unsigned i=0;i<sizeof config/sizeof config[0];i++)
        if(!wr(MAX_ADDR,config[i][0],config[i][1])) return 0;
    lastRead=watch_ms();
    active=1;
    return 1;
}
static uint32_t adc(const uint8_t *p)
{
    return ((p[0]&3U)<<16)|(p[1]<<8)|p[2];
}
static void analyze(void)
{
    int32_t oxygen,rate;
    int8_t goodOxygen,goodRate;
    maxim_heart_rate_and_oxygen_saturation(ir,200,red,&oxygen,&goodOxygen,&rate,&goodRate);
    pulse.bpm=goodRate && rate>=35 && rate<=220 ? rate:0;
    pulse.spo2=goodOxygen && oxygen>=70 && oxygen<=100 ? oxygen:0;
    memmove(ir,ir+50,150*sizeof *ir);
    memmove(red,red+50,150*sizeof *red);
    count=150;
}
const WatchPulse *watch_pulse(void)
{
    uint8_t b[96];
    if(!active) return &pulse;
    if(watch_ms()-lastRead>300 || !rd(MAX_ADDR,4,b,3) || b[1]){
        watch_measure(0);
        return &pulse;
    }
    int n=(b[0]-b[2])&31;
    if(!n) return &pulse;
    if(n>16) n=16;
    if(!rd(MAX_ADDR,7,b,6*n)){
        watch_measure(0);
        return &pulse;
    }
    lastRead=watch_ms();
    for(int i=0;i<n;i++){
        uint32_t v=adc(b+6*i+3);
        if(v<10000 || v>=262140){clear_window();continue;}
        red[count]=adc(b+6*i);
        ir[count++]=v;
        if(count==200) analyze();
    }
    if(count>=92){
        uint32_t lo=262144,hi=0;
        for(int i=count-92;i<count;i++){
            if(ir[i]<lo) lo=ir[i];
            if(ir[i]>hi) hi=ir[i];
        }
        for(int i=0;i<92;i++) pulse.wave[i]=(ir[count-92+i]-lo)*24/(hi-lo+1);
    }
    return &pulse;
}
