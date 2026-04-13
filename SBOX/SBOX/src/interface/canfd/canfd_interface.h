#ifndef CANFD_INTERFACE_H_
#define CANFD_INTERFACE_H_

#include "../midware/can/can.h"
#include "sbox_driver.h"

#define RX_MB_IDX		5u
#define TX_MB_IDX		0u
//#define RX_MSG_ID		0x555
#define RX_MSG_ID1		0x688
#define RX_MSG_ID2		0x7DF
#define RX_MSG_ID3		0x21
#define RX_MSG_ID4		0x500
#define RX_MSG_ID5		0x482
#define TX_MSG_ID		0x55A

extern void can_init_interface(void);
extern void can_deinit_interface(void);
extern void flexcan_send_interface(CAN_dbc_data_t can_frame);
extern void can_set_mode_interface(bool mode);
extern void can_deinit_interface();
#endif /* CANFD_INTERFACE_H_ */
