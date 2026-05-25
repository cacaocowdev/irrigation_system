/*
 * File:   main.c
 * Author: gregory.neumann
 *
 * Created on 24. September 2024, 20:49
 */

#define _XTAL_FREQ 32000000
#include <xc.h>
#include <pic16lf15325.h>
#include "modbus.h"

#pragma config FEXTOSC = OFF     // External Oscillator Mode Selection bits->EC (external clock) 16 MHz and above
#pragma config RSTOSC = HFINTPLL    // Reset Oscillator Selection bits->HFINTOSC with 2x PLL, with OSCFRQ = 16 MHz and CDIV = 1:1 (FOSC = 32 MHz)
#pragma config CLKOUTEN = OFF    // Clock Out Enable bit->CLKOUT function is disabled; i/o or oscillator function on OSC2
#pragma config CSWEN = ON    // Clock Switch Enable bit->Writing to NOSC and NDIV is allowed
#pragma config FCMEN = ON    // Fail-Safe Clock Monitor Enable bit->FSCM timer enabled

//CONFIG2
#pragma config MCLRE = ON    // Master Clear Enable bit->MCLR pin is Master Clear function
#pragma config LPBOREN = OFF    // Low-Power BOR Enable bit->ULPBOR disabled
#pragma config BOREN = OFF    // Brown-out Reset Enable bits->Brown-out reset disabled
#pragma config BORV = LO    // Brown-out Reset Voltage Selection bit->Brown-out Reset Voltage (VBOR) set to 1.9V on LF, and 2.45V on F Devices
#pragma config ZCD = OFF    // ZCD Disable bit->Zero-cross detect circuit is disabled at POR.
#pragma config PPS1WAY = ON    // PPSLOCKED One-Way Set Enable bit->The PPSLOCK bit can be cleared and set only once in software
#pragma config STVREN = ON    // Stack Overflow/Underflow Reset Enable bit->Stack Overflow or Underflow will cause a reset

//CONFIG3
#pragma config WDTCPS = WDTCPS_31    // WDT Period Select bits->Divider ratio 1:65536; software control of WDTPS
#pragma config WDTE = OFF    // WDT Operating Mode bits->WDT Disabled, SWDTEN is ignored
#pragma config WDTCWS = WDTCWS_7    // WDT Window Select bits->window always open (100%); software control; keyed access not required
#pragma config WDTCCS = SC    // WDT Input Clock Select bits->Software Control

//CONFIG4
#pragma config BBSIZE = BB512    // Boot Block Size Selection bits->512 words boot block size
#pragma config BBEN = OFF    // Boot Block Enable bit->Boot Block disabled
#pragma config SAFEN = OFF    // Storage Area Flash (SAF) Enable bit->SAF disabled
#pragma config WRTAPP = OFF    // Application Block Write Protection bit->Application Block not write protected
#pragma config WRTB = OFF    // Boot Block Write Protection bit->Boot Block not write protected
#pragma config WRTC = OFF    // Configuration Register Write Protection bit->Configuration Register not write protected
#pragma config WRTSAF = OFF    // Storage Area Flash (SAF) Write Protection bit->SAF not write protected
#pragma config LVP = ON    // Low Voltage Programming Enable bit->Low Voltage programming enabled. MCLR/Vpp pin function is MCLR.

//CONFIG5
#pragma config CP = OFF    // Program Flash Memory Code Protection bit->UserNVM code protection disabled

#define DEVICE_ID 0x02
#define DEVICE_VERSION 0x01

#define REGISTER_VERSION 0x01
#define REGISTER_STATUS 0x02
#define REGISTER_MEASUREMENT 0x03
#define REGISTER_SLEEP 0x04
#define COIL_MEASUREMENT 0x10

/*
 * RA4: UART RX
 * RC5: MB RX EN
 * RC4: MB TX EN
 * RC3: UART TX
 * RC2: Sense
 * RC1: PWM
 * RA2: Addr sel
 */

err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data);
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data);

