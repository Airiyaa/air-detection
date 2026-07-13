/**************************************************************************************************
  Filename:       SampleApp.c
  Description:    Greenhouse ZigBee SampleApp for STM32 gateway.
**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "OSAL.h"
#include "ZGlobals.h"
#include "AF.h"
#include "aps_groups.h"
#include "ZDApp.h"

#include "SampleApp.h"
#include "SampleAppHw.h"

#include "OnBoard.h"

#include "hal_lcd.h"
#include "hal_led.h"
#include "hal_key.h"
#include "hal_uart.h"
#include "dht11_cc2530.h"

#define SAMPLEAPP_SW1_POLL_EVT 0x0010

/*********************************************************************
 * GLOBAL VARIABLES
 */
const cId_t SampleApp_ClusterList[SAMPLEAPP_MAX_CLUSTERS] =
{
  SAMPLEAPP_NODE1_CLUSTERID,
  SAMPLEAPP_NODE2_CLUSTERID,
  SAMPLEAPP_PERIODIC_CLUSTERID,
  SAMPLEAPP_FLASH_CLUSTERID,
  SAMPLEAPP_P2P_CLUSTERID,
  SAMPLEAPP_ALARM_CLUSTERID
};

const SimpleDescriptionFormat_t SampleApp_SimpleDesc =
{
  SAMPLEAPP_ENDPOINT,
  SAMPLEAPP_PROFID,
  SAMPLEAPP_DEVICEID,
  SAMPLEAPP_DEVICE_VERSION,
  SAMPLEAPP_FLAGS,
  SAMPLEAPP_MAX_CLUSTERS,
  (cId_t *)SampleApp_ClusterList,
  SAMPLEAPP_MAX_CLUSTERS,
  (cId_t *)SampleApp_ClusterList
};

endPointDesc_t SampleApp_epDesc;
uint8 SampleApp_TaskID;
devStates_t SampleApp_NwkState;
uint8 SampleApp_TransID;
afAddrType_t SampleApp_Periodic_DstAddr;
afAddrType_t SampleApp_Flash_DstAddr;
afAddrType_t SampleApp_P2P_DstAddr;
aps_Group_t SampleApp_Group;
uint8 SampleAppPeriodicCounter = 0;
uint8 SampleAppFlashCounter = 0;

static uint8 SampleAppAlarmPendingMask = 0;
static uint8 SampleAppAlarmValueMask = 0;
static uint8 SampleAppUartLine[8];
static uint8 SampleAppUartLineLen = 0;
static uint16 SampleAppNode1ShortAddr = 0xFFFF;
static uint16 SampleAppNode2ShortAddr = 0xFFFF;
static uint8 SampleAppNodeAddrValidMask = 0;
static uint8 SampleAppBuzzerAlarmActive = 0;
static uint8 SampleAppBuzzerOutputOn = 0;
static uint8 SampleAppGlobalAlarmEnable = 1;
static uint8 SampleAppLocalAlarmEnable = 1;
static uint8 SampleAppRemoteAlarmOn = 0;
static uint32 SampleAppLastKeyToggleMs = 0;
static uint8 SampleAppSw1LastLevel = 1;

/*********************************************************************
 * LOCAL FUNCTIONS
 */
void SampleApp_HandleKeys( uint8 shift, uint8 keys );
void SampleApp_MessageMSGCB( afIncomingMSGPacket_t *pckt );
void SampleApp_SendPeriodicMessage( void );
void SampleApp_SendFlashMessage( uint16 flashTime );
void SampleApp_Send_P2P_Message( void );
static void SampleApp_InitUart( void );
static void SampleApp_InitBoardSw1( void );
static void SampleApp_PollBoardSw1( void );
static void SampleApp_UartCallback( uint8 port, uint8 event );
static void SampleApp_SendToStm32( uint8 *prefix, uint8 prefixLen, afIncomingMSGPacket_t *pkt );
static void SampleApp_ProcessAlarmUartLine( void );
static void SampleApp_SendAlarmCommand( uint8 nodeId, uint8 alarmOn );
static void SampleApp_SendAlarmModeCommand( uint8 alarmEnable );
static void SampleApp_SendAlarmEnableCommand( uint8 nodeId, uint8 alarmEnable );
static uint8 SampleApp_IsLocalAlarmNode( uint8 nodeId );
static void SampleApp_SetAlarmMode( uint8 alarmEnable );
static void SampleApp_SetLocalAlarmEnable( uint8 alarmEnable );
static void SampleApp_ReportLocalAlarmEnable( void );
static void SampleApp_SetBuzzerForNode( uint8 nodeId, uint8 alarmOn );
static void SampleApp_ProcessBuzzerBeep( void );
static uint8 SampleApp_BuildAirPayload( uint8 *buf );

