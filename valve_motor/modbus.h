#ifndef __MODBUS_H__
#define __MODBUS_H__
#include <stdint.h>
#include <stdbool.h>

enum mb_func_t
{

    MB_READ_COILS = 0x01,
    MB_READ_DISCRETE_INPUTS = 0x02,
    MB_READ_HOLDING_REGISTERS = 0x03,
    MB_READ_INPUT_REGISTERS = 0x04,
    MB_WRITE_SINGLE_COIL = 0x05,
    MB_WRITE_SINGLE_REGISTER = 0x06,
    MB_READ_EXCEPTION_STATUS = 0x07,
    MB_WRITE_MULTIPLE_COILS = 0x0F,
    MB_WRITE_MULTIPLE_REGISTERS = 0x10,
    MB_REPORT_SLAVE_ID = 0x11,
    MB_MASK_WRITE_REGISTER = 0x16
};

enum mb_register_type_t
{
    COIL = 1,
    DISCRETE_INPUT = 2,
    HOLDING_REGISTER = 3,
    INPUT_REGISTER = 4
};

enum mb_err_t
{
    MB_NO_ERR = 0,
    MB_ILLEGAL_FUNC = 0x1,
    MB_ILLEGAL_DATA_ADDR = 0x2,
    MB_ILLEGAL_DATA_VAL = 0x3,
    MB_SLAVE_FAILURE = 0x4,
    MB_OVERFLOW = 5,
    MB_WRONG_ADDR = 10,
    MB_CRC_FAILED =  11
};

typedef int8_t err_t;
typedef err_t (*mb_read)(enum mb_register_type_t type, uint16_t reg, uint16_t *data);
typedef err_t (*mb_write)(enum mb_register_type_t type, uint16_t reg, uint16_t data);

struct mb_data_t
{
    union
    {
        struct
        {
            uint8_t addr;
            uint8_t func;
            uint16_t reg;
            union {
                uint16_t len;
                uint8_t payload_short;
            };
            union {
                uint8_t payload;
                uint8_t byte_count;
            };
            uint8_t payload_long;
        } pdu;
        struct {
            uint8_t addr;
            uint8_t func;
            uint8_t len;
            uint8_t payload;
        } rsp;
        struct {
            uint8_t addr;
            uint8_t func;
            uint8_t code;
            uint16_t crc;
        } err;
        uint8_t buffer[32];
    };
    uint8_t overflow;
    uint8_t len;
    uint8_t pos;
};


struct mb_conf_t
{
    uint16_t addr;
    mb_read read;
    mb_write write;
};

uint16_t modbus_crc(uint8_t *data, uint8_t len);
bool modbus_check_address(struct mb_conf_t *conf, struct mb_data_t *data);
bool modbus_check_crc(struct mb_data_t *data);
enum mb_err_t modbus_decode(struct mb_data_t *data, enum mb_register_type_t *type, bool *write, uint16_t *len);
enum mb_err_t modbus_process_packet(struct mb_conf_t *conf, struct mb_data_t *packet);

#endif // __MODBUS_H__