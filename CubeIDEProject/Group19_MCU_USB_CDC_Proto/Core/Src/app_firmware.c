/**
 * @file app_firmware.c
 * @brief SPI + JSON management plane for USB CDC prototype (no USART).
 *
 * Same behavior as Group19_MCU_Demo, but host I/O goes through host_link
 * (USB CDC-ACM) instead of USART1/CP2102.
 *
 * Optional: -DAPP_MOCK_NO_SPI=1 skips SPI and emits idle telemetry (CDC smoke).
 */
#include "app_firmware.h"
#include "host_link.h"
#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern SPI_HandleTypeDef hspi2;

typedef struct
{
  uint8_t portStatus;
  uint8_t threatID;
  uint8_t deviceClass;
  uint8_t interfaceClass;
  uint16_t vendorID;
  uint16_t productID;
} PortStatus;

typedef struct
{
  uint8_t control;
  uint8_t status;
  uint8_t vidHigh;
  uint8_t vidLow;
  uint8_t pidHigh;
  uint8_t pidLow;
  uint8_t deviceClass;
  uint8_t interfaceClass;
} FpgaPortBlock;

#define NUM_PORTS 4
#define FPGA_SPI_POLL_MS 200
#define FPGA_SPI_XFER_TIMEOUT_MS 5U
#define THREAT_MANUAL_HOST_KILL 7

#define FPGA_ADDR_SYS_STATUS 0x00
#define FPGA_PORT_REG_BASE(port) (0x10u + ((port) * 0x10u))

#define FPGA_CTRL_MANUAL_KILL (1u << 7)
#define FPGA_CTRL_CLEAR_FAULT (1u << 6)
#define FPGA_CTRL_APPROVE_HID (1u << 5)
#define FPGA_CTRL_POLICY_MASK 0x07u
#define FPGA_POLICY_HID_CONFIRM 0x1u

#define FPGA_STATUS_KILL_BIT 7
#define FPGA_STATUS_ATTACHED_BIT 6
#define FPGA_STATUS_HID_PENDING_BIT 4
#define FPGA_STATUS_THREAT_MASK 0x0Fu

static PortStatus ports[NUM_PORTS];
static uint8_t hid_mcu_approved[NUM_PORTS];
static uint8_t spi_bus_ok = 1;
static uint32_t led_until_ms = 0;
static uint32_t last_spi_poll = 0;

static void StatusLed_On(void)
{
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
}

static void StatusLed_Off(void)
{
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
}

static void StatusLed_Pulse(uint32_t ms)
{
  StatusLed_On();
  led_until_ms = HAL_GetTick() + ms;
}

static void StatusLed_Service(void)
{
  if ((led_until_ms != 0U) && ((int32_t)(HAL_GetTick() - led_until_ms) >= 0))
  {
    StatusLed_Off();
    led_until_ms = 0U;
  }
}

#if !defined(APP_MOCK_NO_SPI) || (APP_MOCK_NO_SPI == 0)

static void FPGA_SpiCsSettle(void)
{
  for (volatile uint32_t i = 0; i < 50U; i++)
  {
  }
}

static HAL_StatusTypeDef FPGA_SpiRecoverIfNeeded(HAL_StatusTypeDef st)
{
  if (st == HAL_OK)
  {
    return st;
  }
  spi_bus_ok = 0;
  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);
  CLEAR_BIT(hspi2.Instance->CR1, SPI_CR1_SPE);
  if (__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_RXNE) != RESET)
  {
    volatile uint32_t drain = hspi2.Instance->DR;
    (void)drain;
  }
  __HAL_SPI_CLEAR_OVRFLAG(&hspi2);
  SET_BIT(hspi2.Instance->CR1, SPI_CR1_SPE);
  hspi2.State = HAL_SPI_STATE_READY;
  hspi2.ErrorCode = HAL_SPI_ERROR_NONE;
  return st;
}

static void FPGA_WriteRegister(uint8_t address, uint8_t data)
{
  uint8_t txData[2];

  if (!spi_bus_ok)
  {
    return;
  }

  txData[0] = (uint8_t)(0x80u | (address & 0x7Fu));
  txData[1] = data;

  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_RESET);
  FPGA_SpiCsSettle();
  (void)FPGA_SpiRecoverIfNeeded(
      HAL_SPI_Transmit(&hspi2, txData, 2, FPGA_SPI_XFER_TIMEOUT_MS));
  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);
  FPGA_SpiCsSettle();
}