/*********************************************************************
 * PUBLIC FUNCTIONS
 */
void SampleApp_Init( uint8 task_id )
{
  SampleApp_TaskID = task_id;
  SampleApp_NwkState = DEV_INIT;
  SampleApp_TransID = 0;

 #if defined ( BUILD_ALL_DEVICES )
  if ( readCoordinatorJumper() )
    zgDeviceLogicalType = ZG_DEVICETYPE_COORDINATOR;
  else
    zgDeviceLogicalType = ZG_DEVICETYPE_ROUTER;
#endif

#if defined ( HOLD_AUTO_START )
  ZDOInitDevice(0);
#endif

  SampleApp_Periodic_DstAddr.addrMode = (afAddrMode_t)AddrBroadcast;
  SampleApp_Periodic_DstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_Periodic_DstAddr.addr.shortAddr = 0xFFFF;

  SampleApp_Flash_DstAddr.addrMode = (afAddrMode_t)afAddrGroup;
  SampleApp_Flash_DstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_Flash_DstAddr.addr.shortAddr = SAMPLEAPP_FLASH_GROUP;

  SampleApp_P2P_DstAddr.addrMode = (afAddrMode_t)afAddr16Bit;
  SampleApp_P2P_DstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_P2P_DstAddr.addr.shortAddr = 0x0000;

  SampleApp_epDesc.endPoint = SAMPLEAPP_ENDPOINT;
  SampleApp_epDesc.task_id = &SampleApp_TaskID;
  SampleApp_epDesc.simpleDesc = (SimpleDescriptionFormat_t *)&SampleApp_SimpleDesc;
  SampleApp_epDesc.latencyReq = noLatencyReqs;

  afRegister( &SampleApp_epDesc );
  RegisterForKeys( SampleApp_TaskID );

  SampleApp_Group.ID = 0x0001;
  osal_memcpy( SampleApp_Group.name, "Group 1", 7 );
  aps_AddGroup( SAMPLEAPP_ENDPOINT, &SampleApp_Group );

#if defined ( LCD_SUPPORTED )
  HalLcdWriteString( "SampleApp", HAL_LCD_LINE_1 );
#endif

  SampleApp_InitUart();
  SampleApp_InitBoardSw1();
  HalUARTWrite( 0, (uint8 *)"UartInit OK\n", sizeof("UartInit OK\n") - 1 );
  BuzzerControl( BUZZER_OFF );
  HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
}

