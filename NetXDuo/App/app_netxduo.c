/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_netxduo.c
  * @author  MCD Application Team
  * @brief   NetXDuo applicative file
  ******************************************************************************
    * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_netxduo.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "nx_stm32_phy_driver.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define UDP_ECHO_PORT    5000

#define LINK_THREAD_STACK_SIZE    2048
#define LINK_THREAD_PRIORITY      (NX_APP_INSTANCE_PRIORITY + 1)
#define LINK_POLL_PERIOD_MS       500

#define TCP_ECHO_PORT           7000
#define TCP_THREAD_STACK_SIZE   2048
#define TCP_THREAD_PRIORITY     (NX_APP_INSTANCE_PRIORITY + 1)

#define TCP_IDLE_TIMEOUT_MS    10000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TX_THREAD      NxAppThread;
NX_PACKET_POOL NxAppPool;
NX_IP          NetXDuoEthIpInstance;
/* USER CODE BEGIN PV */
NX_UDP_SOCKET UdpSocket;

TX_THREAD LinkThread;

TX_THREAD TcpThread;
NX_TCP_SOCKET TcpSocket;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static VOID nx_app_thread_entry (ULONG thread_input);
/* USER CODE BEGIN PFP */
static VOID link_thread_entry(ULONG thread_input);
void safe_printf(const char *fmt, ...);

static VOID tcp_thread_entry(ULONG thread_input);
/* USER CODE END PFP */

/**
  * @brief  Application NetXDuo Initialization.
  * @param memory_ptr: memory pointer
  * @retval int
  */
