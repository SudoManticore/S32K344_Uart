
/* User includes */
#include "Lpuart_Uart_Ip.h"
#include "Flexio_Uart_Ip.h"
#include "Lpuart_Uart_Ip_Irq.h"
#include "Flexio_Uart_Ip_Irq.h"
#include "Flexio_Mcl_Ip.h"
#include "Clock_Ip.h"
#include "IntCtrl_Ip.h"
#include "Siul2_Port_Ip.h"
#include "string.h"
#include "FlexCAN_Ip.h"
#include <stdio.h>
 #include <strings.h>

/* Welcome messages displayed at the console */
#define WELCOME_MSG_1 "Start CAN data Trasmit\r\n"
#define WELCOME_MSG_2 "Start CAN data Stop\r\n"

/* Error message displayed at the console, in case data is received erroneously */
#define ERROR_MSG "An error occurred! The application will stop!\r\n"

/* Length of the message to be received from the console */
#define MSG_LEN  50U
#define REV_MSG_LEN  10U

/* Define channel */
#define UART_LPUART_INTERNAL_CHANNEL  3
#define UART_FLEXIO_TX_CHANNEL  0
#define UART_FLEXIO_RX_CHANNEL  1

#define MSG_ID 20u
#define MSG_ID_2 21u
#define RX_MB_IDX 1U
#define RX_MB_IDX_2 2U

#define TX_MB_IDX 0U

volatile int exit_code = 0;


/* Define enum which module is receiver */
typedef enum
{
    LPUART_RECEIVER = 0,
    FLEXIO_RECEIVER = 1

} Receiver_Module_Type;

boolean User_Str_Cmp(const uint8 * pBuffer1, const uint8 * pBuffer2, const uint32 length)
{
    uint32 idx = 0;
    for (idx = 0; idx < length; idx++)
    {
        if(pBuffer1[idx] != pBuffer2[idx])
        {
            return FALSE;
        }
    }
    return TRUE;
}

boolean Send_Data(const uint8* pBuffer, uint32 length)
{
    volatile Flexio_Uart_Ip_StatusType flexioStatus = FLEXIO_UART_IP_STATUS_ERROR;
    uint32 remainingBytes;
    uint32 T_timeout = 0xFFFFFF;

    	/* Uart_AsyncSend transmit data */
        flexioStatus = Flexio_Uart_Ip_AsyncSend(UART_FLEXIO_TX_CHANNEL, pBuffer, length);
        if (FLEXIO_UART_IP_STATUS_SUCCESS != flexioStatus)
        {
            return FALSE;
        }

        /* Check for no on-going transmission */
        do
        {
            flexioStatus = Flexio_Uart_Ip_GetStatus(UART_FLEXIO_TX_CHANNEL, &remainingBytes);
        } while (FLEXIO_UART_IP_STATUS_BUSY == flexioStatus && 0 < T_timeout--);

    return TRUE;
}


boolean Receive_Data(void){

	uint8  Rx_Buffer[REV_MSG_LEN];
	volatile Lpuart_Uart_Ip_StatusType lpuartStatus = LPUART_UART_IP_STATUS_ERROR;
	uint32 remainingBytes;
	uint32 T_timeout = 0xFFFFFF;


	memset(Rx_Buffer, 0 , REV_MSG_LEN);

	Lpuart_Uart_Ip_AsyncReceive(UART_LPUART_INTERNAL_CHANNEL, Rx_Buffer, REV_MSG_LEN);

	  do
	  {
			lpuartStatus = Lpuart_Uart_Ip_GetReceiveStatus(UART_LPUART_INTERNAL_CHANNEL, &remainingBytes);
		} while (LPUART_UART_IP_STATUS_BUSY == lpuartStatus && 0 < T_timeout--);

		if ( LPUART_UART_IP_STATUS_SUCCESS != lpuartStatus )
		{
			Send_Data((uint8 *)"MESSAGE RECEIVE FAILD", 19);
			return FALSE;
		}
		else
			Send_Data(Rx_Buffer, REV_MSG_LEN);
	return 0;
}




/* User includes */
uint8 dummyData[8] = {11,22,33,44,55,66,77};

extern void CAN0_ORED_0_31_MB_IRQHandler(void);