#define ADDR_BASE 0x1f
#define ADDR_NUM 16
int16_t addr_lut[ADDR_NUM][2] = {
    { 0x40, 15 }, //0x40   1111
    { 0x80, 14 }, //0x80   1110
    { 0x66, 13 }, //0x66   1101
    { 0x101,12 },//0x101  1100
    { 0x61,  7 },//0x61    1011
    { 0xCD, 10 },//0xCD    1010
    { 0xAB,  9 },//0xAB    1001
    { 0x201, 8 },//0x201  1000
    { 0x60,  7 },//0x60    0111
    { 0xC3,  6 },//0xC3     0110
    { 0x9D,  3 },//0x9D     0101
    { 0x19A, 4 },//0x19A    0100
    { 0x9D,  3 },//0x9D     0011
    { 0x155, 2 },//0x155    0010
    { 0x124, 1 },//0x124    0001
    { 0x3FF, 0 },//0x3FF    0000
};
struct mb_data_t mbbuffer;
struct mb_conf_t mbconf = { 0x20, read_value, write_value };
int16_t adc_buffer;

int16_t sense_register;
uint8_t sleep_register;

/*
 * Bit 0: Modbus RX
 * Bit 1: Modbus TX
 * Bit 2: Modbus TX/ERR
 * Bit 4: Address adc returned
 */
union
{
    uint8_t reg;
    struct {
        unsigned modbus_rx : 1;
        unsigned modbus_rxing : 1;
        unsigned modbus_tx : 1;
        unsigned modbus_tx_err : 1;
        unsigned measuring: 1;
        unsigned sleep : 1;
        unsigned adc_rdy : 1;
        unsigned modbus_wue : 1;
    };
} status;

void __interrupt() interrupt_handler(void)
{
    
    if (PIR3bits.RC1IF && PIE3bits.RC1IE)
    {
        // Handle uart rx
        uint8_t rx = RC1REG;
        // Reset modbus timeout
        if (!status.modbus_tx)
        {
            TMR1H = 0xff;
            TMR1L = 0xff-4;
        }
        if (mbbuffer.len == 0)
        {
            // Start timer1
            PIR4bits.TMR1IF = 0;
            T1CONbits.ON = 1;
            status.modbus_rxing = 1;
        } 

        // Stop writing to buffer if buffer is full
        if (mbbuffer.len >= sizeof(mbbuffer.buffer))
        {
            mbbuffer.overflow = 1;
        }
        else if (status.modbus_tx)
        {
            if (rx != mbbuffer.buffer[mbbuffer.pos-1])
            {
                status.modbus_tx_err = 1;
            }
        }
        else if (status.modbus_wue)
        {
            status.modbus_wue = 0;
        }
        else if (!status.modbus_rx && !RC1STAbits.FERR && (mbbuffer.len || rx))
        {
            mbbuffer.buffer[mbbuffer.len++] = rx;
        }
    }

    // Timeout modbus receive
    if (PIR4bits.TMR1IF && PIE4bits.TMR1IE)
    {
        status.modbus_rx = 1;
        status.modbus_rxing = 0;
        PIR4bits.TMR1IF = 0;
        T1CONbits.ON = 0;
    }
    
    // Sleep or sensing timeout
    if (PIR0bits.TMR0IF && PIE0bits.TMR0IE)
    {
        PIR0bits.TMR0IF = 0;
        if (!status.sleep)
        {
            // Start ADC conversion
            ADCON0bits.GOnDONE = 1;
        }
        PIE0bits.TMR0IE = 0;
        status.sleep = 0;
    }
    
    // Read voltage of either address pin oder sense pin
    if (PIR1bits.ADIF && PIE1bits.ADIE)
    {
        adc_buffer = (int16_t) ADRES;
        status.adc_rdy = 1;
        PIR1bits.ADIF = 0;
    }

    // Write next byte in modbus buffer to uart
    if (PIR3bits.TX1IF && PIE3bits.TX1IE)
    {
        TX1REG = mbbuffer.buffer[mbbuffer.pos++];
        if (mbbuffer.pos >= mbbuffer.len)
        {
            PIE3bits.TX1IE = 0;
        }
    }
}