UINT MX_NetXDuo_Init(VOID *memory_ptr)
{
  UINT ret = NX_SUCCESS;
  TX_BYTE_POOL *byte_pool = (TX_BYTE_POOL*)memory_ptr;
   CHAR *pointer;

   /* USER CODE BEGIN App_NetXDuo_MEM_POOL */
  (void)byte_pool;
  /* USER CODE END App_NetXDuo_MEM_POOL */
  /* USER CODE BEGIN 0 */

  /* USER CODE END 0 */

  /* Initialize the NetXDuo system. */
  nx_system_initialize();

    /* Allocate the memory for packet_pool.  */
  if (tx_byte_allocate(byte_pool, (VOID **) &pointer, NX_APP_PACKET_POOL_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
    return TX_POOL_ERROR;
  }

  /* Create the Packet pool to be used for packet allocation,
   * If extra NX_PACKET are to be used the NX_APP_PACKET_POOL_SIZE should be increased
   */
  ret = nx_packet_pool_create(&NxAppPool, "NetXDuo App Pool", DEFAULT_PAYLOAD_SIZE, pointer, NX_APP_PACKET_POOL_SIZE);

  if (ret != NX_SUCCESS)
  {
    return NX_POOL_ERROR;
  }

    /* Allocate the memory for Ip_Instance */
  if (tx_byte_allocate(byte_pool, (VOID **) &pointer, Nx_IP_INSTANCE_THREAD_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
    return TX_POOL_ERROR;
  }

   /* Create the main NX_IP instance */
  ret = nx_ip_create(&NetXDuoEthIpInstance, "NetX Ip instance", NX_APP_DEFAULT_IP_ADDRESS, NX_APP_DEFAULT_NET_MASK, &NxAppPool, nx_stm32_eth_driver,
                     pointer, Nx_IP_INSTANCE_THREAD_SIZE, NX_APP_INSTANCE_PRIORITY);

  if (ret != NX_SUCCESS)
  {
    return NX_NOT_SUCCESSFUL;
  }

    /* Allocate the memory for ARP */
  if (tx_byte_allocate(byte_pool, (VOID **) &pointer, DEFAULT_ARP_CACHE_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
    return TX_POOL_ERROR;
  }

  /* Enable the ARP protocol and provide the ARP cache size for the IP instance */

  /* USER CODE BEGIN ARP_Protocol_Initialization */

  /* USER CODE END ARP_Protocol_Initialization */

  ret = nx_arp_enable(&NetXDuoEthIpInstance, (VOID *)pointer, DEFAULT_ARP_CACHE_SIZE);

  if (ret != NX_SUCCESS)
  {
    return NX_NOT_SUCCESSFUL;
  }

  /* Enable the ICMP */

  /* USER CODE BEGIN ICMP_Protocol_Initialization */

  /* USER CODE END ICMP_Protocol_Initialization */

  ret = nx_icmp_enable(&NetXDuoEthIpInstance);

  if (ret != NX_SUCCESS)
  {
    return NX_NOT_SUCCESSFUL;
  }

  /* Enable TCP Protocol */

  /* USER CODE BEGIN TCP_Protocol_Initialization */

  /* USER CODE END TCP_Protocol_Initialization */

  ret = nx_tcp_enable(&NetXDuoEthIpInstance);

  if (ret != NX_SUCCESS)
  {
    return NX_NOT_SUCCESSFUL;
  }

  /* Enable the UDP protocol required for  DHCP communication */

  /* USER CODE BEGIN UDP_Protocol_Initialization */

  /* USER CODE END UDP_Protocol_Initialization */

  ret = nx_udp_enable(&NetXDuoEthIpInstance);

  if (ret != NX_SUCCESS)
  {
    return NX_NOT_SUCCESSFUL;
  }

   /* Allocate the memory for main thread   */
  if (tx_byte_allocate(byte_pool, (VOID **) &pointer, NX_APP_THREAD_STACK_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
    return TX_POOL_ERROR;
  }

  /* Create the main thread */
  ret = tx_thread_create(&NxAppThread, "NetXDuo App thread", nx_app_thread_entry , 0, pointer, NX_APP_THREAD_STACK_SIZE,
                         NX_APP_THREAD_PRIORITY, NX_APP_THREAD_PRIORITY, TX_NO_TIME_SLICE, TX_AUTO_START);

  if (ret != TX_SUCCESS)
  {
    return TX_THREAD_ERROR;
  }

  /* USER CODE BEGIN MX_NetXDuo_Init */
  if (tx_byte_allocate(byte_pool, (VOID **)&pointer,
                       LINK_THREAD_STACK_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
      return TX_POOL_ERROR;
  }

  if (tx_thread_create(&LinkThread, "link_thread", link_thread_entry, 0,
                       pointer, LINK_THREAD_STACK_SIZE,
                       LINK_THREAD_PRIORITY, LINK_THREAD_PRIORITY,
                       TX_NO_TIME_SLICE, TX_AUTO_START) != TX_SUCCESS)
  {
      return TX_THREAD_ERROR;
  }

  if (tx_byte_allocate(byte_pool, (VOID **)&pointer,
                       TCP_THREAD_STACK_SIZE, TX_NO_WAIT) != TX_SUCCESS)
  {
      return TX_POOL_ERROR;
  }

  if (tx_thread_create(&TcpThread, "tcp_thread", tcp_thread_entry, 0,
                       pointer, TCP_THREAD_STACK_SIZE,
                       TCP_THREAD_PRIORITY, TCP_THREAD_PRIORITY,
                       TX_NO_TIME_SLICE, TX_AUTO_START) != TX_SUCCESS)
  {
      return TX_THREAD_ERROR;
  }
  /* USER CODE END MX_NetXDuo_Init */

  return ret;
}

/**
* @brief  Main thread entry.
* @param thread_input: ULONG user argument used by the thread entry
* @retval none
*/
static VOID nx_app_thread_entry (ULONG thread_input)
{
  /* USER CODE BEGIN Nx_App_Thread_Entry 0 */

	NX_PACKET *packet;
	ULONG source_ip;
	UINT source_port;
	UINT status;

	(void)thread_input;

	/* Create the UDP socket on the IP instance */
	status = nx_udp_socket_create(&NetXDuoEthIpInstance, &UdpSocket, "UDP echo socket", NX_IP_NORMAL, NX_FRAGMENT_OKAY, NX_IP_TIME_TO_LIVE, 5);

	if (status != NX_SUCCESS)
	{
		return;
	}

	/* Bind the socket to the echo port */
	status = nx_udp_socket_bind(&UdpSocket, UDP_ECHO_PORT, NX_WAIT_FOREVER);

	if (status != NX_SUCCESS)
	{
		return;
	}

	while (1)
	{
		/* Sleep until a datagram arrives */
		if (nx_udp_socket_receive(&UdpSocket, &packet,
				NX_WAIT_FOREVER) == NX_SUCCESS)
		{
			/* Find out who sent it */
			nx_udp_source_extract(packet, &source_ip, &source_port);

			/* Send the same packet back to the sender */
			if (nx_udp_socket_send(&UdpSocket, packet,
					source_ip, source_port) != NX_SUCCESS)
			{
				nx_packet_release(packet);
			}
		}
	}
  /* USER CODE END Nx_App_Thread_Entry 0 */

}
/* USER CODE BEGIN 1 */
void phy_dump(void);
static VOID link_thread_entry(ULONG thread_input)
{
    int32_t phy_state;
    UINT status;
    ULONG result = 0;
    UINT enabled = 0;
    int32_t last_state = -100;

    (void)thread_input;

    while (1)
    {
        phy_state = nx_eth_phy_get_link_state();

        /* Dump the PHY registers whenever the reported state changes */
        if (phy_state != last_state)
        {
            safe_printf("[LINK] phy state = %ld\r\n", (long)phy_state);
            phy_dump();
            last_state = phy_state;
        }

        /* Link is up with a known speed and duplex: states 2 to 5 */
        if ((enabled == 0) &&
            (phy_state >= ETH_PHY_STATUS_100MBITS_FULLDUPLEX) &&
            (phy_state <= ETH_PHY_STATUS_10MBITS_HALFDUPLEX))
        {
            status = nx_ip_driver_direct_command(&NetXDuoEthIpInstance,
                                                 NX_LINK_ENABLE, &result);

            safe_printf("[LINK] phy=%ld status=%u result=%lu\r\n",
                        (long)phy_state, status, result);

            if ((status == NX_SUCCESS) || (status == NX_ALREADY_ENABLED))
            {
                enabled = 1;
            }
        }

        tx_thread_sleep((LINK_POLL_PERIOD_MS *
                         TX_TIMER_TICKS_PER_SECOND) / 1000);
    }
}

static VOID tcp_thread_entry(ULONG thread_input)
{
    NX_PACKET *packet;
    UINT status;
    ULONG idle_ticks = (TCP_IDLE_TIMEOUT_MS * TX_TIMER_TICKS_PER_SECOND) / 1000;
    UINT rx_status;

    (void)thread_input;

    /* Create the server socket with a 2048 byte receive window */
    status = nx_tcp_socket_create(&NetXDuoEthIpInstance, &TcpSocket,
                                  "TCP echo socket", NX_IP_NORMAL,
                                  NX_FRAGMENT_OKAY, NX_IP_TIME_TO_LIVE,
                                  2048, NX_NULL, NX_NULL);

    if (status != NX_SUCCESS)
    {
        return;
    }

    /* Listen on the echo port, with a queue of 5 pending clients */
    status = nx_tcp_server_socket_listen(&NetXDuoEthIpInstance,
                                         TCP_ECHO_PORT, &TcpSocket,
                                         5, NX_NULL);

    if (status != NX_SUCCESS)
    {
        return;
    }

    while (1)
    {
        /* Wait for a client to connect */
        if (nx_tcp_server_socket_accept(&TcpSocket,
                                        NX_WAIT_FOREVER) == NX_SUCCESS)
        {
            /* Echo packets until the client leaves or the line is idle */
            while ((rx_status = nx_tcp_socket_receive(&TcpSocket, &packet,
                                                      idle_ticks)) == NX_SUCCESS)
            {
                if (nx_tcp_socket_send(&TcpSocket, packet,
                                       NX_WAIT_FOREVER) != NX_SUCCESS)
                {
                    nx_packet_release(packet);
                }
            }

            safe_printf("[TCP] receive ended: %u\r\n", rx_status);

            status = nx_tcp_socket_disconnect(&TcpSocket, NX_APP_DEFAULT_TIMEOUT);
            safe_printf("[TCP] disconnect: %u\r\n", status);

            status = nx_tcp_server_socket_unaccept(&TcpSocket);
            safe_printf("[TCP] unaccept: %u\r\n", status);

            status = nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance,
                                                   TCP_ECHO_PORT, &TcpSocket);
            safe_printf("[TCP] relisten: %u\r\n", status);
        }
    }
}
/* USER CODE END 1 */
