/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author         Notes
 * 2020-04-15    xiangxistu      the first version
 */

#include "cmux.h"
#include "stdio.h"
#include "global.h"

// bits: Poll/final, Command/Response, Extension
#define CMUX_CONTROL_PF 16
#define CMUX_ADDRESS_CR 2
#define CMUX_ADDRESS_EA 1
// the types of the frames
#define CMUX_FRAME_SABM 47
#define CMUX_FRAME_UA 99
#define CMUX_FRAME_DM 15
#define CMUX_FRAME_DISC 67
#define CMUX_FRAME_UIH 239
#define CMUX_FRAME_UI 3
// the types of the control channel commands
#define CMUX_C_CLD 193
#define CMUX_C_TEST 33
#define CMUX_C_MSC 225
#define CMUX_C_NSC 17
// basic mode flag for frame start and end
#define CMUX_HEAD_FLAG (unsigned char)0xF9

#define CMUX_DHCL_MASK       63         /* DLCI number is port number, 63 is the mask of DLCI; C/R bit is 1 when we send data */
#define CMUX_DATA_MASK       127        /* when data length is out of 127( 0111 1111 ), we must use two bytes to describe data length in the cmux frame */
#define CMUX_HIGH_DATA_MASK  32640      /* 32640 (‭ 0111 1111 1000 0000 ‬), the mask of high data bits */

#define CMUX_COMMAND_IS(command, type) ((type & ~CMUX_ADDRESS_CR) == command)
#define CMUX_PF_ISSET(frame) ((frame->control & CMUX_CONTROL_PF) == CMUX_CONTROL_PF)
#define CMUX_FRAME_IS(type, frame) ((frame->control & ~CMUX_CONTROL_PF) == type)

#define min(a, b) ((a) <= (b) ? (a) : (b))

/* increases buffer pointer by one and wraps around if necessary */
#define INC_BUF_POINTER(buf, p)  \
    (p)++;                       \
    if ((p) == (buf)->end_point) \
        (p) = (buf)->data;

/* Tells, how many chars are saved into the buffer */
#define cmux_buffer_length(buff) (((buff)->read_point > (buff)->write_point) ? (CMUX_BUFFER_SIZE - ((buff)->read_point - (buff)->write_point)) : ((buff)->write_point - (buff)->read_point))

/* Tells, how much free space there is in the buffer */
#define cmux_buffer_free(buff) (((buff)->read_point > (buff)->write_point) ? ((buff)->read_point - (buff)->write_point) : (CMUX_BUFFER_SIZE - ((buff)->write_point - (buff)->read_point)))

#define CMUX_THREAD_STACK_SIZE (configMINIMAL_STACK_SIZE * 1) //(CMUX_RECV_READ_MAX + 1536)
#define CMUX_THREAD_PRIORITY (tskIDLE_PRIORITY + 2) //(tskIDLE_PRIORITY + 8)

#define CMUX_RECIEVE_RESET 0
#define CMUX_RECIEVE_BEGIN 1
#define CMUX_RECIEVE_PROCESS 2
#define CMUX_RECIEVE_END 3

#define CMUX_EVENT_RX_NOTIFY (1 << 0) /* serial incoming a byte */
#define CMUX_EVENT_CHANNEL_OPEN (1 << 1)
#define CMUX_EVENT_CHANNEL_CLOSE (1 << 2)
#define CMUX_EVENT_CHANNEL_OPEN_REQ (1 << 3)
#define CMUX_EVENT_CHANNEL_CLOSE_REQ (1 << 4)
#define CMUX_EVENT_FUNCTION_EXIT (1 << 5)

