#include <xc.h>

#include <stdint.h>
#include <stdbool.h>

#include "modbus.h"

#include "pin_definitions.h"
#include "modbus_interface_definition.h"

#define DEVICE_ID 0x1
#define FW_VERSION 1

//CONFIG1
#pragma config FEXTOSC = OFF    // External Oscillator Selection bits->Oscillator not enabled
#pragma config RSTOSC = HFINTPLL    // Reset Oscillator Selection bits->HFINTOSC with OSCFRQ= 32 MHz and CDIV = 1:1
#pragma config CLKOUTEN = OFF    // Clock Out Enable bit->CLKOUT function is disabled; i/o or oscillator function on OSC2
#pragma config CSWEN = ON    // Clock Switch Enable bit->Writing to NOSC and NDIV is allowed
#pragma config FCMEN = ON    // Fail-Safe Clock Monitor Enable bit->FSCM timer enabled

//CONFIG2
#pragma config MCLRE = ON    // Master Clear Enable bit->MCLR pin is Master Clear function
#pragma config LPBOREN = OFF    // Low-Power BOR Enable bit->ULPBOR disabled
#pragma config BOREN = OFF    // Brown-out Reset Enable bits->Brown-out Reset Enabled, SBOREN bit is ignored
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
/*
 * Bit 0: Modbus RX
 * Bit 1: Modbus TX
 * Bit 2: Motor
 */

struct status_t {
    union {
        struct {
            unsigned rx     :1;
            unsigned tx     :1;
            unsigned tx_err :1;
            unsigned running :1;
            unsigned motor_calibrating :1;
            unsigned adc_rdy :1;
            unsigned motor_err :1;
            unsigned motor_calibrated :1;
        };
        uint16_t fields;
    };
};

struct status_t status;

#define ADDR_BASE 0xf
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

int8_t current_position;
int8_t target_position;
int16_t quarter_turn_time;

#define STAT_MB_RX 1
#define STAT_MB_TX 2
#define STAT_MB_TX_ERR 4
#define STAT_MOTOR 8
#define STAT_MOTOR_CALIBRATING  16
#define STAT_ADDR_RDY  32
#define STAT_MOTOR_ERR  64
#define STAT_CALIBRATED 128

#define MODBUS_TIMEOUT 100

void motor_stop(void);

struct mb_data_t mbbuffer;

err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data);
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data);

struct mb_conf_t mbconf = { 0xF, read_value, write_value };
int16_t adc_buffer;

