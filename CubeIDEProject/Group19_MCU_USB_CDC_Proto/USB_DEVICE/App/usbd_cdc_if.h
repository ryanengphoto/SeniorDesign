/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : usbd_cdc_if.h
  * @brief          : Header for usbd_cdc_if.c file.
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __USBD_CDC_IF_H__
#define __USBD_CDC_IF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_cdc.h"

#define APP_RX_DATA_SIZE  1024
#define APP_TX_DATA_SIZE  1024

extern USBD_CDC_ItfTypeDef USBD_Interface_fops_FS;

uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);

/** 1 while host has the virtual COM open (DTR). */
uint8_t CDC_IsPortOpen(void);

/** Clear a stuck IN transfer after host disconnect / unread backlog. */
void CDC_FlushTxState(void);

#ifdef __cplusplus
}
#endif

#endif /* __USBD_CDC_IF_H__ */
