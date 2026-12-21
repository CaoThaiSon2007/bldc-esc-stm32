/* hw_f103.c - cau hinh thanh ghi STM32F103C8T6 (RM0008) va cac ham trong hw.h
 *
 *  TIM1  PWM 20 kHz, CH1-3 = HINA/B/C (PA8/9/10), CH1N-3N = LINA/B/C (PB13/14/15)
 *        OC4REF -> TRGO kich ADC (khong can MOE, khong dung chan PA11)
 *  TIM2  1 us, CC1 hen buoc chuyen mach
 *  TIM3  1 kHz, vong dieu khien + bao ve
 *  TIM4  PWM input PB6, do xung ga
 *  ADC1+ADC2 injected dong thoi: (pha tha noi, FBCOMMON) roi (ISENSE, VSENSE) */
#include "stm32f1xx.h"
#include "esc_config.h"
#include "esc_control.h"
#include "hw.h"

void _init(void);

#define SD_OFF()  (GPIOB->BSRR = GPIO_BSRR_BS12)   /* /SD = HIGH: khoa ca 3 IR2113 */
#define SD_ON()   (GPIOB->BSRR = GPIO_BSRR_BR12)

/* Ham dau tien chay sau reset: khoa driver truoc moi viec khac */
void SystemInit(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN | RCC_APB2ENR_AFIOEN;
    (void)RCC->APB2ENR;
    SD_OFF();                                       /* dat muc HIGH truoc roi moi doi sang output */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 16)) | (0x2u << 16);   /* PB12 output push-pull 2 MHz */
}

/* Thach anh 8 MHz x 9 = 72 MHz. Thach anh hong thi dung tai day, /SD van HIGH */
static void clock_init(void)
{
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY)) { }
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
    RCC->CFGR = RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9       /* HSE x9 */
              | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_ADCPRE_DIV6; /* APB1 36 MHz, ADC 12 MHz */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) { }
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN | RCC_APB2ENR_ADC1EN | RCC_APB2ENR_ADC2EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN | RCC_APB1ENR_TIM3EN | RCC_APB1ENR_TIM4EN | RCC_APB1ENR_USART3EN;
    (void)RCC->APB1ENR;
}

static void delay_us(uint32_t us) { for (volatile uint32_t n = us * 8u; n; n--) { } }

/* ---- TIM1: 6 kenh PWM ------------------------------------------------ */
#define OCM_PWM1    6u    /* cao khi CNT < CCR */
#define OCM_PWM2    7u
#define OCM_ACTIVE  5u    /* ep OCxREF = 1 */
#define OCM_LOW     4u    /* ep OCxREF = 0 */

/* Trang thai 1 pha -> (OCxM, CCxE, CCxNE), theo bang muc 3.1b cua ke hoach */
typedef enum { PH_FLOAT, PH_HIGH_PWM, PH_LOW_ON, PH_COMPL } phase_mode_t;

static void set_phases(phase_mode_t a, phase_mode_t b, phase_mode_t c)
{
    static const uint8_t ocm[4] = { OCM_LOW, OCM_PWM1, OCM_ACTIVE, OCM_PWM1 };
    static const uint8_t en[4]  = { 0x1u, 0x1u, 0x4u, 0x5u };      /* bit0 = CCxE, bit2 = CCxNE */
    uint32_t k = hw_lock();
    TIM1->CCMR1 = TIM_CCMR1_OC1PE | ((uint32_t)ocm[a] << TIM_CCMR1_OC1M_Pos)
                | TIM_CCMR1_OC2PE | ((uint32_t)ocm[b] << TIM_CCMR1_OC2M_Pos);
    TIM1->CCMR2 = TIM_CCMR2_OC3PE | ((uint32_t)ocm[c] << TIM_CCMR2_OC3M_Pos)
                | TIM_CCMR2_OC4PE | (OCM_PWM2 << TIM_CCMR2_OC4M_Pos);
    TIM1->CCER  = ((uint32_t)en[a] << 0) | ((uint32_t)en[b] << 4) | ((uint32_t)en[c] << 8);
    TIM1->EGR   = TIM_EGR_COMG;     /* CCPC = 1: ca 3 pha doi cung mot luc */
    hw_unlock(k);
}