int main(void)
{
    /* Write your code here */

    /* Init clock  */
    Clock_Ip_Init(&Clock_Ip_aClockConfig[0]);

    /* Initialize all pins */
    Siul2_Port_Ip_Init(NUM_OF_CONFIGURED_PINS0, g_pin_mux_InitConfigArr0);

    /* Init Flexio common Mcl  */
    Flexio_Mcl_Ip_InitDevice(&Flexio_Ip_xFlexioInit);

    //Initialize IRQs
    IntCtrl_Ip_EnableIrq(FlexCAN0_1_IRQn);

    IntCtrl_Ip_Init(&IntCtrlConfig_0);

    IntCtrl_Ip_ConfigIrqRouting(&intRouteConfig);

    IntCtrl_Ip_InstallHandler(FlexCAN0_1_IRQn, CAN0_ORED_0_31_MB_IRQHandler, NULL_PTR);

    Flexcan_Ip_DataInfoType rx_info = {
                    .msg_id_type = FLEXCAN_MSG_ID_STD,
                    .data_length = 8u,
                    .is_polling = TRUE,
                    .is_remote = FALSE
            };

    		Flexcan_Ip_MsgBuffType rxData;

    		//  Initializes driver

    		Lpuart_Uart_Ip_Init(UART_LPUART_INTERNAL_CHANNEL, &Lpuart_Uart_Ip_xHwConfigPB_3_BOARD_INITPERIPHERALS);
    		Flexio_Uart_Ip_Init(UART_FLEXIO_TX_CHANNEL, &Flexio_Uart_Ip_xHwConfigPB_0_BOARD_INITPERIPHERALS);
    		Flexio_Uart_Ip_Init(UART_FLEXIO_RX_CHANNEL, &Flexio_Uart_Ip_xHwConfigPB_1_BOARD_INITPERIPHERALS);

            FlexCAN_Ip_Init(INST_FLEXCAN_0, &FlexCAN_State0, &FlexCAN_Config0);


            Send_Data((const uint8 *)WELCOME_MSG_1, strlen(WELCOME_MSG_1));  //Indicate CAN start

            FlexCAN_Ip_SetStartMode(INST_FLEXCAN_0);

            FlexCAN_Ip_ConfigRxMb(INST_FLEXCAN_0, RX_MB_IDX, &rx_info, MSG_ID);
            rx_info.is_polling = FALSE;

            FlexCAN_Ip_ConfigRxMb(INST_FLEXCAN_0, RX_MB_IDX_2, &rx_info, MSG_ID_2);

            rx_info.is_polling = FALSE;

       //     FlexCAN_Ip_Send(INST_FLEXCAN_0, TX_MB_IDX, &rx_info, MSG_ID, (uint8 *)&dummyData);

            while(1){

            		FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX, &rxData, TRUE);

                    while(FlexCAN_Ip_GetTransferStatus(INST_FLEXCAN_0, RX_MB_IDX) != FLEXCAN_STATUS_SUCCESS)
                    { FlexCAN_Ip_MainFunctionRead(INST_FLEXCAN_0, RX_MB_IDX); }


            char RX_BUF[1024] = {0};

            sprintf(RX_BUF,"MSG ID %ld\n\rRECEIVED DATA:%d\r\n",rxData.msgId,( rxData.data[0] << 8) | (rxData.data[1]));

            	for(int i=0; i<100000;i++);

            Send_Data((const uint8 *)RX_BUF, strlen(RX_BUF));  //Indicate CAN stop



            /*******************************/

            FlexCAN_Ip_Receive(INST_FLEXCAN_0, RX_MB_IDX_2, &rxData, TRUE);

                                while(FlexCAN_Ip_GetTransferStatus(INST_FLEXCAN_0, RX_MB_IDX_2) != FLEXCAN_STATUS_SUCCESS)
                                { FlexCAN_Ip_MainFunctionRead(INST_FLEXCAN_0, RX_MB_IDX_2); }


                        //RX_BUF[1024] = {0};
                        bzero(RX_BUF,sizeof(RX_BUF));

                        sprintf(RX_BUF,"MSG ID %ld\n\rRECEIVED DATA:%d\r\n",rxData.msgId,( rxData.data[0] << 8) | (rxData.data[1]));

                        	for(int i=0; i<100000;i++);

                        Send_Data((const uint8 *)RX_BUF, strlen(RX_BUF));  //Indicate CAN stop

            /*******************************/

            }


            FlexCAN_Ip_SetStopMode(INST_FLEXCAN_0);

            /* Deinit Flexio common Mcl  */
            FlexCAN_Ip_Deinit(INST_FLEXCAN_0);
            Flexio_Mcl_Ip_DeinitDevice(UART_FLEXIO_RX_CHANNEL);
            Flexio_Mcl_Ip_DeinitDevice(UART_FLEXIO_TX_CHANNEL);
            Send_Data((const uint8 *)WELCOME_MSG_2, strlen(WELCOME_MSG_2));  //Indicate CAN stop


    return exit_code;
}