static uint8_t FPGA_ReadRegister(uint8_t address)
{
  uint8_t txData[2];
  uint8_t rxData[2] = {0};

  if (!spi_bus_ok)
  {
    return 0;
  }

  txData[0] = (uint8_t)(address & 0x7Fu);
  txData[1] = 0x00;

  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_RESET);
  FPGA_SpiCsSettle();
  (void)FPGA_SpiRecoverIfNeeded(HAL_SPI_TransmitReceive(
      &hspi2, txData, rxData, 2, FPGA_SPI_XFER_TIMEOUT_MS));
  HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);
  FPGA_SpiCsSettle();

  return rxData[1];
}

static void FPGA_ReadPort(uint8_t port, FpgaPortBlock *data)
{
  uint8_t base;

  if ((port >= NUM_PORTS) || (data == NULL) || !spi_bus_ok)
  {
    return;
  }

  base = (uint8_t)FPGA_PORT_REG_BASE(port);
  data->control = FPGA_ReadRegister((uint8_t)(base + 0x00));
  if (!spi_bus_ok)
  {
    return;
  }
  data->status = FPGA_ReadRegister((uint8_t)(base + 0x01));
  data->vidHigh = FPGA_ReadRegister((uint8_t)(base + 0x02));
  data->vidLow = FPGA_ReadRegister((uint8_t)(base + 0x03));
  data->pidHigh = FPGA_ReadRegister((uint8_t)(base + 0x04));
  data->pidLow = FPGA_ReadRegister((uint8_t)(base + 0x05));
  data->deviceClass = FPGA_ReadRegister((uint8_t)(base + 0x06));
  data->interfaceClass = FPGA_ReadRegister((uint8_t)(base + 0x07));
}

static uint16_t FPGA_GetVID(const FpgaPortBlock *data)
{
  if (data == NULL)
  {
    return 0;
  }
  return (uint16_t)(((uint16_t)data->vidHigh << 8) | data->vidLow);
}

static uint16_t FPGA_GetPID(const FpgaPortBlock *data)
{
  if (data == NULL)
  {
    return 0;
  }
  return (uint16_t)(((uint16_t)data->pidHigh << 8) | data->pidLow);
}

static uint8_t FPGA_PolicyBits(uint8_t port)
{
  if (port >= NUM_PORTS)
  {
    return 0;
  }
  return (uint8_t)(FPGA_ReadRegister((uint8_t)FPGA_PORT_REG_BASE(port)) &
                   FPGA_CTRL_POLICY_MASK);
}

static void FPGA_SetPolicy(uint8_t port, uint8_t policy)
{
  uint8_t addr;
  uint8_t cur;
  uint8_t next;

  if (port >= NUM_PORTS)
  {
    return;
  }

  addr = (uint8_t)FPGA_PORT_REG_BASE(port);
  cur = FPGA_ReadRegister(addr);
  next = (uint8_t)((cur & (uint8_t)~FPGA_CTRL_POLICY_MASK) |
                   (policy & FPGA_CTRL_POLICY_MASK));
  FPGA_WriteRegister(addr, next);
}

static void FPGA_SetManualKill(uint8_t port, uint8_t enable)
{
  uint8_t addr;
  uint8_t policy;

  if (port >= NUM_PORTS)
  {
    return;
  }

  addr = (uint8_t)FPGA_PORT_REG_BASE(port);
  policy = FPGA_PolicyBits(port);
  FPGA_WriteRegister(addr, enable ? (uint8_t)(FPGA_CTRL_MANUAL_KILL | policy)
                                  : policy);
}

static void FPGA_ClearFault(uint8_t port)
{
  uint8_t addr;
  uint8_t policy;

  if (port >= NUM_PORTS)
  {
    return;
  }

  addr = (uint8_t)FPGA_PORT_REG_BASE(port);
  policy = FPGA_PolicyBits(port);
  FPGA_WriteRegister(addr, (uint8_t)(FPGA_CTRL_CLEAR_FAULT | policy));
  FPGA_WriteRegister(addr, policy);
}