uint16 SampleApp_ProcessEvent( uint8 task_id, uint16 events )
{
  afIncomingMSGPacket_t *MSGpkt;
  uint8 pending;

  (void)task_id;

  if ( events & SYS_EVENT_MSG )
  {
    MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( SampleApp_TaskID );
    while ( MSGpkt )
    {
      switch ( MSGpkt->hdr.event )
      {
        case KEY_CHANGE:
          SampleApp_HandleKeys( ((keyChange_t *)MSGpkt)->state, ((keyChange_t *)MSGpkt)->keys );
          break;

        case AF_INCOMING_MSG_CMD:
          SampleApp_MessageMSGCB( MSGpkt );
          break;

        case ZDO_STATE_CHANGE:
          SampleApp_NwkState = (devStates_t)(MSGpkt->hdr.status);
          if ( (SampleApp_NwkState == DEV_ROUTER) || (SampleApp_NwkState == DEV_END_DEVICE) )
          {
            osal_start_timerEx( SampleApp_TaskID,
                                SAMPLEAPP_SEND_PERIODIC_MSG_EVT,
                                SAMPLEAPP_SEND_PERIODIC_MSG_TIMEOUT );
            if ( SampleApp_NwkState == DEV_END_DEVICE )
            {
              osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SW1_POLL_EVT, 80 );
            }
          }
          break;

        default:
          break;
      }

      osal_msg_deallocate( (uint8 *)MSGpkt );
      MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive( SampleApp_TaskID );
    }

    return (events ^ SYS_EVENT_MSG);
  }

  if ( events & SAMPLEAPP_SEND_PERIODIC_MSG_EVT )
  {
    SampleApp_Send_P2P_Message();
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SEND_PERIODIC_MSG_EVT,
        (SAMPLEAPP_SEND_PERIODIC_MSG_TIMEOUT + (osal_rand() & 0x00FF)) );
    return (events ^ SAMPLEAPP_SEND_PERIODIC_MSG_EVT);
  }

  if ( events & SAMPLEAPP_BUZZER_SELF_TEST_OFF_EVT )
  {
    if ( SampleAppBuzzerAlarmActive == 0 )
    {
      BuzzerControl( BUZZER_OFF );
      HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
    }
    return (events ^ SAMPLEAPP_BUZZER_SELF_TEST_OFF_EVT);
  }

  if ( events & SAMPLEAPP_BUZZER_BEEP_EVT )
  {
    SampleApp_ProcessBuzzerBeep();
    return (events ^ SAMPLEAPP_BUZZER_BEEP_EVT);
  }

  if ( events & SAMPLEAPP_ALARM_CMD_EVT )
  {
    pending = SampleAppAlarmPendingMask;
    SampleAppAlarmPendingMask = 0;

    if ( (pending & 0x01) != 0 )
    {
      SampleApp_SendAlarmCommand( 1, (uint8)((SampleAppAlarmValueMask & 0x01) != 0) );
    }
    if ( (pending & 0x02) != 0 )
    {
      SampleApp_SendAlarmCommand( 2, (uint8)((SampleAppAlarmValueMask & 0x02) != 0) );
    }

    return (events ^ SAMPLEAPP_ALARM_CMD_EVT);
  }

  if ( events & SAMPLEAPP_SW1_POLL_EVT )
  {
    SampleApp_PollBoardSw1();
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_SW1_POLL_EVT, 80 );
    return (events ^ SAMPLEAPP_SW1_POLL_EVT);
  }

  return 0;
}

/*********************************************************************
 * Event Generation Functions
 */
