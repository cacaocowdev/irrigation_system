#include <xc.h>

#include <stdint.h>
#include <stdbool.h>

#include "modbus.h"

#pragma config FEXTOSC = OFF     // External Oscillator Mode Selection bits->EC (external clock) 16 MHz and above
#pragma config RSTOSC = HFINTOSC_32MHZ     // Power-up Default Value for COSC bits->HFINTOSC (32 MHz)
#pragma config CLKOUTEN = OFF     // Clock Out Enable bit->CLKOUT function is disabled; I/O function on RA4
#pragma config VDDAR = HI     // VDD Range Analog Calibration Selection bit->Internal analog systems are calibrated for operation between VDD = 2.3V - 5.5V

//CONFIG2
#pragma config MCLRE = EXTMCLR     // Master Clear Enable bit->If LVP = 0, MCLR pin is MCLR; If LVP = 1, RA3 pin function is MCLR
#pragma config PWRTS = PWRT_OFF     // Power-up Timer Selection bits->PWRT is disabled
#pragma config WDTE = OFF     // WDT Operating Mode bits->WDT disabled; SEN is ignored
#pragma config BOREN = ON     // Brown-out Reset Enable bits->Brown-out Reset Enabled, SBOREN bit is ignored
#pragma config BORV = LO     // Brown-out Reset Voltage Selection bit->Brown-out Reset Voltage (VBOR) set to 1.9V
#pragma config PPS1WAY = ON     // PPSLOCKED One-Way Set Enable bit->The PPSLOCKED bit can be set once after an unlocking sequence is executed; once PPSLOCKED is set, all future changes to PPS registers are prevented
#pragma config STVREN = ON     // Stack Overflow/Underflow Reset Enable bit->Stack Overflow or Underflow will cause a reset

//CONFIG4
#pragma config BBSIZE = BB512     // Boot Block Size Selection bits->512 words boot block size
#pragma config BBEN = OFF     // Boot Block Enable bit->Boot Block is disabled
#pragma config SAFEN = OFF     // SAF Enable bit->SAF is disabled
#pragma config WRTAPP = OFF     // Application Block Write Protection bit->Application Block is not write-protected
#pragma config WRTB = OFF     // Boot Block Write Protection bit->Boot Block is not write-protected
#pragma config WRTC = OFF     // Configuration Registers Write Protection bit->Configuration Registers are not write-protected
#pragma config WRTSAF = OFF     // Storage Area Flash (SAF) Write Protection bit->SAF is not write-protected
#pragma config LVP = ON     // Low Voltage Programming Enable bit->Low Voltage programming enabled. MCLR/Vpp pin function is MCLR. MCLRE Configuration bit is ignored.

//CONFIG5
#pragma config CP = OFF     // User Program Flash Memory Code Protection bit->User Program Flash Memory code protection is disabled

/*
 * Bit 0: Modbus RX
 * Bit 1: Modbus TX
 * Bit 2: Motor
 */
uint8_t status;

#define STAT_MB_RX 1
#define STAT_MB_TX 2
#define STAT_MB_TX_ERR 4
#define STAT_MOTOR 8
#define STAT_5  16
#define STAT_6  32
#define STAT_7  64
#define STAT_8 128

#define MODBUS_TIMEOUT 100

void stop_motor(void);

struct mb_data_t mbbuffer;

err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data);
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data);

