/*******************************************************************************
** Copyright 2025-present HMS Industrial Networks AB.
** Licensed under the MIT License.
********************************************************************************
** File Description:
** Source file containing the main loop, a basic user interface,
** as well as basic timer and serial port handling.
********************************************************************************
*/

/*
** For "timeGetTime()"
*/
#pragma comment( lib, "Winmm.lib" )

#include "windows.h"
#include "stdio.h"
#include "conio.h"

#include "abcc.h"
#include "abcc_log.h"
#include "abcc_hardware_abstraction.h"
#include "abcc_types.h"
#include "abcc_api.h"
#include "abcc_api_network_settings.h"
#include "example_application/implemented_callback_functions.h"

extern void TP_Shutdown( void );
extern void TP_vSetPathId( UINT32 lValue );

/*------------------------------------------------------------------------------
** RunUi()
** This function handles the user interface.
** Returns TRUE is the user have pressed the Q key.
**------------------------------------------------------------------------------
** Inputs:
**    -
**
** Outputs:
**    Returns:    - TRUE if user have pressed the "Q" key.
**
** Usage:
**    fQuit = RunUi();
**------------------------------------------------------------------------------
*/
BOOL8 RunUi( void )
{
   static char   abUserInput;
   BOOL8         fKbInput = FALSE;

   if( _kbhit() )
   {
      abUserInput = (char)_getch();
      fKbInput = TRUE;

      if( ( abUserInput == 'q' ) ||
          ( abUserInput == 'Q' ) )
      {
         /*
         ** Q is for quit.
         */
         return( TRUE );
      }
   }
   return( FALSE );
} /* End of RunUi() */

/*------------------------------------------------------------------------------
** SetNetworkAddress()
** Provides node address or, for Ethernet based modules, the
** last byte of the IP address to the API. The values are requested from the
** application by APPL_CbfGetNodeAddress().
**------------------------------------------------------------------------------
** Arguments:
**    None
**
** Returns:
**    None
**------------------------------------------------------------------------------
*/
static void SetNetworkAddress( void )
{
   UINT16 iAddress;

   if( APPL_CbfGetNodeAddress( &iAddress ) )
   {
      ABCC_API_SetAddress( iAddress );
      ABCC_LOG_INFO( "Node address value provided to API: %d\n", iAddress );
   }
}

/*------------------------------------------------------------------------------
** SetBaudrate()
** Provides the baud rate to the API. The value is requested from the
** application by APPL_CbfGetBaudrate().
**------------------------------------------------------------------------------
** Arguments:
**    fSetBaudRate - TRUE: request and provide the baud rate
**
** Returns:
**    None
**------------------------------------------------------------------------------
*/
static void SetBaudrate( void )
{
   UINT8 bBaudrate;

   if( APPL_CbfGetBaudrate( &bBaudrate ) )
   {
      ABCC_API_SetBaudrate( bBaudrate );
      ABCC_LOG_INFO( "Bit rate value provided to API: %d\n", bBaudrate );
   }
}

/*------------------------------------------------------------------------------
** ABCC_API_CbfUserInit()
** Place to take action based on ABCC module network type and firmware version.
** Provides the network settings to the API (only for module types where they
** apply) and calls ABCC_API_UserInitComplete() to indicate to the abcc-api to
** continue. The API writes the settings to the module afterwards.
**------------------------------------------------------------------------------
*/
void ABCC_API_CbfUserInit( ABCC_API_NetworkType iNetworkType, ABCC_API_FwVersionType iFirmwareVersion )
{
   switch( iNetworkType )
   {
   case ABP_NW_TYPE_DEV:
   case ABP_NW_TYPE_COP:
   case ABP_NW_TYPE_CCL:
      /* Node address and baud rate */
      SetNetworkAddress();
      SetBaudrate();
      break;

   case ABP_NW_TYPE_PDPV0:
   case ABP_NW_TYPE_PDPV1:
   case ABP_NW_TYPE_CNT:
   case ABP_NW_TYPE_CFN:
   case ABP_NW_TYPE_CPN:
   case ABP_NW_TYPE_ECT:
   case ABP_NW_TYPE_EPL:
      /* Node address only */
      SetNetworkAddress();
      break;

#if ABCC_API_IP_BY_SWITCH_ENABLED
   case ABP_NW_TYPE_EIP_1P:
   case ABP_NW_TYPE_EIP_2P:
   case ABP_NW_TYPE_EIP_2P_BB:
   case ABP_NW_TYPE_EIP_2P_BB_IIOT:
   case ABP_NW_TYPE_ETN_1P:
   case ABP_NW_TYPE_ETN_2P:
      /*
      ** Last byte of the IP address (upper 3 bytes are fixed). The API only
      ** writes it for values 1..254.
      ** Note: PROFINET modules are deliberately not listed. HMS recommends not
      ** to set the IP address in state SETUP for them (Setting IP address in 
      ** setup state will cause PROFINET conformance test issues).
      */
      SetNetworkAddress();
      break;
#endif

   default:
      /* Nothing to provide for other module types. */
      break;
   }

   ABCC_API_UserInitComplete();
   return;
}

