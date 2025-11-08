#include "modbus.h"
#include "stdio.h"

uint16_t crc_table[] = {
    0X0000, 0xcc01,
    0xd801, 0x1400,
    0xf001, 0x3c00,
    0x2800, 0xe401,
    0xa001, 0x6c00,
    0x7800, 0xb401,
    0x5000, 0x9c01,
    0x8801, 0x4400
};

uint16_t modbus_crc(uint8_t *data, uint16_t len)
{
    uint16_t remainder = 0xffff;
    for (uint16_t i = 0; i < len; i++)
    {
        remainder ^= (data[i] & 0x0f);
        remainder = crc_table[remainder & 0x0f] ^ (remainder >> 4);
        remainder ^= (data[i] >> 4) & 0x0f;
        remainder = crc_table[remainder & 0x0f] ^ (remainder >> 4);
    }

    return remainder;
}

bool modbus_check_address(struct mb_conf_t *conf, struct mb_data_t *data)
{
    int i = 0;
    while (data->buffer[i] == 0 && i < sizeof(data->buffer))
    {
        ++i;
    }
    if (i > 0 && data->buffer[i] == conf->addr)
    {
        for (uint8_t j = 0; j < sizeof(data->buffer)-i; j++)
        {
            ((uint8_t *) data)[j] = ((uint8_t *) data)[j+i];
        }
        data->len -= i;
    }
    return data->pdu.addr == conf->addr;
}

bool modbus_check_crc(struct mb_data_t *data)
{
    uint16_t pcrc = data->buffer[data->len-2] | (data->buffer[data->len-1] << 8);
    uint16_t ccrc = modbus_crc(data->buffer, data->len-2);
    return pcrc == ccrc;
}

enum mb_err_t modbus_decode(struct mb_data_t *data, enum mb_register_type_t *type, bool *write, uint16_t *len)
{
    enum mb_func_t func = data->pdu.func;
    *len = 8;
    *write = false;
    switch (func)
    {
        case MB_READ_DISCRETE_INPUTS:
            *type = DISCRETE_INPUT;
            break;
        case MB_READ_INPUT_REGISTERS:
            *type = INPUT_REGISTER;
            break;
        case MB_WRITE_MULTIPLE_COILS:
            *len = 9 + (data->pdu.byte_count);
        case MB_WRITE_SINGLE_COIL:
            *write = true;
        case MB_READ_COILS:
            *type = COIL;
            break;
        case MB_WRITE_MULTIPLE_REGISTERS:
            *len = 9 + (data->pdu.byte_count);
        case MB_WRITE_SINGLE_REGISTER:
            *write = true;
        case MB_READ_HOLDING_REGISTERS:
            *type = HOLDING_REGISTER;
            break;
        default:
            // Unknown function
            return MB_ILLEGAL_FUNC;
    }
    return MB_NO_ERR;
}

void modbus_error_packet(struct mb_data_t *packet, err_t reason)
{
    packet->err.func += 0x80;
    packet->err.code = reason;
    packet->len = 3;
}

err_t modbus_process_packet(struct mb_conf_t *conf, struct mb_data_t *packet)
{
    // Check address
    if (!modbus_check_address(conf, packet))
    {
        return -MB_WRONG_ADDR;
    }
    
    if (packet->overflow)
    {
        modbus_error_packet(packet, MB_OVERFLOW);
        goto crc;
    }

    // Check crc
    if (!modbus_check_crc(packet))
    {
        return -MB_CRC_FAILED;
    }

    enum mb_register_type_t reg_type;
    bool write;
    uint16_t len;

    enum mb_err_t err = modbus_decode(packet, &reg_type, &write, &len);
    if (err)
    {
        modbus_error_packet(packet, MB_ILLEGAL_FUNC);
        goto crc;
    }

    packet->len = len;
    if (len > sizeof(struct mb_data_t))
    {
        modbus_error_packet(packet, MB_OVERFLOW);
        goto crc;
    }

    if (write)
    {
        uint16_t count = 1;
        uint16_t addr = (packet->pdu.reg << 8) | (packet->pdu.reg >> 8);
        uint8_t *values = &packet->pdu.payload_short;
        if (packet->pdu.func == MB_WRITE_MULTIPLE_COILS || packet->pdu.func == MB_WRITE_MULTIPLE_REGISTERS)
        {
            count = packet->pdu.byte_count;
            values = &packet->pdu.payload_long;
        }
        if (packet->pdu.func == MB_WRITE_MULTIPLE_COILS)
        {
            count *= 8;
        }

        for (uint16_t i = 0; i < count; i++)
        {
            uint16_t value = (values[i*2] << 8) | (values[i*2+1]);
            if (packet->pdu.func == MB_WRITE_MULTIPLE_COILS)
            {
                value = values[i / 8] >> (i & 0x7);
            }
            err_t err = conf->write(reg_type, addr+i, value);
            if (err)
            {
                modbus_error_packet(packet, err);
                goto crc;
            }

        }

        if (packet->pdu.func == MB_WRITE_SINGLE_COIL || packet->pdu.func ==  MB_WRITE_SINGLE_REGISTER)
        {
            // Echo back the same packet, since CRC is always recalculated exclude it from packet length
            packet->len -= 2;
        }
        else
        {
            // Echo back just the header without the data
            packet->len = 6;
        }
    }
    else
    {
        uint16_t count = (packet->pdu.len >> 8) | (packet->pdu.len << 8);
        uint16_t addr = (packet->pdu.reg << 8) | (packet->pdu.reg >> 8);
        uint8_t *values = &packet->rsp.payload;
        uint8_t *values_c = values;
        while (values_c < packet->buffer+sizeof(packet->buffer))
        {
            *values_c = 0;
            values_c++;
        }
        for (uint16_t i = 0; i < count; i++)
        {
            uint16_t value;
            err_t err = conf->read(reg_type, addr+i, &value);
            if (err)
            {
                modbus_error_packet(packet, err);
                goto crc;
            }
            if (packet->pdu.func == MB_READ_COILS || packet->pdu.func == MB_READ_DISCRETE_INPUTS)
            {
                values[i/8] |= value << (i & 0x7);
            }
            else
            {
                values[i*2] = value >> 8;
                values[i*2+1] = value & 0xff;
            }
        }

        // Set byte count
        if (packet->pdu.func == MB_READ_COILS || packet->pdu.func == MB_READ_DISCRETE_INPUTS)
        {
            packet->rsp.len = count / 8 + 1;
        }
        else
        {
            packet->rsp.len = count << 1;
        }
        packet->len = 3 + packet->rsp.len;
    }

    // Calculate CRC
crc:
    *((uint16_t*)&packet->buffer[packet->len]) = modbus_crc(packet->buffer, packet->len);
    packet->len += 2;
    
    return MB_NO_ERR;
}