struct mb_conf_t mbconf = { 0xF, read_value, write_value };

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
        if (IOCAFbits.IOCAF4)
        {
            // Switch limit 1 changed
            if (PORTAbits.RA4)
            {
                stop_motor();
            }
        }

        if (IOCAFbits.IOCAF5)
        {
            // Switch limit 2 changed
            if (PORTAbits.RA5)
            {
                stop_motor();
            }
        }

        // Clear interrupt
        IOCAF = 0;
        IOCCF = 0;
    }

    if (PIR1bits.RC1IF && PIE1bits.RC1IE)
    {
        if (mbbuffer.pos == 0)
        {
            // Start timer2
            T2TMR = 0;
            T2CONbits.ON = 1;
        } 
        // Handle uart rx
        uint8_t rx = RC1REG;
        // Reset modbus timeout
        if (!(status & STAT_MB_TX))
        {
            T2TMR = 0;
        }

        // Stop writing to buffer if buffer is full
        if (mbbuffer.len >= sizeof(mbbuffer.buffer))
        {
            mbbuffer.overflow = 1;
        }
        else if (status & STAT_MB_TX)
        {
            if (rx != mbbuffer.buffer[mbbuffer.pos-1])
            {
                status |= STAT_MB_TX_ERR;
            }
        }
        else
        {
            mbbuffer.buffer[mbbuffer.len++] = rx;
        }
    }

    // Timeout modbus receive
    if (PIR1bits.TMR2IF && PIE1bits.TMR2IE)
    {
        status |= STAT_MB_RX;
        PIE1bits.RC1IE = 0; // Turn off UART RX, this packet has to be handled before the next one can be handled
        PIR1bits.TMR2IF = 0;
    }

    if (PIR0bits.TMR0IF && PIE0bits.TMR0IE)
    {
        PIR0bits.TMR0IF = 0;
        status |= STAT_MOTOR;
        // Stop motor
        stop_motor();
    }

    
    if (PIR1bits.ADIF && PIE1bits.ADIE)
    {
        uint16_t addr_raw = ADRESH << 8 & ADRESL;
        // TODO: Calculate and set address
        PIR1bits.ADIF = 0;
    }

    // Write next byte in modbus buffer to uart
    if (PIR1bits.TX1IF && PIE1bits.TX1IE)
    {
        TX1REG = mbbuffer.buffer[mbbuffer.pos];
        if (mbbuffer.pos >= mbbuffer.len)
        {
            PIE1bits.TX1IE = 0;
            mbbuffer.pos = 0;
            LATCbits.LATC0 = 0;
        }
    }

}

enum motor_direction_t {
    DIRECTION_1,
    DIRECTION_2
};

void start_motor(enum motor_direction_t direction)
{
    switch (direction)
    {
        case DIRECTION_1:
        {
            LATCbits.LATC3 = 1;
        }
        case DIRECTION_2:
        {
            LATCbits.LATC4 = 1;
        }
    }
    T0CON0bits.EN = 1;
}

void stop_motor()
{
    LATC &= 0xff ^ (1 << 3 | 1 << 4);
    T0CON0bits.EN = 0;
}

void motor_turn_one()
{
    LATCbits.LATC3 = 1;
    T0CON0bits.EN = 1;
}

void motor_turn_two()
{
    LATCbits.LATC4 = 1;
    T0CON0bits.EN = 1;
}

int modbus_start_transfer()
{
    LATCbits.LATC0 = 1;
    PIE1bits.TX1IE = 1;
}

void nop()
{
    asm("NOP");
}