static void tim1_init(void)
{
    TIM1->PSC  = 0;
    TIM1->ARR  = PWM_PERIOD - 1u;
    TIM1->CR1  = TIM_CR1_ARPE;
    TIM1->BDTR = PWM_DTG | TIM_BDTR_OSSR | TIM_BDTR_OSSI;           /* MOE = 0 */
    TIM1->CR2  = TIM_CR2_CCPC | TIM_CR2_MMS;                        /* MMS = 111: OC4REF -> TRGO */
    set_phases(PH_FLOAT, PH_FLOAT, PH_FLOAT);
    hw_set_ccr(0);
    TIM1->EGR  = TIM_EGR_UG;
    /* Chi noi chan ra TIM1 sau khi timer da giu muc 0 */
    GPIOA->CRH = (GPIOA->CRH & ~0x00000FFFu) | 0x00000BBBu;         /* PA8-10  AF push-pull 50 MHz */
    GPIOB->CRH = (GPIOB->CRH & ~0xFFF00000u) | 0xBBB00000u;         /* PB13-15 AF push-pull 50 MHz */
    TIM1->CR1 |= TIM_CR1_CEN;
}

void hw_all_off(void)       { set_phases(PH_FLOAT, PH_FLOAT, PH_FLOAT); }
void hw_complementary(void) { set_phases(PH_COMPL, PH_COMPL, PH_COMPL); }

void hw_low_on(uint8_t p)
{
    set_phases(p == 0u ? PH_LOW_ON : PH_FLOAT, p == 1u ? PH_LOW_ON : PH_FLOAT, p == 2u ? PH_LOW_ON : PH_FLOAT);
}

void hw_apply_step(uint8_t step)
{
    switch (step) {                 /*  pha A        pha B        pha C  */
    case 0:  set_phases(PH_HIGH_PWM, PH_LOW_ON,   PH_FLOAT);    break;
    case 1:  set_phases(PH_HIGH_PWM, PH_FLOAT,    PH_LOW_ON);   break;
    case 2:  set_phases(PH_FLOAT,    PH_HIGH_PWM, PH_LOW_ON);   break;
    case 3:  set_phases(PH_LOW_ON,   PH_HIGH_PWM, PH_FLOAT);    break;
    case 4:  set_phases(PH_LOW_ON,   PH_FLOAT,    PH_HIGH_PWM); break;
    case 5:  set_phases(PH_FLOAT,    PH_LOW_ON,   PH_HIGH_PWM); break;
    default: hw_all_off(); break;
    }
}

void hw_set_ccr(uint16_t ccr)
{
    /* Lay mau ADC giua xung ON, cach suon len it nhat 2 us neu xung du rong */
    uint32_t s = ccr / 2u;
    if (ccr == 0u) s = PWM_PERIOD / 2u;
    else {
        if (s < CCR_SETTLE) s = CCR_SETTLE;
        if (s + CCR_SAMPLE > ccr) s = ccr > CCR_SAMPLE ? ccr - CCR_SAMPLE : 1u;
    }
    TIM1->CCR1 = ccr; TIM1->CCR2 = ccr; TIM1->CCR3 = ccr;
    TIM1->CCR4 = s;
}

void hw_power_kill(void)
{
    SD_OFF();
    TIM1->BDTR &= ~TIM_BDTR_MOE;    /* OSSI = 1: ca 6 ngo ra bi keo ve 0 */
    hw_all_off();
}

void hw_power_enable(void)
{
#if ESC_TEST_MODE != TEST_MODE_SENSOR   /* che do SENSOR: khong co duong nao bat FET */
#if ESC_TEST_MODE != TEST_MODE_COMPLEMENTARY
    hw_all_off();
#endif
    SD_ON();                        /* IR2113 nho trang thai tat toi suon len ke tiep cua HIN/LIN */
    delay_us(5);
    TIM1->BDTR |= TIM_BDTR_MOE;
#endif
}

