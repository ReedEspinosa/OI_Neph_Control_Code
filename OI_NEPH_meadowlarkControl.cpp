/************************************************************************
* UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
* Project:			OI NEPH (Reed Espinosa)
* 
* Author:			Jitin Krishnan (jkrishn1@umbc.edu)
* Last Modified:	07/09/2013
*
* File name:		OI_NEPH_meadowlarkControl.cpp
*
* Description:		This file contains source code that will initialize
*					a USB connection to a Meadowlark Optics controller, 
*					send commands and read the status response.
*
* READ ME:			(Testing purpose) Variables to be set before running
*					Ln 43: setPoint
*					Ln 45: channel
*					Ln 47: voltage
*
************************************************************************/
#include <iostream>
#include <windows.h>
#include "usbdrvd.h"
using namespace std;

HANDLE dev1, pipe0, pipe1;
BYTE status [64];

void OpenMeadowLark();				// detect the meadowlark device and open the device and pipes
void CloseMeadowLark();				// close the device and pipes
void SetTemperatureSetPoint(int);	// Sets temperature setpoint for temperature control
int GetTemperatureSetPoint();		// Query current temperature setpoint
double GetCurrentTemperature();		// Query current temperature of temperature controlled LC
void SetVoltage(int, double);		// Sets the modulation volatge on the specified LC channel
int GetVoltage(int);				// Query voltage setting on specified LC channel
int indexOf(char*, char, int);		
void MeadowLark_main();

//main not used; only for testing purposes
void MeadowLark_main()
{
#define  flagsandattrs  0x40000000

double setPoint = 30; // in celcius

int channel = 1; // Channel Number

double voltage = 2.84; //in Volt; 2.35V -> 45 deg, 3.79V -> 135 deg

	OpenMeadowLark();
	
	SetTemperatureSetPoint(setPoint);
	cout<<"Temperature Set Point: " << GetTemperatureSetPoint()<<endl;
	cout<<"Current Temperature: "<<GetCurrentTemperature()<<endl;
	
	SetVoltage(channel, voltage);

	cout<<"\nGetting Voltage: ";
	GetVoltage(channel);

	CloseMeadowLark();


getchar();

}

/************************************************************* 
 * Detect the meadowlark device and open the device and pipes
 *************************************************************/

void OpenMeadowLark(){

GUID  theGUID;
UINT devcnt;

theGUID.Data1 = 0xa22b5b8b;
theGUID.Data2 = 0xc670;
theGUID.Data3 = 0x4198;
theGUID.Data4 [0] = 0x93;
theGUID.Data4 [1] = 0x85;
theGUID.Data4 [2] = 0xaa;
theGUID.Data4 [3] = 0xba;
theGUID.Data4 [4] = 0x9d;
theGUID.Data4 [5] = 0xfc;
theGUID.Data4 [6] = 0x7d;
theGUID.Data4 [7] = 0x2b;

devcnt = USBDRVD_GetDevCount (&theGUID);

if (devcnt == 0)
   {
	cout<<"No Meadowlark Optics USB Devices Present."<<endl;
   }
else
	{
	/* open device and pipes */
	dev1 = USBDRVD_OpenDevice (1, flagsandattrs, &theGUID);
	pipe0 = USBDRVD_PipeOpen (1, 0, flagsandattrs, &theGUID);
	pipe1 = USBDRVD_PipeOpen (1, 1, flagsandattrs, &theGUID);
	}

}


/********************************
 * Close the device and pipes
 ********************************/

void CloseMeadowLark(){
	/* close device and pipes */
	USBDRVD_PipeClose (pipe0);
	USBDRVD_PipeClose (pipe1);
	USBDRVD_CloseDevice (dev1);

}


/***********************************************************************************
 * Function:				SetTemperatureSetPoint
 *
 * Firmware Command:		tsp:t<CR>

 * Arguments:				int temp (temperature in Celcius)
 *
 * Description:				Sets temperature setpoint for temperature control. 
 *							The argument 'temp' reprents the temperature in celcius
 *
 ************************************************************************************/ 

void SetTemperatureSetPoint(int temp){

	char tsp_set_cmd[CMD_SIZE];
	int sp_int = (temp + 273.15) * 16384.0 / 500.0;
	sprintf(tsp_set_cmd, "tsp:%d\r", sp_int);

	UINT i;

	USBDRVD_BulkWrite (dev1, 1, (BYTE*) tsp_set_cmd, indexOf(tsp_set_cmd, '\r', CMD_SIZE) + 1); /* send tsp:t command */
	USBDRVD_BulkRead (dev1, 0, status, sizeof (status)); /* read status response */
	cout<<endl;
	cout<<"Setting Temperature Setpoint... "<<sp_int<<endl;
	for (i = 0; status[i] != 0xd; i++) /* output status until a <CR> is found */
		cout<<status[i];
	cout<<endl;

}

/*****************************************************************
 * Function:				GetTemperatureSetPoint
 * 
 * Firmware Command:		tsp:?<CR>
 *
 * Description:				Query current temperature setpoint
 *
 * Return:					14-bit integer
 *
 *****************************************************************/ 