static void FPGA_ApproveHid(uint8_t port)
{
  uint8_t addr;
  uint8_t policy;

  if (port >= NUM_PORTS)
  {
    return;
  }

  addr = (uint8_t)FPGA_PORT_REG_BASE(port);
  policy = FPGA_PolicyBits(port);
  FPGA_WriteRegister(addr, (uint8_t)(FPGA_CTRL_APPROVE_HID | policy));
  FPGA_WriteRegister(addr, policy);
}

static void FPGA_RestorePort(uint8_t port)
{
  FPGA_SetManualKill(port, 0);
  FPGA_ClearFault(port);
}

/* If HID is live without MCU confirm, end the approve session and re-arm
 * pending hold. manual_kill clears FPGA hid_approved; clear_fault is required
 * afterward or isolation sticks at MANUAL_HOST_KILL (0x7). */
static void FPGA_RearmHidIfNeeded(uint8_t port, const FpgaPortBlock *data)
{
  uint8_t attached;
  uint8_t killed;
  uint8_t hid_pending;

  if ((port >= NUM_PORTS) || (data == NULL))
  {
    return;
  }

  attached = (uint8_t)((data->status >> FPGA_STATUS_ATTACHED_BIT) & 0x01u);
  killed = (uint8_t)((data->status >> FPGA_STATUS_KILL_BIT) & 0x01u);
  hid_pending =
      (uint8_t)((data->status >> FPGA_STATUS_HID_PENDING_BIT) & 0x01u);

  if (!attached)
  {
    hid_mcu_approved[port] = 0;
    return;
  }

  if (!hid_mcu_approved[port] && !hid_pending && !killed &&
      (data->interfaceClass == 0x03u))
  {
    FPGA_SetManualKill(port, 1);
    FPGA_SetManualKill(port, 0);
    FPGA_ClearFault(port);
  }
}

static void FPGA_ApplyPortToState(uint8_t port, const FpgaPortBlock *data)
{
  if ((port >= NUM_PORTS) || (data == NULL))
  {
    return;
  }

  ports[port].portStatus = data->status;
  /* Keep sticky FPGA threat after unplug until operator Restore / clear_fault. */
  ports[port].threatID = (uint8_t)(data->status & FPGA_STATUS_THREAT_MASK);
  ports[port].deviceClass = data->deviceClass;
  ports[port].interfaceClass = data->interfaceClass;
  ports[port].vendorID = FPGA_GetVID(data);
  ports[port].productID = FPGA_GetPID(data);

  if (((data->status >> FPGA_STATUS_ATTACHED_BIT) & 0x01u) == 0u)
  {
    hid_mcu_approved[port] = 0;
  }
}

static void FPGA_PollAllPorts(void)
{
  FpgaPortBlock block;

  spi_bus_ok = 1;
  (void)FPGA_ReadRegister(FPGA_ADDR_SYS_STATUS);
  for (uint8_t i = 0; i < NUM_PORTS; i++)
  {
    if (!spi_bus_ok)
    {
      break;
    }
    if (FPGA_PolicyBits(i) != FPGA_POLICY_HID_CONFIRM)
    {
      FPGA_SetPolicy(i, FPGA_POLICY_HID_CONFIRM);
    }
    FPGA_ReadPort(i, &block);
    if (spi_bus_ok)
    {
      FPGA_RearmHidIfNeeded(i, &block);
      FPGA_ReadPort(i, &block);
      if (spi_bus_ok)
      {
        FPGA_ApplyPortToState(i, &block);
      }
    }
  }
}

#else /* APP_MOCK_NO_SPI */

static void FPGA_SetPolicy(uint8_t port, uint8_t policy)
{
  (void)port;
  (void)policy;
}

static void FPGA_SetManualKill(uint8_t port, uint8_t enable)
{
  (void)port;
  (void)enable;
}

static void FPGA_ClearFault(uint8_t port)
{
  (void)port;
}

static void FPGA_ApproveHid(uint8_t port)
{
  (void)port;
}

static void FPGA_RestorePort(uint8_t port)
{
  (void)port;
}

static void FPGA_PollAllPorts(void)
{
  /* Idle disconnected telemetry only. */
}

#endif /* APP_MOCK_NO_SPI */