int main(void)
{

    // Set system clock to 32 MHz
    OSCEN = (0 << _OSCEN_HFOEN_POSN)   // HFOEN disabled
        | (0 << _OSCEN_MFOEN_POSN)   // MFOEN disabled
        | (0 << _OSCEN_LFOEN_POSN)   // LFOEN disabled
        | (0 << _OSCEN_ADOEN_POSN);  // ADOEN disabled
    OSCFRQ = (5 << _OSCFRQ_FRQ_POSN);  // FRQ 32_MHz
    OSCTUNE = (0 << _OSCTUNE_TUN_POSN);  // TUN 0x0

    // Set pins as output (RA2, RC0, RC1, RC2, RC3, RC4)
    TRISA = 0xff ^ (1 << 2);
    TRISC = 0xff ^ (1 << 0 | 1 << 1 | 1 << 2 | 1 << 3 | 1 << 4);
    
    // Set pins as digital I/O (RA2, RA4, RA5, RC0, RC1, RC2, RC3, RC4)
    ANSELA = 0xff ^ (1 << 2 | 1 << 4 | 1 << 5);
    ANSELC = 0xff ^ (1 << 0 | 1 << 1 | 1 << 2 | 1 << 3 | 1 << 4);

    // Turn off slewrate for motorcontrol (RC3 & RC4)
    SLRCONC = 0xff ^ (1 << 3 | 1 << 4);

    // Configure IOC for limit switches (RA4 & RA 5)
    IOCAP |= 1 << 4 | 1 << 5;
    IOCAN |= 1 << 4 | 1 << 5;

    // Set Modbus /RE (RC1), everything else low
    LATC = 0 << 1;

    // Configure Timer0 for maximum drive time of motor (~10s)
    T0CON0 = 1 << 4;
    T0CON1 = 0x4 << 5 | 1 << 4 | 0xf << 0;
    TMR0H = 0x0;
    TMR0L = 10;

    // Configure Timer2 for modbus timeout (~1.2ms)
    T2CLKCON = 4; // LFINTOSC
    T2CON = 4 << 4; // 1:16 Prescaler
    T2PR = 3;
    T2HLT = 8; // Oneshot software triggered

    // Configure UART 19.6kHz
    SP1BRGL = 25;

    INTPPS = 0;
    T0CKIPPS = 0;
    ADACTPPS = 0;
    RX1PPS = (2<<3) | 2; // RC2 -> UART TX
    RA2PPS = 0x05; // RA2 -> TX1/CK1

    TX1STAbits.TXEN = 1;
    
    RC1STA = (1 << _RC1STA_SPEN_POSN)
                        | 1 << _RC1STA_CREN_POSN;

    // Configure ADC to read address (RA0)
    ADCON1 = 1 << 7 | 3 << 4;
    ADCON0 = 3;

    // Enable interrupts for UART RX & IOC
    PIE0bits.IOCIE = 1;
    
    PIE1 = 1 << 4 // UART RX
           | 1;   // ADC

    
    //  Enable interrupts
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;

    /*
     * Main loop:
     * Handle received packets
     * Handle TX errors
     * go to sleep if no receive/transmit is in progress
     */
    while (1)
    {
        if (status & STAT_MB_RX)
        {
            if (modbus_process_packet(&mbconf, &mbbuffer) == MB_NO_ERR);
            {
                modbus_start_transfer();
            }
            status |= STAT_MB_TX;
        }
        if ((status & STAT_MB_TX) && PIE1bits.TX1IE == 0)
        {
            status ^= STAT_MB_TX;
            mbbuffer.len = 0;
            mbbuffer.pos = 0;
            PIE1bits.RC1IE = 1;
        }
        if (status & STAT_MB_TX_ERR)
        {
            // Handle transmit error
            nop();
        }
        if ((status ^ STAT_MOTOR) == 0)
        {
            // Goto sleep
            //SLEEP();
            nop();
        }
    }

    return 0;
}

/*
  Following values are readable
  Limit switches (2)
  Error
  Position ?
*/
err_t read_value(enum mb_register_type_t type, uint16_t reg, uint16_t *data)
{
    if (type != HOLDING_REGISTER)
    {
        return MB_ILLEGAL_DATA_ADDR;
    }
    switch (reg)
    {
        case 0x1:
            *data = status;
            break;
        case 0x2:
            *data = PORTA;
        default:
            return MB_ILLEGAL_DATA_ADDR;
    }
    return MB_NO_ERR;
}

/*
  Following values are writable
  Turn motor
*/
err_t write_value(enum mb_register_type_t type, uint16_t reg, uint16_t data)
{
    if (type != COIL)
    {
        return MB_ILLEGAL_DATA_ADDR;
    }
    switch (reg)
    {
        case 0x1:
            motor_turn_one();
            break;
        case 0x2:
            motor_turn_two();
            break;
        default:
            return MB_ILLEGAL_DATA_ADDR;
    }
    return MB_NO_ERR;
}