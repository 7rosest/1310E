/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author         Notes
 * 2020-04-15    xiangxistu      the first version
 */

#ifndef __CMUX_H__
#define __CMUX_H__

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "event_groups.h"

#ifdef __cplusplus
extern "C" {
#endif

//#define CMUX_DEBUG

/* CMUX using long frame mode by default */
#define CMUX_RECV_READ_MAX 1024 + 512

#ifndef CMUX_BUFFER_SIZE
#define CMUX_BUFFER_SIZE   (CMUX_RECV_READ_MAX * 2)
#endif

#define CMUX_SW_VERSION           "1.1.0"
#define CMUX_SW_VERSION_NUM       0x10100

#define MAX_DEVICES 10

/* 设备管理结构 */
typedef struct {
    const char* name;
    void* dev;  // 硬件设备实例（如UART_HandleTypeDef*）
    // 设备操作函数
    int (*open)(void* dev, uint16_t flags);
    int (*close)(void* dev);
    size_t (*read)(void* dev, void* buf, size_t len);
    size_t (*write)(void* dev, const void* buf, size_t len);
    void (*rx_indicate)(void* dev, size_t size);
} freertos_device_t;

/* 虚拟串口设备结构 */
typedef struct {
    const char* name;
    uint8_t link_port;
    int (*open)(void* dev, uint16_t flags);
    int (*close)(void* dev);
    size_t (*read)(void* dev, void* buf, size_t len);
    size_t (*write)(void* dev, const void* buf, size_t len);
    void (*rx_indicate)(void* dev, size_t size);
    struct frame *flist;
    uint16_t frame_index;
    struct cmux_frame *frame;
    uint8_t *data;
    uint16_t length;
    bool frame_using_status;
    void* user_data;
} cmux_vcom_device_t;

struct cmux_buffer
{
    uint8_t data[CMUX_BUFFER_SIZE];                    /* cmux data buffer */
    uint8_t *read_point;
    uint8_t *write_point;
    uint8_t *end_point;
    int flag_found;                                       /* the flag whether you find cmux frame */
};

struct cmux_frame
{
    uint8_t channel;                                   /* the frame channel */
    uint8_t control;                                   /* the type of frame */
    int data_length;                                      /* frame length */
    uint8_t *data;                                     /* the point for cmux data */
};

struct frame
{
    struct cmux_frame *frame;                             /* the point for cmux frame */
    struct frame *next;                                   /* 链表结构 */
};

struct cmux
{
    freertos_device_t *dev;                                /* device object */
    const struct cmux_ops *ops;                           /* cmux device ops interface */
    struct cmux_buffer *buffer;                           /* cmux buffer */
    struct cmux_frame *frame;                             /* cmux frame point */
    TaskHandle_t recv_tid;                                 /* receive thread point */
    uint8_t vcom_num;                                  /* the cmux port number */
    cmux_vcom_device_t *vcoms;                             /* array */

    EventGroupHandle_t event;                               /* internal communication */

    struct cmux *next;                                      /* cmux list */

    void *user_data;                                      /* reserve */
};

struct cmux_ops
{
    int  (*start)     (struct cmux *obj);
    int  (*stop)      (struct cmux *obj);
    int  (*control)   (struct cmux *obj, int cmd, void *arg);
};

/* 设备管理函数 */
int freertos_device_register(const char* name, void* dev,
                           int (*open)(void*, uint16_t),
                           int (*close)(void*),
                           size_t (*read)(void*, void*, size_t),
                           size_t (*write)(void*, const void*, size_t),
                           void (*rx_indicate)(void*, size_t));
freertos_device_t* freertos_device_find(const char* name);

/* 串口中断回调接口 - 直接供串口中断调用 */
void cmux_uart_rx_callback(struct cmux *cmux, const uint8_t *data, size_t size);
void cmux_uart_tx_callback(struct cmux *cmux);

/* those function is opening for external file */
int cmux_init(struct cmux *object, const char *dev_name, uint8_t vcom_num, void *user_data);
int cmux_start(struct cmux *object);
int cmux_stop(struct cmux *object);
int cmux_attach(struct cmux *object, int port, const char *alias_name, uint16_t flags, void *user_data);
int cmux_detach(struct cmux *object, const char *alias_name);
void cmux_at_cmd_cfg(uint8_t mode, uint8_t subset, uint32_t port_speed, uint32_t N1, uint32_t T1, uint32_t N2,
        uint32_t T2, uint32_t T3, uint32_t k);

/* cmux_utils */
uint8_t cmux_frame_check(const uint8_t *input, int length);
struct cmux *cmux_object_find(const char *name);
cmux_vcom_device_t *cmux_vcom_find(const char *name);
void cmux_module_init(void);

/*
 * @brief 创建Uih帧
 * @param pBuffer 输入数据缓冲区
 * @param usBufferLen 输入数据长度
 * @param dlc 数据长度
 * @param uart_id 串口ID
 * 
 * @note 使用方式与原mux相同,仅限通道10,用于SBOX与APP交互
*/
void MyDLCUihFrameCreate(unsigned char *pBuffer, unsigned short usBufferLen, uint8_t dlc, uint8_t uart_id);

/*
 * @brief 创建Uih帧
 * @param pBuffer 输入数据缓冲区
 * @param usBufferLen 输入数据长度
 * 
 * @note 使用方式与原mux相同，默认通道1
*/
void UihFrameCreate(char *pBuffer, unsigned short usBufferLen);

typedef enum {
    READY_FOR_NET,
    STATE_B,
    STATE_C
} APP_STATUE;

#ifdef  __cplusplus
    }
#endif

#endif  /* __CMUX_H__ */