int modbus_start_transfer()
{
    TX1STAbits.TXEN = 1;
    LATCbits.LATC4 = 1;
    mbbuffer.pos = 0;
    __delay_us(50);
    PIE3bits.TX1IE = 1;
    return 0;
}

void start_measurment()
{
    sense_register = 0;
    adc_buffer = 0;
    // Start PWM
    PWM3CONbits.EN = 1;
    // Set ADC input to RC2
    ADCON0bits.CHS = 18;
    ADCON0bits.ADON = 1;
    // Set timer0 to expire after ~10ms
    T0CON1bits.T0CKPS = 5; // 1:32 Prescaler
    TMR0H = 0xff;
    TMR0L = 0xff-50;
    PIR0bits.TMR0IF = 0;
    PIE0bits.TMR0IE = 1;
    // Start timer0
    T0CON0bits.T0EN = 1;
    // Set measuring status bit
    status.measuring = 1;
}

void stop_measurement()
{
    // Stop PWM
    PWM3CONbits.EN = 0;
    T0CON0bits.T0EN = 0;
    status.measuring = 0;
    sense_register = adc_buffer;
    ADCON0bits.ADON = 0;
}

void main(void) {
    
    // Set system clock to 16 MHz
    // Set the CLOCK CONTROL module to the options selected in the user interface.
    OSCCON1 = (0 << _OSCCON1_NDIV_POSN)   // NDIV 1
        | (6 << _OSCCON1_NOSC_POSN);  // NOSC HFINTOSC
    OSCCON3 = (0 << _OSCCON3_SOSCPWR_POSN)   // SOSCPWR Low power
        | (0 << _OSCCON3_CSWHOLD_POSN);  // CSWHOLD may proceed
    OSCEN = (0 << _OSCEN_EXTOEN_POSN)   // EXTOEN disabled
        | (0 << _OSCEN_HFOEN_POSN)   // HFOEN disabled
        | (0 << _OSCEN_MFOEN_POSN)   // MFOEN disabled
        | (0 << _OSCEN_LFOEN_POSN)   // LFOEN disabled
        | (0 << _OSCEN_SOSCEN_POSN)   // SOSCEN disabled
        | (0 << _OSCEN_ADOEN_POSN);  // ADOEN disabled
    OSCFRQ = (5 << _OSCFRQ_HFFRQ_POSN);  // HFFRQ 16_MHz
    OSCTUNE = (32 << _OSCTUNE_HFTUN_POSN);  // HFTUN 0x20

    // Configure as outputs UART TX (RC3), MB RE (RC5), MB DE (RC4) & PWM (RC1)
    TRISC = 0xff ^ (_TRISC_TRISC1_MASK | _TRISC_TRISC3_MASK | _TRISC_TRISC4_MASK | _TRISC_TRISC5_MASK);
    
    // Configure as digital IO
    ANSELAbits.ANSA4 = 0;
    ANSELAbits.ANSA5 = 0;
    
    // Disable slew rate limiting for PWM
    SLRCONCbits.SLRC1 = 0;
    
    // Configure PWM3 on RC1
    RC1PPS = 3;
    
    // Configure ADC to read address (RA2)
    ADCON1 = 1 << _ADCON1_ADFM_POSN | 7 << _ADCON1_ADCS_POSN;
    ADCON0 = 2 << _ADCON0_CHS_POSN | 1 << _ADCON0_ADON_POSN;
    
    // Configure Timer2 for pwm control
    T2CLKCON = 1; // Fosc/4
    T2PR = 2;
    T2CONbits.ON = 1;
    PWM3DC = 0x02<<6;
    
    // Configure Timer1 for modbus timeout
    T1CON = 3 << _T1CON_CKPS0_POSN | // 1:8 Prescaler
            1 << _T1CON_RD161_POSN; // READ16-Mode enabled
    T1CLK = 4;  // LFINTOSC
    
    // Configure Timer0 for sleep and measurement
    T0CON1 = 4 << _T0CON1_T0CS_POSN;
    T0CON0bits.T016BIT = 1;
    
    // Configure UART 19.2kHz
    SP1BRGL = 12;

    T1GPPS = 0;
    RC1PPS = 0x0B; // RC1 -> PWM3:PWM3OUT
    RX1DTPPS = 0x4; //RA4->EUSART1:RX1;
    RC3PPS = 0x0F; // RC3 -> TX1/CK1

    RC1STAbits.CREN = 1;

    // Enable interrupts for UART RX, TMR0, TMR1 & ADC
    PIE0bits.TMR0IE = 1;
    
    PIE1bits.ADIE = 1; // ADC   
    PIE3bits.RC1IE = 1; // UART RX
    PIE4bits.TMR1IE = 1; // TMR1
    //  Enable interrupts
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    
    __delay_us(50);
    
    ADCON0bits.GOnDONE = 1;
    
    while (1)
    {
        if (status.modbus_rx)
        {
            if (modbus_process_packet(&mbconf, &mbbuffer) >= 0)
            {
                status.modbus_tx = 1;
                modbus_start_transfer();
            }
            else 
            {
                mbbuffer.len = 0;
                mbbuffer.pos = 0;
                mbbuffer.overflow = 0;
            }
            status.modbus_rx = 0;
        }
        if (RC1STAbits.OERR)
        {
            RC1STAbits.CREN = 0;
            RC1STAbits.CREN = 1;
        }
        if (status.modbus_tx &&  TX1STAbits.TRMT == 1 && PIE3bits.TX1IE == 0)
        {
            status.modbus_tx = 0;
            LATCbits.LATC4 = 0;
            TX1STAbits.TXEN = 0;
            mbbuffer.len = 0;
            mbbuffer.pos = 0;
            mbbuffer.overflow = 0;
        }
        if (status.adc_rdy && !status.measuring)
        {
            uint8_t idx = 0;
            int16_t diff = 0x7FFF;
            for (uint8_t i = 0; i < ADDR_NUM; i++)
            {
                int16_t new_diff = addr_lut[i][0] - adc_buffer;
                // Calc the absolute
                new_diff = ((new_diff >> 15)+new_diff) ^ (new_diff >> 15); 
                if (new_diff < diff)
                {
                    diff = new_diff;
                    idx = i;
                }
            }
            mbconf.addr = addr_lut[idx][1] + ADDR_BASE;
            status.adc_rdy = 0;
            RC1STAbits.SPEN = 1;
            ADCON0bits.ADON = 0;
        }
        if (status.adc_rdy && status.measuring)
        {
            status.adc_rdy = 0;
            stop_measurement();
        }
        if (status.modbus_tx_err)
        {
            // Handle transmit error
            status.modbus_tx_err = 0;
        }

        if (!status.reg)
        {
            // Goto sleep
            //status.modbus_wue = 1;
            //BAUD1CONbits.WUE = 1;
            //SLEEP();
            __delay_us(1);
        }
    }

    return;
}