/* reversed, 8-bit, poly=0x07 */
const uint8_t cmux_crctable[256] = {
    0x00, 0x91, 0xE3, 0x72, 0x07, 0x96, 0xE4, 0x75,
    0x0E, 0x9F, 0xED, 0x7C, 0x09, 0x98, 0xEA, 0x7B,
    0x1C, 0x8D, 0xFF, 0x6E, 0x1B, 0x8A, 0xF8, 0x69,
    0x12, 0x83, 0xF1, 0x60, 0x15, 0x84, 0xF6, 0x67,
    0x38, 0xA9, 0xDB, 0x4A, 0x3F, 0xAE, 0xDC, 0x4D,
    0x36, 0xA7, 0xD5, 0x44, 0x31, 0xA0, 0xD2, 0x43,
    0x24, 0xB5, 0xC7, 0x56, 0x23, 0xB2, 0xC0, 0x51,
    0x2A, 0xBB, 0xC9, 0x58, 0x2D, 0xBC, 0xCE, 0x5F,
    0x70, 0xE1, 0x93, 0x02, 0x77, 0xE6, 0x94, 0x05,
    0x7E, 0xEF, 0x9D, 0x0C, 0x79, 0xE8, 0x9A, 0x0B,
    0x6C, 0xFD, 0x8F, 0x1E, 0x6B, 0xFA, 0x88, 0x19,
    0x62, 0xF3, 0x81, 0x10, 0x65, 0xF4, 0x86, 0x17,
    0x48, 0xD9, 0xAB, 0x3A, 0x4F, 0xDE, 0xAC, 0x3D,
    0x46, 0xD7, 0xA5, 0x34, 0x41, 0xD0, 0xA2, 0x33,
    0x54, 0xC5, 0xB7, 0x26, 0x53, 0xC2, 0xB0, 0x21,
    0x5A, 0xCB, 0xB9, 0x28, 0x5D, 0xCC, 0xBE, 0x2F,
    0xE0, 0x71, 0x03, 0x92, 0xE7, 0x76, 0x04, 0x95,
    0xEE, 0x7F, 0x0D, 0x9C, 0xE9, 0x78, 0x0A, 0x9B,
    0xFC, 0x6D, 0x1F, 0x8E, 0xFB, 0x6A, 0x18, 0x89,
    0xF2, 0x63, 0x11, 0x80, 0xF5, 0x64, 0x16, 0x87,
    0xD8, 0x49, 0x3B, 0xAA, 0xDF, 0x4E, 0x3C, 0xAD,
    0xD6, 0x47, 0x35, 0xA4, 0xD1, 0x40, 0x32, 0xA3,
    0xC4, 0x55, 0x27, 0xB6, 0xC3, 0x52, 0x20, 0xB1,
    0xCA, 0x5B, 0x29, 0xB8, 0xCD, 0x5C, 0x2E, 0xBF,
    0x90, 0x01, 0x73, 0xE2, 0x97, 0x06, 0x74, 0xE5,
    0x9E, 0x0F, 0x7D, 0xEC, 0x99, 0x08, 0x7A, 0xEB,
    0x8C, 0x1D, 0x6F, 0xFE, 0x8B, 0x1A, 0x68, 0xF9,
    0x82, 0x13, 0x61, 0xF0, 0x85, 0x14, 0x66, 0xF7,
    0xA8, 0x39, 0x4B, 0xDA, 0xAF, 0x3E, 0x4C, 0xDD,
    0xA6, 0x37, 0x45, 0xD4, 0xA1, 0x30, 0x42, 0xD3,
    0xB4, 0x25, 0x57, 0xC6, 0xB3, 0x22, 0x50, 0xC1,
    0xBA, 0x2B, 0x59, 0xC8, 0xBD, 0x2C, 0x5E, 0xCF};

uint8_t cmux_frame_check(const uint8_t *input, int length)
{
    uint8_t fcs = 0xFF;
    int i;
    for (i = 0; i < length; i++)
    {
        fcs = cmux_crctable[fcs ^ input[i]];
    }
    return (0xFF - fcs);
}

// 设备列表
static freertos_device_t* device_list[MAX_DEVICES] = {0};
static int device_count = 0;

static size_t cmux_send_data(freertos_device_t *dev, int port, uint8_t type, const char *data, int length);
static struct cmux *cmux_list = NULL;
/* only one cmux object can be created */
static struct cmux *_g_cmux = NULL;

// 注册设备
int freertos_device_register(const char* name, void* dev,
                           int (*open)(void*, uint16_t),
                           int (*close)(void*),
                           size_t (*read)(void*, void*, size_t),
                           size_t (*write)(void*, const void*, size_t),
                           void (*rx_indicate)(void*, size_t)) {
    if (device_count >= MAX_DEVICES) return -1;
    freertos_device_t* new_dev = pvPortMalloc(sizeof(freertos_device_t));
    if (new_dev == NULL) return -1;
    new_dev->name = name;
    new_dev->dev = dev;
    new_dev->open = open;
    new_dev->close = close;
    new_dev->read = read;
    new_dev->write = write;
    new_dev->rx_indicate = rx_indicate;
    device_list[device_count++] = new_dev;
    return 0;
}

// 查找设备
freertos_device_t* freertos_device_find(const char* name) {
    for (int i = 0; i < device_count; i++) {
        if (strcmp(device_list[i]->name, name) == 0) {
            return device_list[i];
        }
    }
    return NULL;
}

/**
 * Get the cmux object that your used device.
 *
 * @param name       the name of your select device.
 *
 * @return  struct cmux object point
 */
struct cmux *cmux_object_find(const char *name)
{
    struct cmux *cmux = NULL;
    struct cmux *current = cmux_list;