int GetTemperatureSetPoint(){

	char tsp_cmd[CMD_SIZE];
	sprintf(tsp_cmd, "tsp:?\r");

	UINT i;

	USBDRVD_BulkWrite (dev1, 1, (BYTE*) tsp_cmd, indexOf(tsp_cmd, '\r', CMD_SIZE) + 1); /* send tsp:? command */
	USBDRVD_BulkRead (dev1, 0, status, sizeof (status)); /* read status response */
	cout<<endl;
	/*for (i = 0; status[i] != 0xd; i++) // output status until a <CR> is found
      cout<<status[i];
	cout<<endl;*/
	//getting temperature from the string
	int temp_int = 0;
	sscanf((char*)status, "tsp:%d\r", &temp_int);

	return temp_int;

}

/**********************************************************************************
 * Function:			GetCurrentTemperature
 *
 * Firmware Command:	tmp:?<CR>
 *
 * Description:			Query current temperature of temperature controlled LC
 *
 * Return:				double (temperature in celcius)
 *
 ***********************************************************************************/

double GetCurrentTemperature(){

	char tmp_cmd[CMD_SIZE];
	sprintf(tmp_cmd, "tmp:?\r");

	UINT i;

	// tmp query
	USBDRVD_BulkWrite (dev1, 1, (BYTE*) tmp_cmd, indexOf(tmp_cmd, '\r', CMD_SIZE) + 1); /* send tmp:? command */
	USBDRVD_BulkRead (dev1, 0, status, sizeof (status)); /* read status response */
	cout<<endl;
	/*for (i = 0; status[i] != 0xd; i++) // output status until a <CR> is found 
      cout<<status[i];
	cout<<endl;*/
	//convert integer to temperature
	int temp_int = 0;
	sscanf((char*)status, "tmp:%d\r", &temp_int);
	double temp_c = (temp_int * 500.0 / 65535.0) - 273.15;
	//cout<<temp_c;
	return temp_c;

}

/*************************************************************************************
 * Function:			SetVoltage
 *
 * Arguments:			int channel, int voltageValue
 *
 * Firmware Command:	ld:n,i<CR>
 *
 * Description:			Sets the modulation volatge on the specified LC channel. 
 *						Converts integer i to a square-wave amplitude voltage.
 *						Argument 'channel' is the specified channel and 'voltageValue'
 *						 is the voltage in Volt
 *
 *************************************************************************************/

void SetVoltage(int channel, double voltageValue){

	char ld_set_cmd[CMD_SIZE];

	sprintf(ld_set_cmd, "ld:");

	char charChannel[2];
	sprintf(charChannel, "%d", channel);
	strcat(ld_set_cmd, charChannel);
	strcat(ld_set_cmd, ",");
	
	char  vStr [10];
	sprintf(vStr, "%.0f\r", (voltageValue * 6553.5));	
	strcat(ld_set_cmd, vStr);


	UINT i;

	// ld set
	USBDRVD_BulkWrite (dev1, 1, (BYTE*) ld_set_cmd, indexOf(ld_set_cmd, '\r', CMD_SIZE) + 1); // send tsp:t command 
	USBDRVD_BulkRead (dev1, 0, status, sizeof (status)); // read status response 
	cout<<endl;
	cout<<"\nSetting Voltage... "<<vStr<<endl;
	cout<<ld_set_cmd<<endl;
	for (i = 0; status[i] != 0xd; i++) // output status until a <CR> is found 
      cout<<status[i];
	cout<<endl;

}

/**********************************************************************************
 * Function:			GetVoltage
 *
 * Arguments:			int channel
 *
 * Firmware Command:	ld:n,?<CR>
 *
 * Description:			Query voltage setting on channel n.
 *						Argument 'channel' is the specified channel and
 *						'voltageValue' is the voltage in Volt
 * Return:				16-bit integer
 *
 ************************************************************************************/

int GetVoltage(int channel){

	char ld_cmd[CMD_SIZE];
	sprintf(ld_cmd, "ld:");

	char charChannel[2];
	sprintf(charChannel, "%d", channel);
	strcat(ld_cmd, charChannel);
	strcat(ld_cmd, ",?\r");

	UINT i;

	
	USBDRVD_BulkWrite (dev1, 1, (BYTE*) ld_cmd, indexOf(ld_cmd, '\r', CMD_SIZE) + 1); // send tsp:t command 
	USBDRVD_BulkRead (dev1, 0, status, sizeof (status)); // read status response 
	cout<<endl;
	for (i = 0; status[i] != 0xd; i++) // output status until a <CR> is found 
      cout<<status[i];
	cout<<endl;

	return 0;

}

/*
 * Function: indexOf
 * Source: PI-NEPH Control Code - instrument.cpp
 *
 */

int indexOf(char* str, char input, int maxSize)
{
	for(int i = 0; i < maxSize; i++)
	{
		if(str[i] == input)
		{
			return i;
		}	
	}
	
	return -1;
}