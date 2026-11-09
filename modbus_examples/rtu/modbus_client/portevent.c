/*
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mb_m.h"
#include "mbport.h"

/* ----------------------- Variables ----------------------------------------*/
static volatile uint32_t eQueuedEvent;
static BOOL xMasterReady;
static BOOL xRequestBusy;

#define MASTER_COMPLETION_EVENTS (EV_MASTER_PROCESS_SUCESS | EV_MASTER_ERROR_RESPOND_TIMEOUT | \
                                  EV_MASTER_ERROR_RECEIVE_DATA | EV_MASTER_ERROR_EXECUTE_FUNCTION)

/* ----------------------- Start implementation -----------------------------*/
BOOL
xMBMasterPortEventInit( void )
{
    ENTER_CRITICAL_SECTION();
    eQueuedEvent = 0;
    xMasterReady = FALSE;
    EXIT_CRITICAL_SECTION();
    return TRUE;
}

BOOL
xMBMasterPortEventPost( eMBMasterEventType eEvent )
{
    ENTER_CRITICAL_SECTION();
    eQueuedEvent |= eEvent;
    EXIT_CRITICAL_SECTION();
    return TRUE;
}

/*
 * in os the event get should be block when no event
 * in on_on the event just get the varibale and use the poll way to check the variable always.
 */
BOOL
xMBMasterPortEventGet( eMBMasterEventType * eEvent )
{
    BOOL            xEventHappened = FALSE;

    ENTER_CRITICAL_SECTION();
    if (eQueuedEvent & EV_MASTER_READY) {
        *eEvent = EV_MASTER_READY;
        xMasterReady = TRUE;
        xEventHappened = TRUE;
    } else if (eQueuedEvent & EV_MASTER_FRAME_RECEIVED) {
        *eEvent = EV_MASTER_FRAME_RECEIVED;
        xEventHappened = TRUE;
    } else if (eQueuedEvent & EV_MASTER_EXECUTE) {
        *eEvent = EV_MASTER_EXECUTE;
        xEventHappened = TRUE;
    } else if (xMasterReady && (eQueuedEvent & EV_MASTER_FRAME_SENT)) {
        *eEvent = EV_MASTER_FRAME_SENT;
        xEventHappened = TRUE;
    } else if (eQueuedEvent & EV_MASTER_ERROR_PROCESS) {
        *eEvent = EV_MASTER_ERROR_PROCESS;
        xEventHappened = TRUE;
    }
    if (xEventHappened) {
        eQueuedEvent &= ~(*eEvent);
    }
    EXIT_CRITICAL_SECTION();
    return xEventHappened;
}

/**
 * This function is initialize the OS resource for modbus master.
 * Note:The resource is define by OS.If you not use OS this function can be empty.
 *
 */
void vMBMasterOsResInit( void )
{
  xRequestBusy = FALSE;
}

/**
 * This function is take Mobus Master running resource.
 * Note:The resource is define by Operating System.If you not use OS this function can be just return TRUE.
 *
 * @param lTimeOut the waiting time.
 *
 * @return resource taked result
 */
BOOL xMBMasterRunResTake( LONG lTimeOut )
{
  BOOL taken;
  (void)lTimeOut;
  ENTER_CRITICAL_SECTION();
  taken = !xRequestBusy;
  if (taken) {
    xRequestBusy = TRUE;
    eQueuedEvent &= ~MASTER_COMPLETION_EVENTS;
  }
  EXIT_CRITICAL_SECTION();
  return taken;
}

/**
 * This function is release Mobus Master running resource.
 * Note:The resource is define by Operating System.If you not use OS this function can be empty.
 *
 */
void vMBMasterRunResRelease( void )
{
  ENTER_CRITICAL_SECTION();
  xRequestBusy = FALSE;
  EXIT_CRITICAL_SECTION();
}

/**
 * This is modbus master respond timeout error process callback function.
 * @note There functions will block modbus master poll while execute OS waiting.
 * So,for real-time of system.Do not execute too much waiting process.
 *
 * @param ucDestAddress destination salve address
 * @param pucPDUData PDU buffer data
 * @param ucPDULength PDU buffer length
 *
 */
void vMBMasterErrorCBRespondTimeout(UCHAR ucDestAddress, const UCHAR* pucPDUData,
    USHORT ucPDULength) {

    xMBMasterPortEventPost(EV_MASTER_ERROR_RESPOND_TIMEOUT);
}

/**
 * This is modbus master receive data error process callback function.
 * @note There functions will block modbus master poll while execute OS waiting.
 * So,for real-time of system.Do not execute too much waiting process.
 *
 * @param ucDestAddress destination salve address
 * @param pucPDUData PDU buffer data
 * @param ucPDULength PDU buffer length
 *
 */
void vMBMasterErrorCBReceiveData(UCHAR ucDestAddress, const UCHAR* pucPDUData,
    USHORT ucPDULength) {

    xMBMasterPortEventPost(EV_MASTER_ERROR_RECEIVE_DATA);
}

/**
 * This is modbus master execute function error process callback function.
 * @note There functions will block modbus master poll while execute OS waiting.
 * So,for real-time of system.Do not execute too much waiting process.
 *
 * @param ucDestAddress destination salve address
 * @param pucPDUData PDU buffer data
 * @param ucPDULength PDU buffer length
 *
 */
void vMBMasterErrorCBExecuteFunction(UCHAR ucDestAddress, const UCHAR* pucPDUData,
    USHORT ucPDULength) {

    xMBMasterPortEventPost(EV_MASTER_ERROR_EXECUTE_FUNCTION);
}

/**
 * This is modbus master request process success callback function.
 * @note There functions will block modbus master poll while execute OS waiting.
 * So,for real-time of system.Do not execute too much waiting process.
 *
 */
void vMBMasterCBRequestScuuess( void ) {
    /**
     * @note This code is use OS's event mechanism for modbus master protocol stack.
     * If you don't use OS, you can change it.
     */
    //rt_event_send(&xMasterOsEvent, EV_MASTER_PROCESS_SUCESS);

    /* You can add your code under here. */
    xMBMasterPortEventPost(EV_MASTER_PROCESS_SUCESS);
}

/**
 * This function is wait for modbus master request finish and return result.
 * Waiting result include request process success, request respond timeout,
 * receive data error and execute function error.You can use the above callback function.
 * @note If you are use OS, you can use OS's event mechanism. Otherwise you have to run
 * much user custom delay for waiting.
 *
 * @return request error code
 */
eMBMasterReqErrCode eMBMasterWaitRequestFinish(void) {
  uint32_t completion;
  for (;;) {
    (void)eMBMasterPoll();
    ENTER_CRITICAL_SECTION();
    completion = eQueuedEvent & MASTER_COMPLETION_EVENTS;
    eQueuedEvent &= ~completion;
    EXIT_CRITICAL_SECTION();
    if (completion & EV_MASTER_ERROR_RESPOND_TIMEOUT) return MB_MRE_TIMEDOUT;
    if (completion & EV_MASTER_ERROR_RECEIVE_DATA) return MB_MRE_REV_DATA;
    if (completion & EV_MASTER_ERROR_EXECUTE_FUNCTION) return MB_MRE_EXE_FUN;
    if (completion & EV_MASTER_PROCESS_SUCESS) return MB_MRE_NO_ERR;
    }
}


