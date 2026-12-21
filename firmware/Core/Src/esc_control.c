/* esc_control.c - may trang thai + vong ho V/f + bao ve. Khong dung thanh ghi. */
#include "esc_config.h"
#include "esc_control.h"
#include "hw.h"

volatile esc_t esc;

/* Pha tha noi cua tung buoc (bang 3.1c): 0=A 1=B 2=C */
static const uint8_t FLOAT_PHASE[6] = { 2, 1, 0, 2, 1, 0 };

#define ALIGN_STEP   0u
#define ALIGN_STEP1  5u              /* giong phu lech 60 do dien */
#define T60_FROM_RPM (60.0e6f / (6.0f * MOTOR_POLE_PAIRS))

/* Gom mau ADC trong 1 ms */
static volatile uint32_t acc_i, acc_v, acc_n;
static uint32_t slow_i, slow_n;
static float    zero_acc;
static uint16_t zero_n;

static volatile uint16_t st_ms;               /* thoi gian trong trang thai hien tai */
static uint16_t arm_ms, ocp_ms, uvp_ms, rc_age, stop_ms;
static volatile uint8_t pre_idx;
#if ESC_TEST_MODE == TEST_MODE_STATIC_STEP
static uint8_t  static_applied;
#endif

static volatile uint8_t adc_phase;
static uint8_t coast_phase;

/* Do toc do that luc tha troi: dem lan BEMF pha A cat 0 theo chieu tang */
static volatile uint8_t  cr_on, cr_low, cr_n;
static volatile uint16_t cr_t0;

static float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* ---------------------------------------------------------------- */
static void stop_power(esc_state_t next)
{
    uint32_t k = hw_lock();
    hw_power_kill();
    hw_timer_stop();
    esc.state = next;
    hw_unlock(k);
    hw_set_ccr(0);
    esc.duty = 0.0f; esc.ccr = 0; esc.rpm_cmd = 0.0f; esc.t60_us = 0;
    st_ms = stop_ms = ocp_ms = arm_ms = 0;
}

static void fault(esc_fault_t f)
{
    esc.fault = f;
    stop_power(f == FLT_FAILSAFE ? ST_DISARMED : ST_FAULT);
}

static int is_powered(void)
{
    return esc.state == ST_PRECHARGE || esc.state == ST_ALIGN || esc.state == ST_RUN;
}

/* Dat ap trung binh day-day (V) -> duty, co bu sut ap diode luc PWM-OFF:
 * V_day_day = D*V_BUS - (1-D)*Vf   =>   D = (V + Vf) / (V_BUS + Vf) */
static void set_voltage(float v, float duty_cap)
{
    float vbus = esc.vbus_mv * 0.001f;
    float dmax = VMOTOR_MAX_MV / esc.vbus_mv;
    if (dmax > DUTY_MAX) dmax = DUTY_MAX;
    if (dmax > duty_cap) dmax = duty_cap;
    float d = (v <= 0.0f) ? 0.0f : clampf((v + DIODE_VF_V) / (vbus + DIODE_VF_V), 0.0f, dmax);
    uint16_t ccr = (uint16_t)(d * PWM_PERIOD);
    if (ccr != 0 && ccr < CCR_MIN) ccr = CCR_MIN;
    esc.duty = d;
    esc.ccr  = ccr;
    hw_set_ccr(ccr);
}

static void commutate(uint8_t step)
{
    esc.step = step;
    hw_apply_step(step);
}

/* ---------------------------------------------------------------- */
void esc_init(void)
{
    esc.state = ST_BOOT;
    esc.static_step = STATIC_STEP_INDEX;
    hw_power_kill();
    hw_set_ccr(0);
}