void SampleApp_HandleKeys( uint8 shift, uint8 keys )
{
  (void)shift;
  (void)keys;
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */
void SampleApp_MessageMSGCB( afIncomingMSGPacket_t *pkt )
{
  switch ( pkt->clusterId )
  {
    case SAMPLEAPP_NODE1_CLUSTERID:
      SampleAppNode1ShortAddr = pkt->srcAddr.addr.shortAddr;
      SampleAppNodeAddrValidMask |= 0x01;
      SampleApp_SendToStm32( (uint8 *)"Node1 ", 6, pkt );
      break;

    case SAMPLEAPP_NODE2_CLUSTERID:
      SampleAppNode2ShortAddr = pkt->srcAddr.addr.shortAddr;
      SampleAppNodeAddrValidMask |= 0x02;
      SampleApp_SendToStm32( (uint8 *)"Node2 ", 6, pkt );
      break;

    case SAMPLEAPP_P2P_CLUSTERID:
      SampleApp_SendToStm32( (uint8 *)"Rx:", 3, pkt );
      break;

    case SAMPLEAPP_ALARM_CLUSTERID:
      if ( (pkt->cmd.DataLength >= 4) &&
           (pkt->cmd.Data[0] == 'A') &&
           ((pkt->cmd.Data[1] == '1') || (pkt->cmd.Data[1] == '2')) &&
           (pkt->cmd.Data[2] == ':') )
      {
        SampleApp_SetBuzzerForNode( (uint8)(pkt->cmd.Data[1] - '0'),
                                   (uint8)(pkt->cmd.Data[3] == '1') );
      }
      else if ( (pkt->cmd.DataLength >= 3) &&
                (pkt->cmd.Data[0] == 'M') &&
                (pkt->cmd.Data[1] == ':') &&
                ((pkt->cmd.Data[2] == '0') || (pkt->cmd.Data[2] == '1')) )
      {
        SampleApp_SetAlarmMode( (uint8)(pkt->cmd.Data[2] == '1') );
      }
      else if ( (pkt->cmd.DataLength >= 4) &&
                (pkt->cmd.Data[0] == 'E') &&
                ((pkt->cmd.Data[1] == '1') || (pkt->cmd.Data[1] == '2')) &&
                (pkt->cmd.Data[2] == ':') &&
                ((pkt->cmd.Data[3] == '0') || (pkt->cmd.Data[3] == '1')) )
      {
        if ( (SampleApp_NwkState == DEV_END_DEVICE) &&
             (SampleApp_IsLocalAlarmNode( (uint8)(pkt->cmd.Data[1] - '0') ) != 0) )
        {
          SampleApp_SetLocalAlarmEnable( (uint8)(pkt->cmd.Data[3] == '1') );
          SampleApp_ReportLocalAlarmEnable();
        }
      }
      break;

    default:
      break;
  }
}

void SampleApp_SendPeriodicMessage( void )
{
  uint8 data[32];
  uint8 len;

  len = SampleApp_BuildAirPayload( data );
  (void)AF_DataRequest( &SampleApp_Periodic_DstAddr, &SampleApp_epDesc,
                        SAMPLEAPP_PERIODIC_CLUSTERID,
                        len,
                        data,
                        &SampleApp_TransID,
                        AF_DISCV_ROUTE,
                        AF_DEFAULT_RADIUS );
}

void SampleApp_Send_P2P_Message( void )
{
  uint8 data[32];
  uint8 len;

  len = SampleApp_BuildAirPayload( data );
  (void)AF_DataRequest( &SampleApp_P2P_DstAddr, &SampleApp_epDesc,
                        SAMPLEAPP_NODE_CLUSTERID,
                        len,
                        data,
                        &SampleApp_TransID,
                        AF_DISCV_ROUTE,
                        AF_DEFAULT_RADIUS );
}

static void SampleApp_InitUart( void )
{
  halUARTCfg_t uartConfig;

  uartConfig.configured           = TRUE;
  uartConfig.baudRate             = HAL_UART_BR_115200;
  uartConfig.flowControl          = FALSE;
  uartConfig.flowControlThreshold = 0;
  uartConfig.idleTimeout          = 6;
  uartConfig.rx.maxBufSize        = 128;
  uartConfig.tx.maxBufSize        = 128;
  uartConfig.intEnable            = TRUE;
  uartConfig.callBackFunc         = SampleApp_UartCallback;

  HalUARTOpen( 0, &uartConfig );
}

static void SampleApp_InitBoardSw1( void )
{
  P1SEL &= (uint8)~BV(5);
  P1DIR &= (uint8)~BV(5);
  SampleAppSw1LastLevel = (P1 & BV(5)) ? 1 : 0;
}

static void SampleApp_PollBoardSw1( void )
{
  uint8 level;
  uint32 now;

  if ( SampleApp_NwkState != DEV_END_DEVICE )
  {
    return;
  }

  level = (P1 & BV(5)) ? 1 : 0;
  if ( (SampleAppSw1LastLevel != 0) && (level == 0) )
  {
    now = osal_GetSystemClock();
    if ( (SampleAppLastKeyToggleMs == 0) ||
         ((uint32)(now - SampleAppLastKeyToggleMs) >= 500) )
    {
      SampleAppLastKeyToggleMs = now;
      SampleApp_SetLocalAlarmEnable( (uint8)(SampleAppLocalAlarmEnable == 0) );
      SampleApp_ReportLocalAlarmEnable();
    }
  }

  SampleAppSw1LastLevel = level;
}

static void SampleApp_UartCallback( uint8 port, uint8 event )
{
  uint8 ch;

  if ( port != 0 )
  {
    return;
  }

  if ( (event & (HAL_UART_RX_FULL | HAL_UART_RX_ABOUT_FULL | HAL_UART_RX_TIMEOUT)) == 0 )
  {
    return;
  }

  while ( Hal_UART_RxBufLen( port ) > 0 )
  {
    if ( HalUARTRead( port, &ch, 1 ) == 0 )
    {
      break;
    }

    if ( ch == '\r' )
    {
      continue;
    }

    if ( ch == '\n' )
    {
      SampleApp_ProcessAlarmUartLine();
      SampleAppUartLineLen = 0;
      continue;
    }

    if ( SampleAppUartLineLen < (sizeof(SampleAppUartLine) - 1) )
    {
      SampleAppUartLine[SampleAppUartLineLen++] = ch;
      SampleAppUartLine[SampleAppUartLineLen] = 0;
    }
    else
    {
      SampleAppUartLineLen = 0;
    }
  }
}

static void SampleApp_SendToStm32( uint8 *prefix, uint8 prefixLen, afIncomingMSGPacket_t *pkt )
{
  HalUARTWrite( 0, prefix, prefixLen );
  HalUARTWrite( 0, pkt->cmd.Data, pkt->cmd.DataLength );
  HalUARTWrite( 0, (uint8 *)"\r\n", 2 );
}

static void SampleApp_ProcessAlarmUartLine( void )
{
  uint8 nodeId;
  uint8 mask;
  uint8 alarmOn;
  uint8 echo[18];

  if ( (SampleAppUartLineLen >= 3) &&
       (SampleAppUartLine[0] == 'M') &&
       (SampleAppUartLine[1] == ':') &&
       ((SampleAppUartLine[2] == '0') || (SampleAppUartLine[2] == '1')) )
  {
    osal_memcpy( echo, "AlarmMode M:0\r\n", 15 );
    echo[12] = SampleAppUartLine[2];
    HalUARTWrite( 0, echo, 15 );
    SampleApp_SendAlarmModeCommand( (uint8)(SampleAppUartLine[2] == '1') );
    return;
  }

  if ( (SampleAppUartLineLen >= 4) &&
       (SampleAppUartLine[0] == 'E') &&
       ((SampleAppUartLine[1] == '1') || (SampleAppUartLine[1] == '2')) &&
       (SampleAppUartLine[2] == ':') &&
       ((SampleAppUartLine[3] == '0') || (SampleAppUartLine[3] == '1')) )
  {
    nodeId = (uint8)(SampleAppUartLine[1] - '0');
    osal_memcpy( echo, "AlarmEnable E1:0\r\n", 18 );
    echo[13] = SampleAppUartLine[1];
    echo[15] = SampleAppUartLine[3];
    HalUARTWrite( 0, echo, 18 );
    SampleApp_SendAlarmEnableCommand( nodeId, (uint8)(SampleAppUartLine[3] == '1') );
    return;
  }

  if ( (SampleAppUartLineLen < 4) ||
       (SampleAppUartLine[0] != 'A') ||
       ((SampleAppUartLine[1] != '1') && (SampleAppUartLine[1] != '2')) ||
       (SampleAppUartLine[2] != ':') ||
       ((SampleAppUartLine[3] != '0') && (SampleAppUartLine[3] != '1')) )
  {
    return;
  }

  nodeId = (uint8)(SampleAppUartLine[1] - '0');
  mask = (uint8)(1 << (nodeId - 1));
  alarmOn = (uint8)(SampleAppUartLine[3] == '1');

  if ( alarmOn != 0 )
  {
    SampleAppAlarmValueMask |= mask;
  }
  else
  {
    SampleAppAlarmValueMask &= (uint8)(~mask);
  }

  SampleAppAlarmPendingMask |= mask;
  osal_memcpy( echo, "AlarmCmd A1:0\r\n", 15 );
  echo[10] = SampleAppUartLine[1];
  echo[12] = SampleAppUartLine[3];
  HalUARTWrite( 0, echo, 15 );
  osal_set_event( SampleApp_TaskID, SAMPLEAPP_ALARM_CMD_EVT );
}

static void SampleApp_SendAlarmCommand( uint8 nodeId, uint8 alarmOn )
{
  afAddrType_t dstAddr;
  uint8 data[4];
  afStatus_t status;

  data[0] = 'A';
  data[1] = (uint8)('0' + nodeId);
  data[2] = ':';
  data[3] = alarmOn ? '1' : '0';

  dstAddr.addrMode = (afAddrMode_t)afAddr16Bit;
  dstAddr.endPoint = SAMPLEAPP_ENDPOINT;

  if ( (nodeId == 1) && ((SampleAppNodeAddrValidMask & 0x01) != 0) )
  {
    dstAddr.addr.shortAddr = SampleAppNode1ShortAddr;
  }
  else if ( (nodeId == 2) && ((SampleAppNodeAddrValidMask & 0x02) != 0) )
  {
    dstAddr.addr.shortAddr = SampleAppNode2ShortAddr;
  }
  else
  {
    dstAddr.addrMode = (afAddrMode_t)AddrBroadcast;
    dstAddr.addr.shortAddr = 0xFFFF;
  }

  status = AF_DataRequest( &dstAddr, &SampleApp_epDesc,
                           SAMPLEAPP_ALARM_CLUSTERID,
                           sizeof(data),
                           data,
                           &SampleApp_TransID,
                           AF_DISCV_ROUTE,
                           AF_DEFAULT_RADIUS );

  if ( status == afStatus_SUCCESS )
  {
    HalUARTWrite( 0, (uint8 *)"AlarmSend ", 10 );
  }
  else
  {
    HalUARTWrite( 0, (uint8 *)"AlarmSend FAIL ", 15 );
  }
  HalUARTWrite( 0, data, sizeof(data) );
  HalUARTWrite( 0, (uint8 *)"\r\n", 2 );
}

static void SampleApp_SendAlarmModeCommand( uint8 alarmEnable )
{
  afAddrType_t dstAddr;
  uint8 data[3];
  afStatus_t status;

  data[0] = 'M';
  data[1] = ':';
  data[2] = alarmEnable ? '1' : '0';

  dstAddr.addrMode = (afAddrMode_t)AddrBroadcast;
  dstAddr.endPoint = SAMPLEAPP_ENDPOINT;
  dstAddr.addr.shortAddr = 0xFFFF;

  status = AF_DataRequest( &dstAddr, &SampleApp_epDesc,
                           SAMPLEAPP_ALARM_CLUSTERID,
                           sizeof(data),
                           data,
                           &SampleApp_TransID,
                           AF_DISCV_ROUTE,
                           AF_DEFAULT_RADIUS );

  if ( status == afStatus_SUCCESS )
  {
    HalUARTWrite( 0, (uint8 *)"AlarmModeSend ", 14 );
  }
  else
  {
    HalUARTWrite( 0, (uint8 *)"AlarmModeSend FAIL ", 19 );
  }
  HalUARTWrite( 0, data, sizeof(data) );
  HalUARTWrite( 0, (uint8 *)"\r\n", 2 );
}

static void SampleApp_SendAlarmEnableCommand( uint8 nodeId, uint8 alarmEnable )
{
  afAddrType_t dstAddr;
  uint8 data[4];
  afStatus_t status;

  data[0] = 'E';
  data[1] = (uint8)('0' + nodeId);
  data[2] = ':';
  data[3] = alarmEnable ? '1' : '0';

  dstAddr.addrMode = (afAddrMode_t)afAddr16Bit;
  dstAddr.endPoint = SAMPLEAPP_ENDPOINT;

  if ( (nodeId == 1) && ((SampleAppNodeAddrValidMask & 0x01) != 0) )
  {
    dstAddr.addr.shortAddr = SampleAppNode1ShortAddr;
  }
  else if ( (nodeId == 2) && ((SampleAppNodeAddrValidMask & 0x02) != 0) )
  {
    dstAddr.addr.shortAddr = SampleAppNode2ShortAddr;
  }
  else
  {
    dstAddr.addrMode = (afAddrMode_t)AddrBroadcast;
    dstAddr.addr.shortAddr = 0xFFFF;
  }

  status = AF_DataRequest( &dstAddr, &SampleApp_epDesc,
                           SAMPLEAPP_ALARM_CLUSTERID,
                           sizeof(data),
                           data,
                           &SampleApp_TransID,
                           AF_DISCV_ROUTE,
                           AF_DEFAULT_RADIUS );

  if ( status == afStatus_SUCCESS )
  {
    HalUARTWrite( 0, (uint8 *)"AlarmEnableSend ", 16 );
  }
  else
  {
    HalUARTWrite( 0, (uint8 *)"AlarmEnableSend FAIL ", 21 );
  }
  HalUARTWrite( 0, data, sizeof(data) );
  HalUARTWrite( 0, (uint8 *)"\r\n", 2 );
}

static uint8 SampleApp_IsLocalAlarmNode( uint8 nodeId )
{
  if ( (nodeId == 1) && (SAMPLEAPP_NODE_CLUSTERID == SAMPLEAPP_NODE1_CLUSTERID) )
  {
    return 1;
  }

  if ( (nodeId == 2) && (SAMPLEAPP_NODE_CLUSTERID == SAMPLEAPP_NODE2_CLUSTERID) )
  {
    return 1;
  }

  return 0;
}

static void SampleApp_SetAlarmMode( uint8 alarmEnable )
{
  SampleAppGlobalAlarmEnable = alarmEnable;

  if ( alarmEnable == 0 )
  {
    SampleAppBuzzerAlarmActive = 0;
    SampleAppBuzzerOutputOn = 0;
    BuzzerControl( BUZZER_OFF );
    HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
  }
  else if ( (SampleAppRemoteAlarmOn != 0) && (SampleAppLocalAlarmEnable != 0) )
  {
    SampleApp_SetBuzzerForNode( (SAMPLEAPP_NODE_CLUSTERID == SAMPLEAPP_NODE1_CLUSTERID) ? 1 : 2, 1 );
  }
}

static void SampleApp_SetLocalAlarmEnable( uint8 alarmEnable )
{
  SampleAppLocalAlarmEnable = alarmEnable;

  if ( alarmEnable == 0 )
  {
    SampleAppBuzzerAlarmActive = 0;
    SampleAppBuzzerOutputOn = 0;
    BuzzerControl( BUZZER_OFF );
    HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
  }
  else if ( (SampleAppRemoteAlarmOn != 0) && (SampleAppGlobalAlarmEnable != 0) )
  {
    SampleApp_SetBuzzerForNode( (SAMPLEAPP_NODE_CLUSTERID == SAMPLEAPP_NODE1_CLUSTERID) ? 1 : 2, 1 );
  }
}

static void SampleApp_ReportLocalAlarmEnable( void )
{
  if ( SampleApp_NwkState == DEV_END_DEVICE )
  {
    SampleApp_Send_P2P_Message();
  }
}

static void SampleApp_SetBuzzerForNode( uint8 nodeId, uint8 alarmOn )
{
  if ( SampleApp_IsLocalAlarmNode( nodeId ) != 0 )
  {
    SampleAppRemoteAlarmOn = alarmOn;

    if ( (alarmOn != 0) &&
         (SampleAppGlobalAlarmEnable != 0) &&
         (SampleAppLocalAlarmEnable != 0) )
    {
      if ( SampleAppBuzzerAlarmActive == 0 )
      {
        SampleAppBuzzerAlarmActive = 1;
        SampleAppBuzzerOutputOn = 1;
        BuzzerControl( BUZZER_ON );
        HalLedSet( HAL_LED_1, HAL_LED_MODE_ON );
        osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_BUZZER_BEEP_EVT, 180 );
      }
    }
    else
    {
      SampleAppBuzzerAlarmActive = 0;
      SampleAppBuzzerOutputOn = 0;
      BuzzerControl( BUZZER_OFF );
      HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
    }
  }
}