    while (current != NULL)
    {
        if (strcmp(current->dev->name, name) == 0)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

cmux_vcom_device_t *cmux_vcom_find(const char *name)
{
	struct cmux *cmux = NULL;
	int i;

	if (name == NULL)
	{
		return NULL;
	}

	cmux = _g_cmux;

	if (cmux == NULL)
	{
		return NULL;
	}

	if (cmux->vcoms == NULL)
	{
		return NULL;
	}

	for (i = 0; i < cmux->vcom_num; i++)
	{
		if (cmux->vcoms[i].name != NULL &&
				strcmp(cmux->vcoms[i].name, name) == 0)
		{
			return &cmux->vcoms[i];
		}
	}

	return NULL;
}

/**
 *  allocate buffer for cmux object receive
 *
 * @param NULL
 *
 * @return  the point of struct cmux_buffer
 */
static struct cmux_buffer *cmux_buffer_init()
{
    struct cmux_buffer *buff = pvPortMalloc(sizeof(struct cmux_buffer));
    if (buff == NULL)
    {
        return NULL;
    }
    memset(buff, 0, sizeof(struct cmux_buffer));
    buff->read_point = buff->data;
    buff->write_point = buff->data;
    buff->end_point = buff->data + CMUX_BUFFER_SIZE;
    return buff;
}

/**
 *  destroy buffer for cmux object receive
 *
 * @param frame         the point of cmux_frame
 *
 * @return  NULL
 */
#define MY_TEST1
static void cmux_frame_destroy(struct cmux_frame *frame)
{
#ifdef MY_TEST1
    // 首先检查frame是否为NULL - 这是防止野指针的关键！
    if (frame == NULL) {
        return;
    }

    // 释放数据缓冲区
    if (frame->data != NULL) {
    	vPortFree(frame->data);
        frame->data = NULL;  // 设置为NULL防止重复释放
    }

    // 释放frame结构体
    vPortFree(frame);
#else
    if ((frame->data_length > 0) && frame->data)
    {
        vPortFree(frame->data);
    }
    if (frame)
    {
        vPortFree(frame);
    }
#endif
}

/**
 *  initial virtual serial for different channel, initial list for channel
 *
 * @param cmux          cmux object
 * @param channel       the number of virtual serial
 *
 * @return  NULL
 */
static void vcoms_cmux_frame_init(struct cmux *cmux, int channel)
{
    cmux->vcoms[channel].flist = NULL;
    cmux->vcoms[channel].frame_index = 0;
}

/**
 *  push cmux frame data into list for different channel virtual serial
 *
 * @param cmux          cmux object
 * @param channel       the number of virtual serial
 * @param frame         the point of frame data
 *
 * @return  0      successful
 *          -1   allocate memory failed
 */
static int cmux_frame_push(struct cmux *cmux, int channel, struct cmux_frame *frame)
{
    struct frame *frame_new = pvPortMalloc(sizeof(struct frame));
    if (frame_new == NULL)
    {
    	Debug_Printf(PRINT_LEVEL_LOG, "cmux_frame_push pvPortMalloc faild.\r\n");
        return -1;
    }

    memset(frame_new, 0, sizeof(struct frame));
    frame_new->frame = frame;
    frame_new->next = NULL;

    // 简单的链表操作
    if (cmux->vcoms[channel].flist == NULL)
    {
        cmux->vcoms[channel].flist = frame_new;
    }
    else
    {
        struct frame *current = cmux->vcoms[channel].flist;
        while (current->next != NULL)
        {
            current = current->next;
        }
        current->next = frame_new;
    }

    cmux->vcoms[channel].frame_index++;

    return 0;
}

/**
 *  pop cmux frame data from list for different channel virtual serial
 *
 * @param cmux          cmux object
 * @param channel       the number of virtual serial
 *
 * @return  frame_data  successful
 *          NULL     no message on the list
 */
static struct cmux_frame *cmux_frame_pop(struct cmux *cmux, int channel)
{
    struct frame *frame = NULL;
    struct cmux_frame *frame_data = NULL;

    if (cmux->vcoms[channel].flist != NULL)
    {
        frame = cmux->vcoms[channel].flist;
        frame_data = frame->frame;
        cmux->vcoms[channel].flist = frame->next;
        cmux->vcoms[channel].frame_index--;
        vPortFree(frame);
    }

    return frame_data;
}

/**
 *  write data into cmux buffer
 *
 * @param buff        the buffer of cmux object
 * @param input       the point of data
 * @param count       the length of data
 *
 * @return length     the length of write into cmux buffer
 *
 */
size_t cmux_buffer_write(struct cmux_buffer *buff, uint8_t *input, size_t count)
{
    int c = buff->end_point - buff->write_point;

    count = min(count, cmux_buffer_free(buff));
    if (count > c)
    {
        memcpy(buff->write_point, input, c);
        memcpy(buff->data, input + c, count - c);
        buff->write_point = buff->data + (count - c);
    }
    else
    {
        memcpy(buff->write_point, input, count);
        buff->write_point += count;
        if (buff->write_point == buff->end_point)
            buff->write_point = buff->data;
    }

    return count;
}

size_t cmux_buffer_data_size(struct cmux_buffer *buff)
{
    if (buff->write_point >= buff->read_point) {
        // 写指针没有回绕
        return buff->write_point - buff->read_point;
    } else {
        // 写指针已经回绕
        return CMUX_BUFFER_SIZE - (buff->read_point - buff->write_point);
    }
}

/**
 *  parse buffer for searching cmux frame
 *
 * @param buffer        the cmux buffer for cmux object
 *
 * @return  frame       successful
 *          NULL     no frame in the buffer
 */
static struct cmux_frame *cmux_frame_parse(struct cmux_buffer *buffer)
{
    int end;
    int length_needed = 5; /* channel, type, length, fcs, flag */
    uint8_t *data = NULL;
#ifdef  CMUX_CRC
    uint8_t fcs = 0xFF;
#endif
    struct cmux_frame *frame = NULL;

#ifdef  CMUX_CRC
    extern uint8_t cmux_crctable[256];
#endif

    /* Find start flag */
    while (!buffer->flag_found && cmux_buffer_length(buffer) > 0)
    {
        if (*buffer->read_point == CMUX_HEAD_FLAG)
            buffer->flag_found = 1;
        INC_BUF_POINTER(buffer, buffer->read_point);
    }
    if (!buffer->flag_found) /* no frame started */
    {
    	Debug_Printf(PRINT_LEVEL_LOG, "no frame started.\r\n");
        return NULL;
    }

    /* skip empty frames (this causes troubles if we're using DLC 62) */
    while (cmux_buffer_length(buffer) > 0 && (*buffer->read_point == CMUX_HEAD_FLAG))
    {
        INC_BUF_POINTER(buffer, buffer->read_point);
    }

    if (cmux_buffer_length(buffer) >= length_needed)
    {
        data = buffer->read_point;
        frame = (struct cmux_frame *)pvPortMalloc(sizeof(struct cmux_frame));
        if (frame == NULL)
        {
        	Debug_Printf(PRINT_LEVEL_LOG, "no frame.\r\n");
            return NULL;
        }
#ifdef MY_TEST1
        memset(frame, 0, sizeof(struct cmux_frame));
#endif
        frame->data = NULL;
#ifdef MY_TEST1
        frame->data_length = 0;
#endif

        frame->channel = ((*data & 0xFC) >> 2);

#ifdef  CMUX_CRC   //wangdl> 231226, no crc.
        fcs = cmux_crctable[fcs ^ *data];
#endif
        INC_BUF_POINTER(buffer, data);

        frame->control = *data;
#ifdef  CMUX_CRC   //wangdl> 231226, no crc.
        fcs = cmux_crctable[fcs ^ *data];
#endif
        INC_BUF_POINTER(buffer, data);

        frame->data_length = (*data & 254) >> 1;
#ifdef  CMUX_CRC   //wangdl> 231226, no crc.
        fcs = cmux_crctable[fcs ^ *data];
#endif
        /* frame data length more than 127 bytes */
        if ((*data & 1) == 0)
        {
            INC_BUF_POINTER(buffer,data);
            frame->data_length += (*data*128);
#ifdef  CMUX_CRC   //wangdl> 231226, no crc.
            fcs = cmux_crctable[fcs^*data];
#endif
            length_needed++;
        }
        length_needed += frame->data_length;
        if (cmux_buffer_length(buffer) < length_needed)
        {
            cmux_frame_destroy(frame);
            return NULL;
        }
        INC_BUF_POINTER(buffer, data);
        /* extract data */
        if (frame->data_length > 0)
        {
            frame->data = (unsigned char *)pvPortMalloc(frame->data_length);
            if (frame->data != NULL)
            {
                end = buffer->end_point - data;
                if (frame->data_length > end)
                {
                    memcpy(frame->data, data, end);
                    memcpy(frame->data + end, buffer->data, frame->data_length - end);
                    data = buffer->data + (frame->data_length - end);
                }
                else
                {
                    memcpy(frame->data, data, frame->data_length);
                    data += frame->data_length;
                    if (data == buffer->end_point)
                        data = buffer->data;
                }
#ifdef  CMUX_CRC   //wangdl> 231226, no crc.
                if (CMUX_FRAME_IS(CMUX_FRAME_UI, frame))
                {
                    for (end = 0; end < frame->data_length; end++)
                        fcs = cmux_crctable[fcs ^ (frame->data[end])];
                }
#endif
            }
            else
            {
                frame->data_length = 0;
				#ifdef MY_TEST1
                cmux_frame_destroy(frame);
                return NULL;
				#endif
            }
        }
        /* check FCS */
#ifdef  CMUX_CRC
        if (cmux_crctable[fcs ^ (*data)] != 0xCF)
#else
        if ((*data) != 0x00)   //wangdl> 20231225, now no crc, crc filed is 0x00.
#endif
        {
            cmux_frame_destroy(frame);
            buffer->flag_found = 0;
            return cmux_frame_parse(buffer);
        }
        else
        {
            /* check end flag */
            INC_BUF_POINTER(buffer, data);
            if (*data != CMUX_HEAD_FLAG)
            {
                cmux_frame_destroy(frame);
                buffer->flag_found = 0;
                return cmux_frame_parse(buffer);
            }
            else
            {
            }
            INC_BUF_POINTER(buffer, data);
        }
        buffer->read_point = data;
    }
    return frame;
}

/**
 *  invoke callback function
 *
 * @param cmux          cmux object
 * @param port          the number of virtual channel
 * @param size          the size of we receive from cmux
 *
 * @return  the point of write fucntion or NULL
 */
void cmux_vcom_isr(struct cmux *cmux, uint8_t port, size_t size)
{
    /* when receive data, we should notify user immediately. */
    if (cmux->vcoms[port].rx_indicate != NULL)
    {
        cmux->vcoms[port].rx_indicate(&cmux->vcoms[port], size);
    }
}

/**
 * save data from serial, push frame into list and invoke callback function
 *
 * @param   cmux  the point of cmux object
 * @param   buf     the address of receive data from uart
 * @param   len     the length of receive data
 */
static void cmux_recv_processdata(struct cmux *cmux, uint8_t *buf, size_t len)
{
    size_t count = len;
    struct cmux_frame *frame = NULL;

//    cmux_buffer_write(cmux->buffer, buf, count);

    while ((frame = cmux_frame_parse(cmux->buffer)) != NULL)
    {
        /* distribute different data */
        if ((CMUX_FRAME_IS(CMUX_FRAME_UI, frame) || CMUX_FRAME_IS(CMUX_FRAME_UIH, frame)))
        {
            if (frame->channel > 0)
            {
                /* receive data from logical channel, distribution them */
                cmux_frame_push(cmux, frame->channel, frame);
                cmux_vcom_isr(cmux, frame->channel, frame->data_length);
            }
            else
            {
                /* control channel command */
                cmux_frame_destroy(frame);
            }
        }
        else
        {
            switch ((frame->control & ~CMUX_CONTROL_PF))
            {
				case CMUX_FRAME_UA:
					Debug_Printf(PRINT_LEVEL_LOG,"This is UA frame for channel(%d).\r\n", frame->channel);
					break;
				case CMUX_FRAME_DM:
					Debug_Printf(PRINT_LEVEL_LOG,"This is DM frame for channel(%d).\r\n", frame->channel);
					break;
				case CMUX_FRAME_SABM:
					Debug_Printf(PRINT_LEVEL_LOG,"This is SABM frame for channel(%d).\r\n", frame->channel);
					break;
				case CMUX_FRAME_DISC:
					Debug_Printf(PRINT_LEVEL_LOG,"This is DISC frame for channel(%d).\r\n", frame->channel);
					break;
				default:
					Debug_Printf(PRINT_LEVEL_LOG,"This is no find %d\r\n", frame->channel);
					break;
            }
            cmux_frame_destroy(frame);
        }
    }
}

/**
 *  assemble general data in the format of cmux
 *
 * @param dev           actual serial device
 * @param port          the number of virtual serial
 * @param type          the format of cmux frame
 * @param data          general data
 * @param length        the length of general data
 *
 * @return  length
 */
static size_t cmux_send_data(freertos_device_t *dev, int port, uint8_t type, const char *data, int length)
{
    /* flag, EA=1 C port, frame type, data_length 1-2 */
    uint8_t prefix[5] = {CMUX_HEAD_FLAG, CMUX_ADDRESS_EA | CMUX_ADDRESS_CR, 0, 0, 0};
    uint8_t postfix[2] = {0xFF, CMUX_HEAD_FLAG};
    int c, prefix_length = 4;

    /* EA=1, Command, let's add address */
    prefix[1] = prefix[1] | ((CMUX_DHCL_MASK & port) << 2);
    /* cmux control field */
    prefix[2] = type;

    if (length > CMUX_DATA_MASK)
    {
        prefix_length = 5;
        prefix[3] = ((CMUX_DATA_MASK & length) << 1);
        prefix[4] = (CMUX_HIGH_DATA_MASK & length) >> 7;
    }
    else
    {
        prefix[3] = 1 | (length << 1);
    }
    /* CRC checksum */
    postfix[0] = cmux_frame_check(prefix + 1, prefix_length - 1);

    c = dev->write(dev->dev, prefix, prefix_length);
    if (c != prefix_length)
    {
        return 0;
    }
    if (length > 0)
    {
        c = dev->write(dev->dev, data, length);
        if (length != c)
        {
            return 0;
        }
    }
    c = dev->write(dev->dev, postfix, 2);
    if (c != 2)
    {
        return 0;
    }
    return length;
}

/**
 * Receive thread , store serial data
 *
 * @param cmux    the point of cmux object structure
 *
 * @return  0  we shouldn't let the receive thread return data, receive thread need keep alive all the time
 */
static void cmux_recv_thread(void *parameter)
{
    struct cmux *cmux = cmux_object_find("scm_uart");
    EventBits_t event;
    size_t len;

    while (1)
    {
        event = xEventGroupWaitBits(cmux->event, CMUX_EVENT_RX_NOTIFY, pdTRUE, pdFALSE, portMAX_DELAY);
        if (event & CMUX_EVENT_RX_NOTIFY)
        {
            do
            {
                len = cmux_buffer_data_size(cmux->buffer);

            	if (len)
                {
//            		Debug_Printf(PRINT_LEVEL_LOG,"recv len = %d\r\n", len);
                    cmux_recv_processdata(cmux, cmux->buffer, len);
                }

            } while (len);
        }

        vTaskDelay(1UL);
    }
}

/**
 * cmux object init function
 *
 * @param object        the point of cmux object
 * @param name          the actual serial name
 * @param vcom_num      the channel of virtual channel
 * @param user_data     private data
 *
 * @return  0      successful
 *          -1   allocate memory failed
 */
int cmux_init(struct cmux *object, const char *name, uint8_t vcom_num, void *user_data)
{
    static uint8_t count = 1;
    char tmp_name[32] = {0};

    if (_g_cmux == NULL)
    {
        _g_cmux = object;
    }
    else
    {
        return -1;
    }

    object->dev = freertos_device_find(name);
    if (object->dev == NULL)
    {
        return -1;
    }

    object->vcom_num = vcom_num;
    object->vcoms = pvPortMalloc(vcom_num * sizeof(cmux_vcom_device_t));
    if (object->vcoms == NULL)
    {
        return -1;
    }
    memset(object->vcoms, 0, vcom_num * sizeof(cmux_vcom_device_t));

    object->buffer = cmux_buffer_init();
    if (object->buffer == NULL)
    {
        vPortFree(object->vcoms);
        return -1;
    }

    object->event = xEventGroupCreate();
    if (object->event == NULL)
    {
        vPortFree(object->vcoms);
        vPortFree(object->buffer);
        return -1;
    }

    object->user_data = user_data;

    // 添加到cmux列表
    object->next = cmux_list;
    cmux_list = object;

    snprintf(tmp_name, sizeof(tmp_name), "cmux%d", count);
    BaseType_t result = xTaskCreate(cmux_recv_thread,
                                   tmp_name,
                                   CMUX_THREAD_STACK_SIZE,
                                   object,
                                   CMUX_THREAD_PRIORITY,
                                   &object->recv_tid);
    if (result != pdPASS)
    {
        vPortFree(object->vcoms);
        vPortFree(object->buffer);
        vEventGroupDelete(object->event);
        return -1;
    }

    return 0;
}

/**
 * start cmux function
 *
 * @param object    the point of cmux object
 *
 * @return  the result
 */
int cmux_start(struct cmux *object)
{
    int result = 0;

    if (object->ops->start != NULL)
    {
        result = object->ops->start(object);
        if (result != 0)
            return result;
    }

    /* attach cmux control channel */
    cmux_attach(object, 0, "cmux_ctl", 0, NULL);

    return result;
}

/**
 * stop cmux function
 *
 * @param object    the point of cmux object
 *
 * @return  the result
 */
int cmux_stop(struct cmux *object)
{
    if (object->ops->stop != NULL)
    {
        object->ops->stop(object);
    }

    /* we should send CMUX_FRAME_DM frame, close cmux control connect channel */
    cmux_send_data(object->dev, 0, CMUX_FRAME_DISC | CMUX_CONTROL_PF, NULL, 0);

    return 0;
}

/**
 * control cmux function
 *
 * @param object        the point of cmux object
 *
 * @return  -1   haven't support control function
 */
int cmux_control(struct cmux *object, int cmd, void *args)
{
    return -1;
}

// 外部信号量声明
extern SemaphoreHandle_t cmux_channel_rx_sem[3];

/**
 * 虚拟串口中断处理函数
 *
 * @param dev       虚拟设备指针
 * @param size      数据大小
 *
 * @return  0
 */
int cmux_vcom_rx_indicate(void *dev, size_t size)
{
    uint8_t port;
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)dev;

    port = (int)vcom->link_port;    //port is channel.

    switch (port) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 10: {
            xSemaphoreGive(cmux_channel_rx_sem[0]);
        } break;
        case 5: {   //socket(ppp)
            xSemaphoreGive(cmux_channel_rx_sem[1]);
        } break;
        case 9: {   //voice
            xSemaphoreGive(cmux_channel_rx_sem[2]);
        } break;
        default: {
            //none.
        } break;
    }