/*
 * Pins:
 * RA0: Address
 * RA2: UART TX
 * RA4: Limit 1
 * RA5: Limit 2 
 * RC0: Modbus DE
 * RC1: Modbus RE
 * RC2: UART RX
 * RC3: Motordriver 2
 * RC4: Motordriver 1
*/
void __interrupt() interrupt_handler(void)
{
    
    if (PIR0bits.IOCIF && PIE0bits.IOCIE)
    {
        // Handle limit switch
        if (MB_IOCAF.LT)
        {
            // Switch limit 1 changed
            if (MB_PORTA.LT && TMR0L > 10)
            {
                motor_stop();
            }
        }

        // Clear interrupt
        MB_IOC.LT = 0;
    }

    if (PIR3bits.RC1IF && PIE3bits.RC1IE)
    {
        // Handle uart rx
        uint8_t rx = RC1REG;
        if (!status.tx && mbbuffer.pos == 0)
        {
            // Start timer2
            T2TMR = 0;
            T2CONbits.ON = 1;
        } 
        // Reset modbus timeout
        if (!status.tx)
        {
            T2TMR = 0;
        }

        // Stop writing to buffer if buffer is full
        if (mbbuffer.len >= sizeof(mbbuffer.buffer))
        {
            mbbuffer.overflow = 1;
        }
        else if (status.tx)
        {
            if (rx != mbbuffer.buffer[mbbuffer.pos-1])
            {
                status.tx_err = 1;
            }
        }
        else
        {
            mbbuffer.buffer[mbbuffer.len++] = rx;
        }
    }

    // Timeout modbus receive
    if (PIR4bits.TMR2IF && PIE4bits.TMR2IE)
    {
        status.rx = 1;
        //PIE3bits.RC1IE = 0; // Turn off UART RX, this packet has to be handled before the next one can be handled
        PIR4bits.TMR2IF = 0;
    }

    if (PIR0bits.TMR0IF && PIE0bits.TMR0IE)
    {
        PIR0bits.TMR0IF = 0;
        if (current_position != 2) {
            status.motor_err = 1;
        }
        // Stop motor
        motor_stop();
    }

    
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

uint16_t motor_runtime = 0;
void motor_stop()
{
    PIE0bits.TMR0IE = 0;
    PIR0bits.TMR0IF = 0;
    MB_LATC.ME = 0;
    MB_LATC.RC1 = 0;
    T0CON0bits.T0EN = 0;
    status.running = 0;
    motor_runtime = TMR0L;
    TMR0L = 0;
    if (!status.motor_calibrating) {
        ++current_position;
        current_position %= 4;
    }
}

void motor_start()
{
    if (status.motor_err) {
        return; 
    }
    
    TMR0L = 0x0;
    if (status.motor_calibrating) {
        TMR0H = 8 * 30; // 30s maximum drive time
    } else if (current_position == 2){
        TMR0H = quarter_turn_time;
    } else {
        TMR0H = 8 * 15; // 15s maximum drive time
    }
    
    PIE0bits.TMR0IE = 1;
    T0CON0bits.T0EN = 1;
    status.running = 1;
    MB_LATC.ME = 1;
    MB_LATC.RC1 = 1;
}

int run = -1;
void motor_start_calibration()
{
    run = -1;
    status.motor_calibrating = 1;
}

void motor_calibrate()
{
    
    if (!status.motor_calibrating) {
        return;
    }
    
    if (status.motor_err) {
        status.motor_calibrating = 0;
        return;
    }
    
    if (T0CON0bits.T0EN) {
        return;
    }
    
    static uint16_t timed[4];
    
    if (run >= 1) {
        timed[run-1] = motor_runtime;
    }
    
    bool calibrated = 0;
    
    uint8_t max = 0;
    uint8_t min = 0;
    if (run >= 2) {
        for (int i = 1; i < run; i++) {
            if (timed[i] < timed[min]) {
                min = i;
            } else if (timed[i] > timed[max]) {
                max = i;
            }
        }
        
        int16_t diff = timed[max] - (timed[min] * 2);
        calibrated = diff < 9 && diff > - 9; // Tolerance of 1s
    }
    
    if (calibrated) {
        current_position = run - 1 - max; // If max run was last, position is 0 otherwise 1
        target_position = current_position; // 
        quarter_turn_time = timed[min];
        status.motor_calibrating = 0;
        status.motor_calibrated = 1;
    } else if (run < 4) {
        ++run;
        motor_start();
    } else {
        status.motor_err = 1;
        status.motor_calibrating = 0;
        status.motor_calibrated = 0;
    }
}

int modbus_start_transfer()
{
    status.tx = 1;
    TX1STAbits.TXEN = 1;
    MB_LATA.TE = 1;
    mbbuffer.pos = 0;
    PIE3bits.TX1IE = 1;
    return 0;
}

void nop()
{
    asm("NOP");
}

int main(void)
{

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

    // Set pins as output
    MB_TRISA.TE = 0;
    MB_TRISA.TX = 0;
    MB_TRISC.ME = 0;
    MB_TRISC.RE = 0;
    MB_TRISC.RC1 = 0;
    
    // Set pins as digital I/O (RA2, RA4, RA5, RC0, RC1, RC2, RC3, RC4)
    MB_ANSELA.LT = 0;
    MB_ANSELA.TE = 0;
    MB_ANSELA.TX = 0;
    MB_ANSELC.ME = 0;
    MB_ANSELC.RE = 0;
    MB_ANSELC.RX = 0;
    MB_ANSELC.RC1 = 0;
    MB_ANSELC.RC3 = 0;

    // Turn off slewrate for motorcontrol
    MB_SLRCONC.ME = 0;
    MB_SLRCONC.RC1 = 0;
    MB_SLRCONC.RC3 = 0;
    MB_SLRCONA.LT = 0;

    // Configure IOC for limit switch
    MB_IOCAP.LT = 1;

    // Configure Timer0 for maximum drive time of motor
    T0CON0bits.T016BIT = 0;
    T0CON0bits.T0OUTPS = 0;
    T0CON1bits.T0CS = 4; // LFINTOSC
    T0CON1bits.T0ASYNC = 1;
    T0CON1bits.T0CKPS = 0xc; // 1:4096 with 32khz clock roughly 0.125s resolution
    TMR0H = 0x0;
    TMR0L = 8 * 30; // 30s maximum drive time

    // Configure Timer2 for modbus timeout (~1.2ms)
    T2CLKCON = 4; // LFINTOSC
    T2CON = 4 << _T2CON_CKPS_POSN; // 1:16 Prescaler
    T2PR = 3;
    T2HLT = 8; // Oneshot software triggered

    // Configure UART 19.6kHz
    SP1BRGL = 12;

    INTPPS = 0;
    T0CKIPPS = 0;
    CWG1PPS = 0;
    
    ADACTPPS = 0;
    RX1DTPPS = MB_RX1DTPPS;
    TXPPS = TX1_CK1;

    TX1STAbits.TXEN = 0;
    
    RC1STAbits.CREN = 1;

    // Configure ADC to read address (RA0)
    ADCON1bits.ADFM = 1;
    ADCON1bits.ADCS = 3; // ADCRC
    ADCON0bits.CHS = MB_AD_CH;
    ADCON0bits.ADON = 1;
    ADCON0bits.GOnDONE = 1;

    // Enable interrupts for UART RX, ADC & IOC
    PIE0bits.IOCIE = 1;
    
    PIE1bits.ADIE = 1;
    PIE3bits.RC1IE = 1;

    PIE4bits.TMR2IE = 1;
    
    //  Enable interrupts
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
    
    //current position unknown
    current_position = -1;
    target_position = -1;
    
    /*
     * Main loop:
     * Handle received packets
     * Handle TX errors
     * go to sleep if no receive/transmit is in progress
     */
    while (1)
    {
        if (status.motor_calibrating) {
            motor_calibrate();
        }
        if (status.rx)
        {
            if (modbus_process_packet(&mbconf, &mbbuffer) == MB_NO_ERR)
            {
                modbus_start_transfer();
            }
            else 
            {
                mbbuffer.len = 0;
                mbbuffer.pos = 0;
                mbbuffer.overflow = 0;
            }
            status.rx = 0;
        }
        if (RC1STAbits.OERR)
        {
            RC1STAbits.CREN = 0;
            RC1STAbits.CREN = 1;
        }
        if (status.tx &&  TX1STAbits.TRMT == 1 && PIE3bits.TX1IE == 0)
        {
            status.tx = 0;
            MB_LATA.TE = 0;
            TX1STAbits.TXEN = 0;
            mbbuffer.len = 0;
            mbbuffer.pos = 0;
            mbbuffer.overflow = 0;
        }
        if (status.tx_err)
        {
            // Handle transmit error
            nop();
        }
        if (status.adc_rdy)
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
        if (!status.running && target_position != current_position) {
            motor_start();
        }
        if ((status.fields ^ STAT_MOTOR) == 0)
        {
            // Goto sleep
            nop();
        }
    }

    return 0;
}


enum mb_cmd_t {
    CMD_FW_VERSION = 1,
    CMD_POSITION = 2,
    CMD_QUARTER_TURN_TIME = 3,
    CMD_CALIBRATE = 4,
    CMD_MANUEL_CALIBRATION = 5,
    CMD_STATUS = 6,
    CMD_CLEAR_ERROR = 7,
};

/*
 * Following values are readable
 * status
 * position
 */
err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data)
{
    if (type != HOLDING_REGISTER)
    {
        return MB_ILLEGAL_DATA_ADDR;
    }
    switch (reg)
    {
        case CMD_FW_VERSION:
            *data = DEVICE_ID << 8 | FW_VERSION;
            break;
        case CMD_STATUS:
            *data = status.fields;
            break;
        case CMD_POSITION:
            *((int16_t *) data) = current_position;
            break;
        case CMD_QUARTER_TURN_TIME:
            *((int16_t *) data) = quarter_turn_time;
            break;
        default:
            return MB_ILLEGAL_DATA_ADDR;
    }
    return MB_NO_ERR;
}


/*
  Following values are writable
 * position
 * calibrate
 * clear error
 */
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data)
{
    if (type != HOLDING_REGISTER)
    {
        return MB_ILLEGAL_DATA_ADDR;
    }
    switch (reg)
    {
        case CMD_POSITION:
            target_position = data & 0xf;
            break;
        case CMD_CALIBRATE:
            motor_start_calibration();
            break;
        case CMD_QUARTER_TURN_TIME:
            *((uint16_t *) &quarter_turn_time) = data;
            break;
        case CMD_MANUEL_CALIBRATION:
            target_position = data & 0xf;
            current_position = data & 0xf;
            break;
        case CMD_CLEAR_ERROR:
            status.motor_err = 0;
            break;
        default:
            return MB_ILLEGAL_DATA_ADDR;
    }
    return MB_NO_ERR;
}