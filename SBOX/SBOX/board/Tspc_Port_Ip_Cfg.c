/*==================================================================================================
*   Project              : RTD AUTOSAR 4.7 
*   Platform             : CORTEXM
*   Peripheral           : SIUL2
*   Dependencies         : none
*
*   Autosar Version      : 4.7.0
*   Autosar Revision     : ASR_REL_4_7_REV_0000
*   Autosar Conf.Variant :
*   SW Version           : 4.0.0
*   Build Version        : S32K3_S32M27x_AUTOSAR_R21-11_RTD_4_0_0_HF02_D2407_ASR_REL_4_7_REV_0000_20240725
*
*   Copyright 2020 - 2024 NXP
*
*   NXP Confidential. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
==================================================================================================*/

/**
*   @file      Tspc_Port_Ip_Cfg.h
*
*   @addtogroup Port_CFG
*   @{
*/

#ifdef __cplusplus
extern "C"{
#endif


/*==================================================================================================
                                         INCLUDE FILES
 1) system and project includes
 2) needed interfaces from external units
 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Tspc_Port_Ip_Cfg.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define TSPC_PORT_IP_VENDOR_ID_CFG_C                       43
#define TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_C        4
#define TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_C        7
#define TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_C     0
#define TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_C                4
#define TSPC_PORT_IP_SW_MINOR_VERSION_CFG_C                0
#define TSPC_PORT_IP_SW_PATCH_VERSION_CFG_C                0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same vendor */
#if (TSPC_PORT_IP_VENDOR_ID_CFG_C != TSPC_PORT_IP_VENDOR_ID_CFG_H)
    #error "Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h have different vendor ids"
#endif
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same Autosar version */
#if ((TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_C    != TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_C    != TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_C != TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_H) \
    )
    #error "AutoSar Version Numbers of Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are different"
#endif
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same Software version */
#if ((TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_C != TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_SW_MINOR_VERSION_CFG_C != TSPC_PORT_IP_SW_MINOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_SW_PATCH_VERSION_CFG_C != TSPC_PORT_IP_SW_PATCH_VERSION_CFG_H)    \
    )
    #error "Software Version Numbers of Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are different"
#endif

/*==================================================================================================
                             LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
                                             LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
                                            LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
                                           LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL VARIABLES
==================================================================================================*/

/* clang-format off */