/* ---- TIM2: hen gio 1 us ---------------------------------------------- */
static void tim2_init(void)
{
    TIM2->PSC = 71u; TIM2->ARR = 0xFFFFu; TIM2->EGR = TIM_EGR_UG; TIM2->CR1 = TIM_CR1_CEN;
}
void hw_timer_start(uint32_t us)
{
    TIM2->CCR1 = (uint16_t)(TIM2->CNT + us);
    TIM2->SR = ~TIM_SR_CC1IF;
    TIM2->DIER = TIM_DIER_CC1IE;
}
void hw_timer_next(uint32_t us) { TIM2->CCR1 = (uint16_t)(TIM2->CCR1 + us); }
void hw_timer_stop(void)        { TIM2->DIER = 0; TIM2->SR = ~TIM_SR_CC1IF; NVIC_ClearPendingIRQ(TIM2_IRQn); }
uint16_t hw_time_us(void)       { return (uint16_t)TIM2->CNT; }

void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_CC1IF) && (TIM2->DIER & TIM_DIER_CC1IE)) {
        TIM2->SR = ~TIM_SR_CC1IF;
        esc_step_timer();
    }
}

/* ---- TIM3: 1 kHz ------------------------------------------------------ */
static volatile uint8_t alive_tick, alive_adc;

static void tim3_init(void)
{
    TIM3->PSC = 71u; TIM3->ARR = 999u; TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0; TIM3->DIER = TIM_DIER_UIE; TIM3->CR1 = TIM_CR1_CEN;
}
void TIM3_IRQHandler(void)
{
    TIM3->SR = ~TIM_SR_UIF;
    alive_tick = 1;
    esc_tick_1ms();
}

/* ---- TIM4: PWM input PB6 --------------------------------------------- */
static void tim4_init(void)
{
    GPIOB->CRL = (GPIOB->CRL & ~(0xFu << 24)) | (0x8u << 24);       /* PB6 input co tro keo */
    GPIOB->BSRR = GPIO_BSRR_BR6;                                    /* keo xuong: rut day ga = muc 0 */
    TIM4->PSC = 71u; TIM4->ARR = 0xFFFFu;
    TIM4->CCMR1 = (1u << TIM_CCMR1_CC1S_Pos) | (2u << TIM_CCMR1_CC2S_Pos)      /* CC1, CC2 cung doc TI1 */
                | (3u << TIM_CCMR1_IC1F_Pos) | (3u << TIM_CCMR1_IC2F_Pos);
    TIM4->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P;     /* CC1 suon len, CC2 suon xuong */
    TIM4->SMCR = (5u << TIM_SMCR_TS_Pos) | (4u << TIM_SMCR_SMS_Pos);/* suon len TI1 -> dem lai tu 0 */
    TIM4->EGR = TIM_EGR_UG; TIM4->SR = 0;
    TIM4->CR1 = TIM_CR1_CEN;
}
int hw_rc_read(uint16_t *ton_us)
{
    if (!(TIM4->SR & TIM_SR_CC1IF)) return 0;
    uint32_t period = TIM4->CCR1;                                   /* doc CCR1 xoa luon CC1IF */
    *ton_us = (uint16_t)TIM4->CCR2;
    return period > 2500u && period < 30000u;                       /* 33-400 Hz */
}

/* ---- ADC1 + ADC2 ------------------------------------------------------ */
static volatile uint8_t adc_ch = 3u;                                /* IN3/4/5 = FBA/FBB/FBC */

static uint32_t jsqr(uint32_t first, uint32_t second)               /* 2 kenh: dung JSQ3, JSQ4 */
{
    return (1u << ADC_JSQR_JL_Pos) | (first << ADC_JSQR_JSQ3_Pos) | (second << ADC_JSQR_JSQ4_Pos);
}
static void adc_one(ADC_TypeDef *a, uint32_t jextsel)
{
    a->SMPR2 = 0x00009249u;                                         /* IN0-IN5 (ma 001): 7,5 chu ky */
    a->CR2 = ADC_CR2_ADON;
    delay_us(10);
    a->CR2 |= ADC_CR2_RSTCAL; while (a->CR2 & ADC_CR2_RSTCAL) { }
    a->CR2 |= ADC_CR2_CAL;    while (a->CR2 & ADC_CR2_CAL) { }
    a->CR1 |= ADC_CR1_SCAN;
    a->CR2 |= ADC_CR2_JEXTTRIG | (jextsel << ADC_CR2_JEXTSEL_Pos);
}
static void adc_init(void)
{
    GPIOA->CRL &= ~0x00FFFFFFu;                                     /* PA0-PA5 analog */
    adc_one(ADC2, 7u);                                              /* slave: JSWSTART theo RM0008 */
    adc_one(ADC1, 0u);                                              /* master: TIM1_TRGO */
    ADC1->CR1 |= 5u << ADC_CR1_DUALMOD_Pos;                         /* injected dong thoi */
    ADC2->JSQR = jsqr(2u, 1u);                                      /* FBCOMMON, VSENSE */
    ADC1->JSQR = jsqr(adc_ch, 0u);                                  /* FBx, ISENSE */
    ADC1->SR = 0; ADC2->SR = 0;
    ADC1->CR1 |= ADC_CR1_JEOCIE;
}
/* Chi goi trong ngat ADC: luc do khong co lan chuyen doi nao dang chay */
void hw_adc_phase(uint8_t phase) { adc_ch = (uint8_t)(3u + phase); ADC1->JSQR = jsqr(adc_ch, 0u); }