    return 0;
}

/**
 * initialize virtual channel, and open it
 *
 * @param dev       the point of virtual device
 * @param oflag     the open flag
 *
 * @return  the result
 */
static int cmux_vcom_open(void *dev, uint16_t oflag)
{
    int result = 0;
    struct cmux *object = _g_cmux;
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)dev;

    /* establish virtual connect channel */
    cmux_send_data(object->dev, (int)vcom->link_port, CMUX_FRAME_SABM | CMUX_CONTROL_PF, NULL, 0);

    return result;
}

/**
 * close virtual channel
 *
 * @param dev       the point of virtual device
 *
 * @return  the result
 */
static int cmux_vcom_close(void *dev)
{
    int result = 0;
    struct cmux *object = _g_cmux;
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)dev;

    cmux_send_data(object->dev, (int)vcom->link_port, CMUX_FRAME_DISC | CMUX_CONTROL_PF, NULL, 0);

    return result;
}

/**
 * write data into virtual channel
 *
 * @param dev       the point of virtual device
 * @param buffer    the data you want to send
 * @param size      the length of buffer
 *
 * @return  the result
 */
static size_t cmux_vcom_write(void *dev, const void *buffer, size_t size)
{
    struct cmux *cmux = _g_cmux;
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)dev;
    size_t len;

    /* use virtual serial, we can write data into actual serial directly. */
    len = cmux_send_data(cmux->dev, (int)vcom->link_port, CMUX_FRAME_UIH, buffer, size);
    return len;
}