static void SampleApp_ProcessBuzzerBeep( void )
{
  if ( SampleAppBuzzerAlarmActive == 0 )
  {
    SampleAppBuzzerOutputOn = 0;
    BuzzerControl( BUZZER_OFF );
    HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
    return;
  }

  if ( SampleAppBuzzerOutputOn != 0 )
  {
    SampleAppBuzzerOutputOn = 0;
    BuzzerControl( BUZZER_OFF );
    HalLedSet( HAL_LED_1, HAL_LED_MODE_OFF );
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_BUZZER_BEEP_EVT, 140 );
  }
  else
  {
    SampleAppBuzzerOutputOn = 1;
    BuzzerControl( BUZZER_ON );
    HalLedSet( HAL_LED_1, HAL_LED_MODE_ON );
    osal_start_timerEx( SampleApp_TaskID, SAMPLEAPP_BUZZER_BEEP_EVT, 180 );
  }
}

static uint8 SampleApp_BuildAirPayload( uint8 *buf )
{
  static uint8 lastTemperature = 0;
  static uint8 lastHumidity = 0;
  uint8 temperature = 0;
  uint8 humidity = 0;

  if ( DHT11_Read( &temperature, &humidity ) != 0 )
  {
    lastTemperature = temperature;
    lastHumidity = humidity;
  }
  else
  {
    temperature = lastTemperature;
    humidity = lastHumidity;
  }

  osal_memcpy( buf, "T:25 H:60 E:1", 13 );
  buf[2] = '0' + (temperature / 10);
  buf[3] = '0' + (temperature % 10);
  buf[7] = '0' + (humidity / 10);
  buf[8] = '0' + (humidity % 10);
  buf[12] = SampleAppLocalAlarmEnable ? '1' : '0';
  return 13;
}

void SampleApp_SendFlashMessage( uint16 flashTime )
{
  uint8 buffer[3];
  buffer[0] = (uint8)(SampleAppFlashCounter++);
  buffer[1] = LO_UINT16( flashTime );
  buffer[2] = HI_UINT16( flashTime );

  (void)AF_DataRequest( &SampleApp_Flash_DstAddr, &SampleApp_epDesc,
                        SAMPLEAPP_FLASH_CLUSTERID,
                        3,
                        buffer,
                        &SampleApp_TransID,
                        AF_DISCV_ROUTE,
                        AF_DEFAULT_RADIUS );
}

/*********************************************************************
*********************************************************************/