void ADC1_2_IRQHandler(void)
{
    if (!(ADC1->SR & ADC_SR_JEOC)) return;
    uint16_t fb = (uint16_t)ADC1->JDR1, is = (uint16_t)ADC1->JDR2;
    uint16_t com = (uint16_t)ADC2->JDR1, vs = (uint16_t)ADC2->JDR2;
    ADC1->SR = ~(ADC_SR_JEOC | ADC_SR_JSTRT);
    ADC2->SR = ~(ADC_SR_JEOC | ADC_SR_JSTRT);
    alive_adc = 1;
    esc_adc_sample(fb, com, is, vs);
}

/* ---- LED, USART3 (PB10 TX, 115200 8N1, tuy chon), watchdog ------------ */
void hw_led(int on) { GPIOC->BSRR = on ? GPIO_BSRR_BR13 : GPIO_BSRR_BS13; }  /* LED sang muc thap */

static void misc_init(void)
{
    GPIOC->CRH = (GPIOC->CRH & ~(0xFu << 20)) | (0x2u << 20);       /* PC13 output */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 8)) | (0xBu << 8);         /* PB10 AF push-pull */
    USART3->BRR = 36000000u / 115200u;
    USART3->CR1 = USART_CR1_UE | USART_CR1_TE;
}
void hw_putc(char c) { while (!(USART3->SR & USART_SR_TXE)) { } USART3->DR = (uint8_t)c; }

/* Watchdog ~50 ms: CPU treo hoac bi dung o breakpoint -> reset -> /SD ve HIGH */
void hw_watchdog_start(void)
{
    DBGMCU->CR &= ~DBGMCU_CR_DBG_IWDG_STOP;
    IWDG->KR = 0xCCCCu;                                             /* bat truoc de co xung LSI */
    IWDG->KR = 0x5555u; IWDG->PR = 0u; IWDG->RLR = 500u;            /* 40 kHz / 4 / 500 */
    while (IWDG->SR) { }
    IWDG->KR = 0xAAAAu;
}
void hw_watchdog_feed(void)
{
    if (alive_tick && alive_adc) { alive_tick = alive_adc = 0; IWDG->KR = 0xAAAAu; }
}

uint32_t hw_lock(void)         { uint32_t k = __get_PRIMASK(); __disable_irq(); return k; }
void     hw_unlock(uint32_t k) { __set_PRIMASK(k); }

void hw_init(void)
{
    clock_init();
    misc_init();
    tim1_init();
    tim2_init();
    tim4_init();
    adc_init();
}
void hw_start(void)
{
    NVIC_SetPriorityGrouping(3u);                                   /* 4 bit uu tien ngat */
    NVIC_SetPriority(TIM2_IRQn, 0);   NVIC_EnableIRQ(TIM2_IRQn);
    NVIC_SetPriority(ADC1_2_IRQn, 1); NVIC_EnableIRQ(ADC1_2_IRQn);
    NVIC_SetPriority(TIM3_IRQn, 2);   NVIC_EnableIRQ(TIM3_IRQn);
    tim3_init();
}

/* Chuong trinh C thuan, khong can ham khoi tao cua thu vien */
void _init(void) { }

/* Loi CPU: khoa driver roi dung, watchdog se reset */
void HardFault_Handler(void) { hw_power_kill(); while (1) { } }