/**
 * read data from virtual channel
 *
 * @param dev       the point of virtual device
 * @param buffer    the buffer you want to store
 * @param size      the length of buffer
 *
 * @return  the result
 */
static size_t cmux_vcom_read(void *dev, void *buffer, size_t size)
{
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)dev;
    struct cmux *cmux = _g_cmux;
    bool using_status = 0;

    using_status = vcom->frame_using_status;

    /* The previous frame has been transmitted finish. */
    if (!using_status)
    {
        /* support fifo, we using the first frame */
        vcom->frame = cmux_frame_pop(cmux, (int)vcom->link_port);
        vcom->length = 0;
        vcom->data = NULL;

        /* can't find frame */
        if (vcom->frame == NULL)
        {
            return 0;
        }

        if (size >= vcom->frame->data_length)
        {
            int data_len = vcom->frame->data_length;
            memcpy(buffer, vcom->frame->data, data_len);
            cmux_frame_destroy(vcom->frame);

            return data_len;
        }
        else
        {
            vcom->data = vcom->frame->data;
            vcom->frame_using_status = true;
            memcpy(buffer, vcom->data, size);
            vcom->data = vcom->data + size;
            vcom->length = vcom->length + size;

            return size;
        }
    }
    else
    {
        /* transmit the rest of frame */
        if (vcom->length + size >= vcom->frame->data_length)
        {
            size_t read_len;
            memcpy(buffer, vcom->data, vcom->frame->data_length - vcom->length);
            vcom->frame_using_status = false;

            if (vcom->frame->data_length - vcom->length >= 0) {
                read_len = vcom->frame->data_length - vcom->length;
            }
            cmux_frame_destroy(vcom->frame);
            return read_len;
        }
        else
        {
            memcpy(buffer, vcom->data, size);
            vcom->data = vcom->data + size;
            vcom->length = vcom->length + size;

            return size;
        }
    }
}