/*
 * TEXT BELOW IS USED AS SETTING FOR TOOLS *************************************
PortContainer_0_BOARD_InitPeripherals:
- options: {callFromInitBoot: 'true', coreID: M7_0}
- pin_list:
  - {pin_num: '3', peripheral: SIUL2, signal: 'gpio, 20', pin_signal: PTA20, direction: OUTPUT}
  - {pin_num: '6', peripheral: SIUL2, signal: 'gpio, 21', pin_signal: PTA21, direction: OUTPUT, InitValue: state_1}
  - {pin_num: '8', peripheral: SIUL2, signal: 'gpio, 96', pin_signal: PTD0, direction: OUTPUT, InitValue: state_1}
  - {pin_num: '10', peripheral: SIUL2, signal: 'gpio, 138', pin_signal: PTE10, direction: OUTPUT, InitValue: state_1}
  - {pin_num: '26', peripheral: CAN4, signal: can4_rx, pin_signal: PTE14}
  - {pin_num: '27', peripheral: CAN4, signal: can4_tx, pin_signal: PTE3}
  - {pin_num: '31', peripheral: SIUL2, signal: 'gpio, 113', pin_signal: PTD17, direction: OUTPUT}
  - {pin_num: '33', peripheral: WKPU, signal: 'wkpu, 37', pin_signal: PTA30}
  - {pin_num: '43', peripheral: WKPU, signal: 'wkpu, 38', pin_signal: PTB19}
  - {pin_num: '44', peripheral: SIUL2, signal: 'gpio, 52', pin_signal: PTB20, direction: OUTPUT}
  - {pin_num: '45', peripheral: WKPU, signal: 'wkpu, 39', pin_signal: PTB21}
  - {pin_num: '46', peripheral: SIUL2, signal: 'gpio, 136', pin_signal: PTE8, direction: OUTPUT}
  - {pin_num: '48', peripheral: SIUL2, signal: 'gpio, 36', pin_signal: PTB4, direction: OUTPUT}
  - {pin_num: '56', peripheral: SIUL2, signal: 'gpio, 106', pin_signal: PTD10, direction: OUTPUT}
  - {pin_num: '75', peripheral: LPUART5, signal: lpuart5_tx, pin_signal: PTB27, direction: OUTPUT}
  - {pin_num: '76', peripheral: LPUART5, signal: lpuart5_rx, pin_signal: PTB28}
  - {pin_num: '87', peripheral: WKPU, signal: 'wkpu, 44', pin_signal: PTC23}
  - {pin_num: '88', peripheral: WKPU, signal: 'wkpu, 46', pin_signal: PTC24}
  - {pin_num: '89', peripheral: SIUL2, signal: 'gpio, 89', pin_signal: PTC25, direction: OUTPUT}
  - {pin_num: '93', peripheral: SIUL2, signal: 'gpio, 91', pin_signal: PTC27, direction: OUTPUT, InitValue: state_1}
  - {pin_num: '109', peripheral: SIUL2, signal: 'gpio, 17', pin_signal: PTA17, direction: OUTPUT, InitValue: state_1}
  - {pin_num: '110', peripheral: SIUL2, signal: 'gpio, 49', pin_signal: PTB17, direction: OUTPUT}
  - {pin_num: '111', peripheral: LPSPI1, signal: lpspi1_pcs2, pin_signal: PTD20, direction: OUTPUT}
  - {pin_num: '112', peripheral: LPSPI1, signal: lpspi1_sout, pin_signal: PTB16, direction: OUTPUT}
  - {pin_num: '113', peripheral: LPSPI1, signal: lpspi1_sin, pin_signal: PTB15, direction: INPUT}
  - {pin_num: '114', peripheral: LPSPI1, signal: lpspi1_sck, pin_signal: PTB14, direction: OUTPUT}
  - {pin_num: '120', peripheral: LPUART3, signal: lpuart3_rx, pin_signal: PTD3}
  - {pin_num: '121', peripheral: LPUART3, signal: lpuart3_tx, pin_signal: PTD2, direction: OUTPUT}
  - {pin_num: '126', peripheral: WKPU, signal: 'wkpu, 16', pin_signal: PTB11}
  - {pin_num: '130', peripheral: SIUL2, signal: 'gpio, 41', pin_signal: PTB9, direction: OUTPUT}
  - {pin_num: '131', peripheral: SIUL2, signal: 'gpio, 122', pin_signal: PTD26, direction: OUTPUT}
  - {pin_num: '132', peripheral: SIUL2, signal: 'gpio, 123', pin_signal: PTD27, direction: INPUT}
  - {pin_num: '152', peripheral: SIUL2, signal: 'gpio, 14', pin_signal: PTA14, direction: OUTPUT}
  - {pin_num: '156', peripheral: SIUL2, signal: 'gpio, 151', pin_signal: PTE23, direction: OUTPUT}
  - {pin_num: '159', peripheral: ADC1, signal: adc1_p0, pin_signal: PTA12}
  - {pin_num: '160', peripheral: ADC1, signal: adc1_s10, pin_signal: PTA11, identifier: ''}
  - {pin_num: '162', peripheral: ADC1, signal: adc1_p3, pin_signal: PTE1}
  - {pin_num: '163', peripheral: ADC1, signal: adc1_p2, pin_signal: PTE0}
  - {pin_num: '164', peripheral: SIUL2, signal: 'gpio, 154', pin_signal: PTE26, direction: OUTPUT}
  - {pin_num: '171', peripheral: SIUL2, signal: 'gpio, 9', pin_signal: PTA9, direction: OUTPUT}
  - {pin_num: '172', peripheral: SIUL2, signal: 'gpio, 8', pin_signal: PTA8, direction: OUTPUT}
  - {pin_num: '94', peripheral: LPUART0, signal: lpuart0_tx, pin_signal: PTB1, direction: OUTPUT}
  - {pin_num: '95', peripheral: LPUART0, signal: lpuart0_rx, pin_signal: PTB0}
  - {pin_num: '52', peripheral: LPUART2, signal: lpuart2_rx, pin_signal: PTD6}
  - {pin_num: '98', peripheral: LPUART0, signal: lpuart0_cts, pin_signal: PTC8}
  - {pin_num: '97', peripheral: LPUART0, signal: lpuart0_rts, pin_signal: PTC9}
  - {pin_num: '40', peripheral: LPI2C0, signal: lpi2c0_scl, pin_signal: PTD14, direction: INPUT/OUTPUT}
  - {pin_num: '41', peripheral: LPI2C0, signal: lpi2c0_sda, pin_signal: PTD13, direction: INPUT/OUTPUT}
  - {pin_num: '79', peripheral: WKPU, signal: 'wkpu, 8', pin_signal: PTB2}
  - {pin_num: '5', peripheral: LPUART1, signal: lpuart1_cts, pin_signal: PTE15}
  - {pin_num: '4', peripheral: LPUART1, signal: lpuart1_rts, pin_signal: PTE16}
  - {pin_num: '2', peripheral: LPUART1, signal: lpuart1_rx, pin_signal: PTA19}
  - {pin_num: '1', peripheral: LPUART1, signal: lpuart1_tx, pin_signal: PTA18, direction: OUTPUT}
  - {pin_num: '54', peripheral: SIUL2, signal: 'gpio, 108', pin_signal: PTD12, direction: INPUT}
  - {pin_num: '141', peripheral: ADC1, signal: adc1_s18, pin_signal: PTC6}
  - {pin_num: '14', peripheral: eMIOS_1, signal: emios_1_ch_7_h_i, pin_signal: PTA24}
  - {pin_num: '9', peripheral: SIUL2, signal: 'gpio, 139', pin_signal: PTE11, direction: OUTPUT}
  - {pin_num: '13', peripheral: SIUL2, signal: 'gpio, 132', pin_signal: PTE4, direction: OUTPUT}
  - {pin_num: '35', peripheral: SIUL2, signal: 'gpio, 111', pin_signal: PTD15, direction: OUTPUT}
  - {pin_num: '42', peripheral: SIUL2, signal: 'gpio, 50', pin_signal: PTB18, direction: OUTPUT}
  - {pin_num: '53', peripheral: SIUL2, signal: 'gpio, 101', pin_signal: PTD5, direction: OUTPUT}
  - {pin_num: '129', peripheral: SIUL2, signal: 'gpio, 42', pin_signal: PTB10, direction: OUTPUT}
  - {pin_num: '136', peripheral: SIUL2, signal: 'gpio, 125', pin_signal: PTD29, direction: OUTPUT}
  - {pin_num: '140', peripheral: ADC1, signal: adc1_s16, pin_signal: PTC7, identifier: ''}
  - {pin_num: '146', peripheral: ADC1, signal: adc1_p6, pin_signal: PTE6}
  - {pin_num: '155', peripheral: ADC1, signal: adc1_p1, pin_signal: PTA13}
  - {pin_num: '157', peripheral: SIUL2, signal: 'gpio, 152', pin_signal: PTE24, direction: OUTPUT}
  - {pin_num: '7', peripheral: SIUL2, signal: 'gpio, 97', pin_signal: PTD1, direction: INPUT}
 * BE CAREFUL MODIFYING THIS COMMENT - IT IS YAML SETTINGS FOR TOOLS ***********
 */
/* clang-format on */

/* No registers that support TSPC were configured*/

/*==================================================================================================
                                      LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
                                           LOCAL FUNCTIONS
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL FUNCTIONS
==================================================================================================*/


#ifdef __cplusplus
}
#endif

/** @} */