/* TIM2 CC1: xung nap bootstrap va chuyen buoc theo thoi gian dat truoc */
void esc_step_timer(void)
{
    if (esc.state == ST_PRECHARGE) {
        uint8_t i = pre_idx;
        if (i < 6u * PRECHARGE_LOOPS) {
            if (i & 1u) { hw_all_off();                         hw_timer_next(PRECHARGE_OFF_US); }
            else        { hw_low_on((uint8_t)((i >> 1) % 3u));  hw_timer_next(PRECHARGE_ON_US); }
            pre_idx = (uint8_t)(i + 1u);
        } else {
            hw_all_off();
            hw_timer_stop();        /* tick 1 ms se chuyen sang ALIGN / RUN */
            pre_idx = 255u;
        }
    } else if (esc.state == ST_RUN) {
        commutate((uint8_t)((esc.step + 1u) % 6u));
        hw_timer_next(esc.t60_us);
    } else {
        hw_timer_stop();
    }
}

/* ADC: goi moi chu ky PWM (20 kHz) */
void esc_adc_sample(uint16_t fb, uint16_t fbcom, uint16_t isense, uint16_t vsense)
{
    acc_i += isense; acc_v += vsense; acc_n++;

    uint8_t ph = adc_phase;
    esc.fb_cnt[ph] = fb;
    esc.fbcom_cnt  = fbcom;

    if (esc.state == ST_RUN || esc.state == ST_ALIGN) {
        uint8_t want = FLOAT_PHASE[esc.step];
        if (ph != want) { adc_phase = want; hw_adc_phase(want); }
    } else if (cr_on) {
        /* 200 ms dau sau khi ha ga: bam rieng pha A */
        if (ph != 0u) { adc_phase = 0; hw_adc_phase(0); return; }
        int d = (int)fb - (int)fbcom;
        if (d < 3) cr_low = 1;                /* nua chu ky am bi ADC cat o 0 V */
        else if (cr_low && d > COAST_STOP_CNT) {
            uint16_t now = hw_time_us();
            cr_low = 0;
            if (cr_n == 0) cr_t0 = now;
            if (++cr_n == 2u) {                               /* tron 1 chu ky dien */
                esc.rpm_coast = 60.0e6f / (MOTOR_POLE_PAIRS * (float)(uint16_t)(now - cr_t0));
                cr_on = 0;
            }
        }
    } else {
        adc_phase = (uint8_t)((ph + 1u) % 3u);                /* quet lan luot 3 pha */
        hw_adc_phase(adc_phase);
    }
}

/* ---------------------------------------------------------------- */
static void read_sensors(void)
{
    uint32_t k = hw_lock();
    uint32_t i = acc_i, v = acc_v, n = acc_n;
    acc_i = acc_v = acc_n = 0;
    hw_unlock(k);
    if (n == 0) return;

    float ic = (float)i / (float)n;
    esc.vbus_mv = (float)v / (float)n * VBUS_MV_PER_CNT;

    float ma = (ic - esc.adc_zero) * ISENSE_MA_PER_CNT + ISENSE_OFS_MA;
    esc.ibus_ma = ma > 0.0f ? ma : 0.0f;
    esc.ipha_ma = is_powered() ? esc.ibus_ma / (esc.duty > D_EST_MIN ? esc.duty : D_EST_MIN) : 0.0f;
    if (is_powered() && esc.ibus_ma > esc.ibus_peak_ma) esc.ibus_peak_ma = esc.ibus_ma;

    slow_i += i; slow_n += n;
    if (slow_n >= 20000u) { esc.isense_cnt = (float)slow_i / (float)slow_n; slow_i = slow_n = 0; }

    if (esc.state == ST_BOOT) { zero_acc += ic; zero_n++; }
}

static void read_throttle(void)
{
    uint16_t us;
    if (hw_rc_read(&us) && us >= RC_VALID_MIN && us <= RC_VALID_MAX) { esc.rc_us = us; rc_age = 0; }
    else if (rc_age < RC_TIMEOUT_MS) rc_age++;
    else esc.rc_us = 0;
}

/* Tra ve 1 neu vua ngat vi loi */
static int protect(void)
{
    if (esc.vbus_mv > OVP_MV) { fault(FLT_OVP); return 1; }
    uvp_ms = (esc.vbus_mv < UVP_MV) ? uvp_ms + 1u : 0u;
    if (uvp_ms >= UVP_MS) { uvp_ms = 0; fault(FLT_UVP); return 1; }
    ocp_ms = (esc.ibus_ma > OCP_TRIP_MA || esc.ipha_ma > OCP_PHA_TRIP_MA) ? ocp_ms + 1u : 0u;
    if (ocp_ms >= OCP_TRIP_MS) { fault(FLT_OCP); return 1; }
    if (esc.rc_us == 0) { fault(FLT_FAILSAFE); return 1; }
    return 0;
}