/**
 * attach cmux into cmux object
 *
 * @param object        the point of cmux object
 * @param link_port     the channel of virtual serial
 * @param alias_name    the name of virtual name
 * @param flag          the type of virtual serial
 * @param user_data     private data
 *
 * @return  0          execute successful
 *
 */
int cmux_attach(struct cmux *object, int link_port, const char *alias_name, uint16_t flags, void *user_data)
{
    if(link_port >= object->vcom_num)
    {
        return -1;
    }

    cmux_vcom_device_t *vcom = &object->vcoms[link_port];
    vcom->name = alias_name;
    vcom->link_port = (uint8_t)link_port;
    vcom->open = cmux_vcom_open;
    vcom->close = cmux_vcom_close;
    vcom->read = cmux_vcom_read;
    vcom->write = cmux_vcom_write;
    vcom->rx_indicate = cmux_vcom_rx_indicate;
    vcom->user_data = user_data;

    vcoms_cmux_frame_init(object, link_port);

    // 注册虚拟设备到设备列表
    freertos_device_register(alias_name, vcom, cmux_vcom_open, cmux_vcom_close, cmux_vcom_read, cmux_vcom_write, cmux_vcom_rx_indicate);

    return 0;
}

/**
 * detach cmux from object
 *
 * @param object            the point of cmux object
 * @param alias_name        the name of virtual name
 *
 * @return  0          execute successful
 *         -1        error
 */
