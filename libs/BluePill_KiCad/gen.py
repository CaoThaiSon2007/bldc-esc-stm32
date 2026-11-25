# Generator: KiCad 6+ symbol + footprint for the Blue Pill (STM32F103C8T6) board
ROW_SPACING = 15.24      # mm giữa 2 hàng chân (600 mil = 6 bước 2.54mm, từ cột e tới i trên breadboard)
PITCH = 2.54
BOARD_W, BOARD_L = 22.0, 53.0

# (name, type, [alternates])  -- header 1 (trái, trên xuống) và header 2 (phải, trên xuống)
IO = 'bidirectional'
H1 = [
 ('VBAT', 'passive', []),
 ('PC13', IO, ['LED_onboard']),
 ('PC14', IO, ['OSC32_IN']),
 ('PC15', IO, ['OSC32_OUT']),
 ('PA0',  IO, ['ADC1_IN0', 'TIM2_CH1', 'USART2_CTS', 'WKUP']),
 ('PA1',  IO, ['ADC1_IN1', 'TIM2_CH2', 'USART2_RTS']),
 ('PA2',  IO, ['ADC1_IN2', 'TIM2_CH3', 'USART2_TX']),
 ('PA3',  IO, ['ADC1_IN3', 'TIM2_CH4', 'USART2_RX']),
 ('PA4',  IO, ['ADC1_IN4', 'SPI1_NSS', 'USART2_CK']),
 ('PA5',  IO, ['ADC1_IN5', 'SPI1_SCK']),
 ('PA6',  IO, ['ADC1_IN6', 'SPI1_MISO', 'TIM3_CH1']),
 ('PA7',  IO, ['ADC1_IN7', 'SPI1_MOSI', 'TIM3_CH2']),
 ('PB0',  IO, ['ADC1_IN8', 'TIM3_CH3']),
 ('PB1',  IO, ['ADC1_IN9', 'TIM3_CH4']),
 ('PB10', IO, ['USART3_TX', 'I2C2_SCL', 'TIM2_CH3']),
 ('PB11', IO, ['USART3_RX', 'I2C2_SDA', 'TIM2_CH4']),
 ('RESET', 'input', ['NRST']),
 ('3V3',  'passive', []),
 ('GND',  'power_in', []),
 ('GND',  'power_in', []),
]
H2 = [
 ('3V3',  'passive', []),
 ('GND',  'power_in', []),
 ('5V',   'power_in', []),
 ('PB9',  IO, ['I2C1_SDA', 'TIM4_CH4', 'CAN_TX']),
 ('PB8',  IO, ['I2C1_SCL', 'TIM4_CH3', 'CAN_RX']),
 ('PB7',  IO, ['I2C1_SDA', 'USART1_RX', 'TIM4_CH2']),
 ('PB6',  IO, ['I2C1_SCL', 'USART1_TX', 'TIM4_CH1']),
 ('PB5',  IO, ['I2C1_SMBA', 'SPI1_MOSI_remap', 'TIM3_CH2_remap']),
 ('PB4',  IO, ['NJTRST', 'SPI1_MISO_remap', 'TIM3_CH1_remap']),
 ('PB3',  IO, ['JTDO', 'SPI1_SCK_remap', 'TIM2_CH2_remap']),
 ('PA15', IO, ['JTDI', 'SPI1_NSS_remap', 'TIM2_CH1_remap']),
 ('PA12', IO, ['USB_DP', 'CAN_TX', 'TIM1_ETR']),
 ('PA11', IO, ['USB_DM', 'CAN_RX', 'TIM1_CH4']),
 ('PA10', IO, ['USART1_RX', 'TIM1_CH3']),
 ('PA9',  IO, ['USART1_TX', 'TIM1_CH2']),
 ('PA8',  IO, ['TIM1_CH1', 'MCO']),
 ('PB15', IO, ['SPI2_MOSI', 'TIM1_CH3N']),
 ('PB14', IO, ['SPI2_MISO', 'TIM1_CH2N']),
 ('PB13', IO, ['SPI2_SCK', 'TIM1_CH1N']),
 ('PB12', IO, ['SPI2_NSS', 'TIM1_BKIN']),
]
SWD = [('GND', 'power_in', []), ('SWCLK', 'input', ['DCLK']), ('SWDIO', IO, ['DIO']), ('3V3', 'passive', [])]
assert len(H1) == 20 and len(H2) == 20

SYM = 'BluePill_STM32F103C8T6'
FONT = '(effects (font (size 1.27 1.27)))'
out = []
out.append('(kicad_symbol_lib (version 20211014) (generator bluepill_gen)')
out.append(f'  (symbol "{SYM}" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)')
def prop(i, name, val, x, y, hide=False, just=''):
    h = ' hide' if hide else ''
    j = f' (justify {just})' if just else ''
    return f'    (property "{name}" "{val}" (id {i}) (at {x} {y} 0) (effects (font (size 1.27 1.27)){j}{h}))'