static const char *GetPortStateString(uint8_t port)
{
  uint8_t status;
  uint8_t attached;
  uint8_t killed;
  uint8_t hid_pending;
  uint8_t threat;

  if (port >= NUM_PORTS)
  {
    return "DISCONNECTED";
  }

  status = ports[port].portStatus;
  attached = (uint8_t)((status >> FPGA_STATUS_ATTACHED_BIT) & 0x01u);
  killed = (uint8_t)((status >> FPGA_STATUS_KILL_BIT) & 0x01u);
  hid_pending =
      (uint8_t)((status >> FPGA_STATUS_HID_PENDING_BIT) & 0x01u);
  threat = ports[port].threatID;

  if (!attached)
  {
    return "DISCONNECTED";
  }
  /* Latched fabric threats beat HID-confirm when both are asserted. */
  if (killed && (threat != 0u) && (threat != THREAT_MANUAL_HOST_KILL))
  {
    return "QUARANTINED";
  }
  if (hid_pending)
  {
    return "PENDING_HID_CONFIRM";
  }
  if (killed)
  {
    if (threat == THREAT_MANUAL_HOST_KILL)
    {
      return "MANUAL_BLOCKED";
    }
    return "QUARANTINED";
  }
  /* Do not treat VID/PID still 0x0000 as pending — that is early enum, not HID. */
  if (!hid_mcu_approved[port] && (ports[port].interfaceClass == 0x03u))
  {
    return "PENDING_HID_CONFIRM";
  }
  return "AUTHORIZED";
}

static void SendJsonTelemetry(void)
{
  static char jsonBuffer[768];
  int len;

  len = snprintf(
      jsonBuffer, sizeof(jsonBuffer),
      "{\"timestamp_ms\":%lu,\"ports\":["
      "{\"port\":0,\"state\":\"%s\",\"threat_code\":%u,\"vid\":\"0x%04X\",\"pid\":\"0x%04X\",\"dev_class\":\"0x%02X\",\"int_class\":\"0x%02X\"},"
      "{\"port\":1,\"state\":\"%s\",\"threat_code\":%u,\"vid\":\"0x%04X\",\"pid\":\"0x%04X\",\"dev_class\":\"0x%02X\",\"int_class\":\"0x%02X\"},"
      "{\"port\":2,\"state\":\"%s\",\"threat_code\":%u,\"vid\":\"0x%04X\",\"pid\":\"0x%04X\",\"dev_class\":\"0x%02X\",\"int_class\":\"0x%02X\"},"
      "{\"port\":3,\"state\":\"%s\",\"threat_code\":%u,\"vid\":\"0x%04X\",\"pid\":\"0x%04X\",\"dev_class\":\"0x%02X\",\"int_class\":\"0x%02X\"}"
      "]}\n",
      (unsigned long)HAL_GetTick(), GetPortStateString(0), ports[0].threatID,
      ports[0].vendorID, ports[0].productID, ports[0].deviceClass,
      ports[0].interfaceClass, GetPortStateString(1), ports[1].threatID,
      ports[1].vendorID, ports[1].productID, ports[1].deviceClass,
      ports[1].interfaceClass, GetPortStateString(2), ports[2].threatID,
      ports[2].vendorID, ports[2].productID, ports[2].deviceClass,
      ports[2].interfaceClass, GetPortStateString(3), ports[3].threatID,
      ports[3].vendorID, ports[3].productID, ports[3].deviceClass,
      ports[3].interfaceClass);

  if (len < 0)
  {
    return;
  }
  if ((size_t)len >= sizeof(jsonBuffer))
  {
    len = (int)sizeof(jsonBuffer) - 1;
    jsonBuffer[len] = '\0';
  }
  (void)HostLink_Write((const uint8_t *)jsonBuffer, (uint16_t)len, 200U);
}

static int JsonGetString(const char *json, const char *key, char *out,
                         size_t out_len)
{
  char pattern[48];
  const char *p;
  size_t i;

  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  p = strstr(json, pattern);
  if (p == NULL)
  {
    return 0;
  }
  p = strchr(p + strlen(pattern), ':');
  if (p == NULL)
  {
    return 0;
  }
  p++;
  while (*p == ' ' || *p == '\t')
  {
    p++;
  }
  if (*p != '"')
  {
    return 0;
  }
  p++;
  i = 0;
  while (*p && *p != '"' && (i + 1U) < out_len)
  {
    out[i++] = *p++;
  }
  out[i] = '\0';
  return i > 0U;
}