static void start_power(void)
{
    uint32_t k = hw_lock();
    esc.fault = FLT_NONE; esc.ibus_peak_ma = 0.0f;
    pre_idx = 0; st_ms = 0; uvp_ms = ocp_ms = 0;
    esc.state = ST_PRECHARGE;
    hw_set_ccr(0);
    hw_power_enable();               /* /SD xuong LOW truoc, sau do moi co xung LIN */
    hw_timer_start(PRECHARGE_OFF_US);
    hw_unlock(k);
}

/* Ha ga: tat FET, tha troi va do toc do that */
static void begin_coast(void)
{
    esc.rpm_before = esc.rpm_cmd;
    esc.rpm_coast  = 0.0f;
    stop_power(ST_COAST);
    cr_low = cr_n = 0;
    cr_on = 1;
}

static float throttle_frac(void)
{
    return clampf(((float)esc.rc_us - RC_START) / (float)(RC_FULL - RC_START), 0.0f, 1.0f);
}

#if ESC_TEST_MODE != TEST_MODE_STATIC_STEP
static void run_open_loop(void)
{
    float target = RPM_OL_MIN + throttle_frac() * (RPM_OL_MAX - RPM_OL_MIN);
    float rpm = esc.rpm_cmd;
    if (rpm < target) { rpm += RPM_OL_ACCEL * 0.001f; if (rpm > target) rpm = target; }
    else              { rpm -= RPM_OL_DECEL * 0.001f; if (rpm < target) rpm = target; }
    esc.rpm_cmd = rpm;
    esc.t60_us  = (uint32_t)(T60_FROM_RPM / rpm);
    set_voltage(KVF * rpm / MOTOR_KV + I_BOOST_A * R_LOOP_OHM, DUTY_MAX);
}
#endif

static void led(void)
{
    uint32_t t = esc.t_ms;
    switch (esc.state) {
    case ST_FAULT: {                 /* nhay N lan = ma loi, nghi 1 s */
        uint32_t c = t % (1000u + 400u * esc.fault);
        hw_led(c < 400u * esc.fault && (c % 400u) < 200u);
        break; }
    case ST_BOOT:     hw_led((t % 100u) < 50u);   break;  /* nhay nhanh */
    case ST_DISARMED: hw_led((t % 1000u) < 500u); break;  /* nhay cham  */
    case ST_READY:    hw_led((t % 1000u) < 900u); break;  /* gan nhu sang */
    default:          hw_led(1);                  break;
    }
}