int cmux_detach(struct cmux *object, const char *alias_name)
{
    cmux_vcom_device_t *vcom = (cmux_vcom_device_t *)freertos_device_find(alias_name);
    if (vcom == NULL)
    {
        return -1;
    }

    cmux_vcom_close(vcom);
    return 0;
}

/**
 * 串口接收中断回调函数 - 直接在串口中断中调用
 *
 * @param cmux    CMUX对象
 * @param data    接收到的数据
 * @param size    数据大小
 */
void cmux_uart_rx_callback(struct cmux *cmux, const uint8_t *data, size_t size)
{
    if (cmux == NULL || data == NULL || size == 0) {
        return;
    }

    // 直接将数据写入CMUX缓冲区
//    extern void set_scmdata_data(uint8_t data);
//    set_scmdata_data(data);
    cmux_buffer_write(cmux->buffer, (uint8_t*)data, size);

    // 发送事件通知接收线程处理数据（使用中断安全版本）
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xEventGroupSetBitsFromISR(cmux->event, CMUX_EVENT_RX_NOTIFY, &xHigherPriorityTaskWoken);
}

/**
 * 串口发送完成中断回调函数
 *
 * @param cmux    CMUX对象
 */
void cmux_uart_tx_callback(struct cmux *cmux)
{
    // 发送完成回调，可用于流控等
    if (cmux != NULL && cmux->dev != NULL && cmux->dev->rx_indicate != NULL) {
        cmux->dev->rx_indicate(cmux->dev->dev, 0); // size为0表示发送完成
    }
}