out.append(prop(0, 'Reference', 'U', -10.16, 29.21, just='left'))
out.append(prop(1, 'Value', SYM, 10.16, 29.21, just='right'))
out.append(prop(2, 'Footprint', f'BluePill:{SYM}', 0, -29.21, hide=True))
out.append(prop(3, 'Datasheet', 'https://stm32-base.org/boards/STM32F103C8T6-Blue-Pill.html', 0, 0, hide=True))
out.append(prop(4, 'ki_keywords', 'STM32 STM32F103 Blue Pill BluePill Cortex-M3 development board', 0, 0, hide=True))
out.append(prop(5, 'ki_description', 'Blue Pill development board, STM32F103C8T6, 2x20 header (2.54mm) + 4-pin SWD header', 0, 0, hide=True))
out.append(f'    (symbol "{SYM}_0_1"')
out.append('      (rectangle (start -10.16 26.67) (end 10.16 -26.67) (stroke (width 0.254) (type default) (color 0 0 0 0)) (fill (type background)))')
out.append('    )')
out.append(f'    (symbol "{SYM}_1_1"')
def pin(typ, x, y, rot, name, num, alts):
    s = f'      (pin {typ} line (at {x} {y} {rot}) (length 5.08) (name "{name}" {FONT}) (number "{num}" {FONT})'
    for a in alts:
        s += f' (alternate "{a}" {typ if typ != "passive" and typ != "power_in" else "bidirectional"} line)'
    return s + ')'
y0 = 24.13
for i, (nm, t, alts) in enumerate(H1):
    out.append(pin(t, -15.24, round(y0 - i * PITCH, 2), 0, nm, i + 1, alts))
for i, (nm, t, alts) in enumerate(H2):
    out.append(pin(t, 15.24, round(y0 - i * PITCH, 2), 180, nm, 21 + i, alts))
xs = [-3.81, -1.27, 1.27, 3.81]
for k, (nm, t, alts) in enumerate(SWD):
    out.append(pin(t, xs[k], 31.75, 270, nm, 41 + k, alts))
out.append('    )')
out.append('  )')
out.append(')')
open('BluePill_KiCad/BluePill.kicad_sym', 'w', encoding='utf-8').write('\n'.join(out) + '\n')

# ---- footprint ----
fp = []
fp.append(f'(footprint "{SYM}" (version 20211014) (generator bluepill_gen) (layer "F.Cu")')
fp.append('  (descr "Blue Pill STM32F103C8T6 board, 2x20 pins 2.54mm, row spacing %.2fmm, + 4-pin SWD header")' % ROW_SPACING)
fp.append('  (tags "STM32 BluePill module")')
fp.append('  (attr through_hole)')
fp.append('  (fp_text reference "REF**" (at 0 -29.5) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))')
fp.append(f'  (fp_text value "{SYM}" (at 0 29.5) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
hw, hl = BOARD_W / 2, BOARD_L / 2
fp.append(f'  (fp_rect (start {-hw} {-hl}) (end {hw} {hl}) (layer "F.SilkS") (width 0.12) (fill none))')
fp.append(f'  (fp_rect (start {-hw} {-hl}) (end {hw} {hl}) (layer "F.Fab") (width 0.1) (fill none))')
fp.append(f'  (fp_rect (start {-hw-0.5} {-hl-0.5}) (end {hw+0.5} {hl+0.5}) (layer "F.CrtYd") (width 0.05) (fill none))')
fp.append('  (fp_text user "USB" (at 0 24.5) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))')
fp.append('  (fp_text user "${REFERENCE}" (at 0 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
xr = ROW_SPACING / 2
for i in range(20):
    y = round(-24.13 + i * PITCH, 2)
    shape = 'rect' if i == 0 else 'circle'
    fp.append(f'  (pad "{i+1}" thru_hole {shape} (at {-xr} {y}) (size 1.7 1.7) (drill 1) (layers *.Cu *.Mask))')
for i in range(20):
    y = round(-24.13 + i * PITCH, 2)
    fp.append(f'  (pad "{21+i}" thru_hole circle (at {xr} {y}) (size 1.7 1.7) (drill 1) (layers *.Cu *.Mask))')
for k in range(4):
    fp.append(f'  (pad "{41+k}" thru_hole circle (at {xs[k]} -24.13) (size 1.7 1.7) (drill 1) (layers *.Cu *.Mask))')
fp.append(')')
open(f'BluePill_KiCad/BluePill.pretty/{SYM}.kicad_mod', 'w', encoding='utf-8').write('\n'.join(fp) + '\n')
print('generated')