void esc_tick_1ms(void)
{
    esc.t_ms++;
    if (st_ms < 60000u) st_ms++;
    read_sensors();
    read_throttle();
    led();

#if ESC_TEST_MODE == TEST_MODE_COMPLEMENTARY
    /* 3 pha cung duty 50 % nen khong co ap giua cac pha. Khong can +BATT. */
    if (esc.state == ST_BOOT && st_ms > 500u) {
        esc.state = ST_RUN; esc.duty = 0.5f; esc.ccr = PWM_PERIOD / 2u;
        hw_set_ccr(esc.ccr);
        hw_complementary();
        hw_power_enable();
    }
    return;
#endif

    if (is_powered() && protect()) return;

    switch (esc.state) {
    case ST_BOOT:
        /* INA169 chi do dung khi co dien o J1, nen phai cho V_BUS truoc */
        if (esc.vbus_mv < UVP_MV || esc.vbus_mv > OVP_MV) { st_ms = 0; zero_acc = 0.0f; zero_n = 0; break; }
        if (st_ms < 100u) { zero_acc = 0.0f; zero_n = 0; break; }
        if (zero_n < 64u) break;
        esc.adc_zero = zero_acc / (float)zero_n;
        if (esc.adc_zero > (float)ISENSE_ZERO_MAX) { esc.fault = FLT_ISENSE; stop_power(ST_FAULT); }
        else                                        stop_power(ST_DISARMED);
        break;

    case ST_FAULT:
        /* loi cam bien dong: phai sua mach va reset */
        if (esc.fault == FLT_ISENSE) break;
        if (esc.rc_us != 0 && esc.rc_us <= RC_STOP && st_ms > 1000u) stop_power(ST_DISARMED);
        break;

    case ST_DISARMED:
        arm_ms = (esc.rc_us >= RC_ARM_MIN && esc.rc_us <= RC_STOP) ? arm_ms + 1u : 0u;
#if ESC_TEST_MODE != TEST_MODE_SENSOR
        if (arm_ms >= RC_ARM_MS && esc.vbus_mv > UVP_MV && esc.vbus_mv < OVP_MV) stop_power(ST_READY);
#endif
        break;

    case ST_READY:
        if (esc.rc_us == 0) { esc.fault = FLT_FAILSAFE; stop_power(ST_DISARMED); }
        else if (esc.vbus_mv < UVP_MV || esc.vbus_mv > OVP_MV) stop_power(ST_DISARMED);
        else if (esc.rc_us > RC_START) start_power();
        break;

    case ST_PRECHARGE:
        if (pre_idx != 255u) break;
        st_ms = 0;
#if ESC_TEST_MODE == TEST_MODE_STATIC_STEP
        static_applied = 255u;
        esc.state = ST_RUN;
#else
        esc.state = ST_ALIGN;
        commutate(ALIGN_STEP1);
#endif
        break;

    case ST_ALIGN: {
        if (esc.rc_us <= RC_STOP) { begin_coast(); break; }
        float v = I_ALIGN_A * R_LOOP_OHM * clampf((float)st_ms / ALIGN_RAMP_MS, 0.05f, 1.0f);
        set_voltage(v, DUTY_MAX);
        if (st_ms == ALIGN1_MS) commutate(ALIGN_STEP);
        if (st_ms >= ALIGN1_MS + ALIGN2_MS) {
            uint32_t k = hw_lock();
            esc.rpm_cmd = RPM_OL_START;
            esc.t60_us  = (uint32_t)(T60_FROM_RPM / RPM_OL_START);
            esc.state   = ST_RUN;
            commutate(ALIGN_STEP + 1u);
            hw_timer_start(esc.t60_us);
            hw_unlock(k);
        }
        break; }

    case ST_RUN:
        if (esc.rc_us <= RC_STOP) { begin_coast(); break; }
#if ESC_TEST_MODE == TEST_MODE_STATIC_STEP
        if (esc.static_step > 5u) esc.static_step = 0u;
        if (static_applied != esc.static_step) {     /* tat het 2 ms roi moi doi buoc */
            if (static_applied != 254u) { hw_all_off(); set_voltage(0.0f, 0.0f); static_applied = 254u; st_ms = 0; }
            else if (st_ms >= 2u)       { static_applied = esc.static_step; commutate(static_applied); }
            break;
        }
        {   /* duty truc tiep theo ga, khong bu diode: V_pha trung binh = D * V_BUS */
            float d = throttle_frac() * STATIC_DUTY_MAX;
            float dmax = VMOTOR_MAX_MV / esc.vbus_mv;
            if (d > dmax) d = dmax;
            esc.duty = d; esc.ccr = (uint16_t)(d * PWM_PERIOD);
            hw_set_ccr(esc.ccr);
        }
#else
        run_open_loop();
#endif
        break;

    case ST_COAST: {
        if (cr_on) { if (st_ms >= COAST_RPM_MS) cr_on = 0; break; }
        /* cho BEMF ca 3 pha tat han roi moi cho chay lai (tranh ham ngan mach) */
        int d = (int)esc.fb_cnt[coast_phase] - (int)esc.fbcom_cnt;
        coast_phase = (uint8_t)((coast_phase + 1u) % 3u);
        esc.coast_bemf = (uint16_t)(d < 0 ? -d : d);
        stop_ms = (esc.coast_bemf < COAST_STOP_CNT) ? stop_ms + 1u : 0u;
        if (stop_ms >= COAST_STOP_MS || st_ms >= COAST_MAX_MS) stop_power(ST_READY);
        break; }
    }
}