//根据自定义帧组mux帧,且发送蓝牙：（mux帧按长度大于127分为两种情况，我们按照现在的方案长度不大于127）
extern uint8_t SCM_UART_SEND(const char *buf, int len);
extern void spp_protocol_send(uint8_t *data, uint8_t len);
extern void lwip_write_tcp(int tcp_handle,const void *data, int size);
bool muxorcar_select = 1;   //选择PCM走车机还是APP
void MyDLCUihFrameCreate(unsigned char *pBuffer, unsigned short usBufferLen, uint8_t dlc, uint8_t uart_id)
{
	/* 默认自定义端口10，CMUX_FRAME_UIH类型帧 */
	uint8_t port = dlc;
	uint8_t type = CMUX_FRAME_UIH;
	short length = usBufferLen;

    /* flag, EA=1 C port, frame type, data_length 1-2 */
    uint8_t prefix[5] = {CMUX_HEAD_FLAG, CMUX_ADDRESS_EA | CMUX_ADDRESS_CR, 0, 0, 0};
    uint8_t postfix[2] = {0xFF, CMUX_HEAD_FLAG};
    int c, prefix_length = 4;

    /* EA=1, Command, let's add address */
    prefix[1] = prefix[1] | ((CMUX_DHCL_MASK & port) << 2);
    /* cmux control field */
    prefix[2] = type;

    if (length > CMUX_DATA_MASK)
    {
        prefix_length = 5;
        prefix[3] = ((CMUX_DATA_MASK & length) << 1);
        prefix[4] = (CMUX_HIGH_DATA_MASK & length) >> 7;
    }
    else
    {
        prefix[3] = 1 | (length << 1);
    }
    /* CRC checksum */
    postfix[0] = cmux_frame_check(prefix + 1, prefix_length - 1);

    short usFrameLen = length + prefix_length + 2;
    unsigned char  *pDataFrame = NULL;
    pDataFrame =(unsigned char *)pvPortMalloc((unsigned long)usFrameLen);
    if(pDataFrame == NULL)
    {
    	return;
    }
    memcpy(pDataFrame, prefix, prefix_length);
    memcpy(&pDataFrame[prefix_length], pBuffer, length);
    memcpy(&pDataFrame[usFrameLen - 2], postfix, 2);

	/* 发送 */
//	Debug_Printf(PRINT_LEVEL_DEBUG, "send a Frame whose length is %d to uart\r\n", usFrameLen);
//	 btsendcut += usFrameLen; //debug
	switch(uart_id)
	{
	    case 0:   //SCM_UART
	    	SCM_UART_SEND(pDataFrame, usFrameLen);
	    	break;
	    case 1:  //BLUETOOTH_UART
#if 0
	    	BT_UART_SEND(pDataFrame, usFrameLen);
#else
	    	if(usFrameLen<160)
	    	{
	    		spp_protocol_send(pDataFrame, usFrameLen);
	    		Debug_Printf(PRINT_LEVEL_DEBUG, "len<160!\r\n");
	    	}
	    	else
	    	{
	    		uint8_t Len = usFrameLen / 160;
				for(int i = 0; i < Len; i++)
				{
					spp_protocol_send(&pDataFrame[160 * i], 160);//直接发给蓝牙
					Debug_Printf(PRINT_LEVEL_DEBUG, "bt send[%d/%d]\r\n",Len,usFrameLen);
				}
				if(usFrameLen % 160 > 0)
				{
					Debug_Printf(PRINT_LEVEL_DEBUG, "bt send[%d/%d]\r\n",Len,usFrameLen);
					spp_protocol_send(&pDataFrame[160 * Len], usFrameLen - 160 * Len);
				}
	    	}
	    	break;
#endif
	    default:
	    	break;
	}
	vPortFree((char*)pDataFrame);
    return;
}

/*******************************************
*函数功能；将给出的信息按照格式要求做成Frame帧并完成发送
*函数参数：pBuffer-待发送信息
*          usBufferLen-待发送信息长度
*******************************************/
void UihFrameCreate(char *pBuffer, unsigned short usBufferLen)
{
	cmux_vcom_device_t *dev_at = cmux_vcom_find("cmux_at");
	dev_at->write(dev_at, pBuffer, usBufferLen);

    return;
}

// 1. 定义UART设备操作函数
int uart_open(void* dev) {
    return 0;
}

int uart_close(void* dev) {
    return 0;
}

size_t uart_read(void* dev, void* buf, int len) {
	return 0;
}

extern uint8_t SCM_UART_SEND(const char *buf, int len);
size_t uart_write(void* dev, const void* buf, int len) {
	//	const unsigned char* byte_buf = (const unsigned char*)buf;
	SCM_UART_SEND(buf, len);

	return len;
}

void uart_rx_indicate(void* dev, void (*cb)(void*)) {

}

static struct cmux gsm;
void cmux_module_init(void)
{
	uint8_t uart_test = 0;  //假的
    // 1. 首先注册物理串口设备
    freertos_device_register("scm_uart",
                           (void*)&uart_test,  // UART句柄
                           uart_open,
                           uart_close,
                           uart_read,
                           uart_write,
                           uart_rx_indicate);

    // 2. 创建CMUX对象
//    static struct cmux gsm;

    // 3. 初始化CMUX，指定虚拟通道数量
    if (cmux_init(&gsm, "scm_uart", 11, NULL) == 0)
    {
    	Debug_Printf(PRINT_LEVEL_LOG,"cmux init ok\r\n");

        // 4. 附加虚拟通道
        cmux_attach(&gsm, 1, "cmux_at", 0, NULL);    // AT命令通道
        cmux_attach(&gsm, 2, "cmux_tel", 0, NULL);   // 电话通道
        cmux_attach(&gsm, 3, "cmux_msg", 0, NULL);   // 短信通道
//        cmux_attach(&gsm, 4, "cmux_data", 0, NULL);  // 数据AT通道
//        cmux_attach(&gsm, 5, "cmux_ppp", 0, NULL);   // PPP数据通道
        cmux_attach(&gsm, 9, "cmux_voice", 0, NULL); // 音频通道

        // 5. 启动CMUX
        cmux_start(&gsm);
    }
}