err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data)
{
    if (type != HOLDING_REGISTER)
    {
        return MB_ILLEGAL_DATA_ADDR;
    }
    switch (reg)
    {
        case REGISTER_VERSION:
            *data = DEVICE_ID << 8 | DEVICE_VERSION;
            break;
        case REGISTER_STATUS:
            *data = status.reg;
            break;
        case REGISTER_MEASUREMENT:
            *data = sense_register;
            break;
        default:
            return MB_ILLEGAL_DATA_ADDR;
    }
    return MB_NO_ERR;
}

/*
 * Following commands:
 * Start measurement (COIL)
 * Go to sleep (Holding register)
*/
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data)
{
    err_t ret = MB_ILLEGAL_DATA_ADDR;
    if (type == COIL && reg == COIL_MEASUREMENT && data)
    {
        start_measurment();
        status.measuring = 1;
        ret = MB_NO_ERR;
    }
    if (type == HOLDING_REGISTER && reg == REGISTER_SLEEP && data)
    {
        status.sleep = 1;
        uint16_t timer_val = 0xffff - data;
        TMR0H = timer_val >> 8;
        TMR0L = timer_val & 0xff;
        T0CON1bits.T0CKPS = 0xf; // 1:32768 prescaler 1 tick ~ 1 second
        T0CON0bits.T0EN = 1;
        return MB_NO_ERR;
    }
    return ret;
}