static int JsonGetInt(const char *json, const char *key, int *out)
{
  char pattern[48];
  const char *p;
  char *end = NULL;
  long v;

  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  p = strstr(json, pattern);
  if (p == NULL)
  {
    return 0;
  }
  p = strchr(p + strlen(pattern), ':');
  if (p == NULL)
  {
    return 0;
  }
  p++;
  while (*p == ' ' || *p == '\t')
  {
    p++;
  }
  v = strtol(p, &end, 10);
  if (end == p)
  {
    return 0;
  }
  *out = (int)v;
  return 1;
}

void App_ProcessJsonCommand(const char *json)
{
  char type_buf[16] = {0};
  char cmd_buf[32] = {0};
  int port_id = -1;

  if (JsonGetString(json, "type", type_buf, sizeof(type_buf)))
  {
    if (strcmp(type_buf, "command") != 0)
    {
      return;
    }
  }
  if (!JsonGetString(json, "cmd", cmd_buf, sizeof(cmd_buf)))
  {
    return;
  }
  if (!JsonGetInt(json, "port", &port_id) || port_id < 0 ||
      port_id >= NUM_PORTS)
  {
    return;
  }

  if (strcmp(cmd_buf, "isolate_port") == 0)
  {
    hid_mcu_approved[port_id] = 0;
    FPGA_SetManualKill((uint8_t)port_id, 1);
    StatusLed_Pulse(120);
  }
  else if (strcmp(cmd_buf, "restore_port") == 0)
  {
    hid_mcu_approved[port_id] = 0;
    /* Operator ack: clear sticky kill/threat (incl. after unplug). */
    FPGA_RestorePort((uint8_t)port_id);
#if !defined(APP_MOCK_NO_SPI) || (APP_MOCK_NO_SPI == 0)
    {
      FpgaPortBlock block;
      FPGA_ReadPort((uint8_t)port_id, &block);
      if (spi_bus_ok)
      {
        FPGA_ApplyPortToState((uint8_t)port_id, &block);
      }
    }
#else
    ports[port_id].threatID = 0;
    ports[port_id].portStatus = 0;
#endif
    StatusLed_Pulse(120);
  }
  else if (strcmp(cmd_buf, "clear_fault") == 0)
  {
    FPGA_ClearFault((uint8_t)port_id);
#if !defined(APP_MOCK_NO_SPI) || (APP_MOCK_NO_SPI == 0)
    {
      FpgaPortBlock block;
      FPGA_ReadPort((uint8_t)port_id, &block);
      if (spi_bus_ok)
      {
        FPGA_ApplyPortToState((uint8_t)port_id, &block);
      }
    }
#else
    ports[port_id].threatID = 0;
#endif
    StatusLed_Pulse(120);
  }
  else if (strcmp(cmd_buf, "confirm_hid") == 0)
  {
    hid_mcu_approved[port_id] = 1;
    FPGA_ApproveHid((uint8_t)port_id);
    StatusLed_Pulse(120);
  }
}

void App_Init(void)
{
  uint8_t i;
  uint32_t t0;
  static const char boot[] = "{\"mcu\":\"usb_cdc_proto1\"}\n";

  memset(ports, 0, sizeof(ports));
  memset(hid_mcu_approved, 0, sizeof(hid_mcu_approved));
  StatusLed_Off();
  HostLink_Init();

  for (i = 0; i < NUM_PORTS; i++)
  {
    FPGA_SetPolicy(i, FPGA_POLICY_HID_CONFIRM);
  }
  FPGA_PollAllPorts();

  /* CDC host may not have opened the COM yet — retry briefly. */
  t0 = HAL_GetTick();
  while ((HAL_GetTick() - t0) < 1500U)
  {
    if (HostLink_Write((const uint8_t *)boot, (uint16_t)(sizeof(boot) - 1U),
                       50U))
    {
      break;
    }
    HAL_Delay(20);
  }

  StatusLed_Pulse(250);
  last_spi_poll = 0;
}

void App_LoopOnce(void)
{
  StatusLed_Service();
  HostLink_PollCommands();

  if ((HAL_GetTick() - last_spi_poll) >= FPGA_SPI_POLL_MS)
  {
    last_spi_poll = HAL_GetTick();
    StatusLed_Pulse(30);
    SendJsonTelemetry();
    FPGA_PollAllPorts();
  }
}