/*------------------------------------------------------------------------------
** printReadableTime()
** Formats time from milliseconds to hours, minutes, seconds, milliseconds and
** prints it.
**------------------------------------------------------------------------------
*/
void printReadableTime( DWORD ms ) {
    uint32_t hours = ms / 3600000;  // 1 hour = 3600000 ms
    ms %= 3600000;
    uint32_t minutes = ms / 60000;  // 1 min = 60000 ms
    ms %= 60000;
    uint32_t seconds = ms / 1000;   // 1 sec = 1000 ms
    uint32_t milliseconds = ms % 1000;

    printf("%02uh %02um %02u.%03us", hours, minutes, seconds, milliseconds);
}

/*------------------------------------------------------------------------------
** main()
** Initializes the driver and runs the main loop.
**------------------------------------------------------------------------------
*/
int main( void )
{
   /*
   ** Note: Make sure the ABCC reset signal is kept low by the platform specific
   ** initialization to keep the ABCC module in reset until the driver releases
   ** it.
   */

   BOOL8          fQuit = FALSE;
   ABCC_ErrorCodeType eErrorCode = ABCC_EC_NO_ERROR;
   const UINT16   iSleepTimeMS = 10;
   DWORD          lThen, lNow, lDiff;

#if( _DEBUG )
   /*
   ** Set a hard-coded Path ID if this is a debug build. In those cases we
   ** probably want to use the same, and already known, Path ID for every run.
   ** Since possible Path IDs start at '1' the value '0' means "let the user
   ** select the path".
   **
   ** For more information about Microsoft's predefined macros see
   ** https://docs.microsoft.com/en-us/cpp/preprocessor/predefined-macros
   */
   TP_vSetPathId( 0 );
#endif


   printf( "-------------------------------------------------\n" );
   printf( "Program started at: " );
   printReadableTime( timeGetTime() );
   printf( "\n" );
   printf( "-------------------------------------------------\n" );
   printf( "HMS Networks\n" );
   printf( "Anybus CompactCom Starter Kit\n" );
   printf( "Windows example port\n\n" );
   printf( "Press 'Q' to quit.\n\n" );

   /*
   ** Function to initialize CompactCom-related systems.
   ** Note: This function in not required to call unless
   ** ABCC_HAL_HwInit() contain anything.
   */
   if( ABCC_API_Init() != ABCC_EC_NO_ERROR )
   {
      return( 0 );
   }

   lThen = timeGetTime();



   while( !fQuit  )
   {
      /*
      ** Primary function start and drive the abcc-api.
      */
      eErrorCode = ABCC_API_Run();
      /*
      ** Handle potential error codes returned from the abcc-api here.
      */
      if( eErrorCode != ABCC_EC_NO_ERROR )
      {
         printf( "ABCC_API_Run() returned status code: %d\n", eErrorCode );
         fQuit = TRUE;
      }
      else
      {
         fQuit = RunUi();
      }

      lNow = timeGetTime();
      lDiff = lNow - lThen;
      if( lDiff > 0 )
      {
         /*
         ** Truncate intervals to 65535ms because 'ABCC_API_RunTimerSystem()'
         ** takes a UINT16.
         */
         if( lDiff > (UINT16)0xFFFF )
         {
            lDiff = (UINT16)0xFFFF;
         }

         /*
         ** Provide the abcc-api with a time base. Required for timers to function.
         */
         ABCC_API_RunTimerSystem( (UINT16)lDiff );
         lThen = lNow;
      }

      if( iSleepTimeMS > 0 )
      {
         Sleep( iSleepTimeMS );
      }
   }

   /*
   ** Shut down the abcc-api and the CompactCom.
   */
   ABCC_API_Shutdown();

   TP_Shutdown();

   if( eErrorCode != ABCC_EC_NO_ERROR )
   {
      printf( "Press any key to quit.\n" );
      while( !_kbhit() )
      {
         Sleep( 100 );
      }
   }

   return ( 0 );

} /* End of main() */
