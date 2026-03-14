/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	04/24/2014
 *
 * File name:		OI_Neph_Galv_Thread.cpp
 *
 * Description:		The laser is turned ON and once the beam is present,
 *					the arduino is asked to scan for the beam, and the laser 
 *					power is adjusted accordingly.
 *
 * README:			
 * 			
 ************************************************************************/

#include <string.h>
#include <iostream>
#include <afx.h>
#include <ctime>
#include <conio.h>
#include <time.h>
#include <fstream>
#include <time.h>
#include <stdlib.h>
#include <string>
#include <stdio.h>
#include <vector>
#include <sstream>
#include "OI_Neph_Header.h"
using namespace std;


// GALVANOMETER ARDUINO GLOBAL VARIABLES
HANDLE GalvhPort;									// Global port variable
bool GalvportClosed = false;						// Port is open [comes useful when using thread; 
												// refer ReadTask_Main and closePort()]
bool ready_to_acquire = false;

bool Galv_Serial_ReadWriteByte(CString, char*, string);		// Read/Write from/to the specified port 
int Galvanometer_Stream(CString, char*);

//Commom Functions
extern char* timeTextFile(char*, char*);		// Returns a char* named according to the current time, file type, and streaming instrument
extern bool charContains(char*,char*,int,int);	// Find if an array sequence is present in another

//Laser
extern string LaserControl(CString, char*, string);					// Read/Write from/to the specified port

//CREATE FOLDERS
extern string createFolders();
extern string getRunFName();
extern string getTextFName();
extern string getImgFName();

//LABJACK
extern void LJSetPin(int, int);
extern int LJGetPin(int pin);
double LJGetAnalogPin(int);
extern int FiO5;
extern int FiO7;
extern double FiO2;
extern int LJStreamFlag;

//GLOBAL VARIABLE FROM MAIN
extern int scan_mode;
extern float exposure_time;
extern bool Galv_Ready;

//HANDLE GalvThreads[1] = {NULL};
//DWORD GalvThreadIds[1] = {0};

/****************************************************************************************** 
 * Function:	Galv_Serial_ReadWriteByte
 *
 * Arguments:	CString: Specifying which port to read from
 *				Char * : The name of the text file to write to
 *				string : laser command to set the current
 *
 * Description: 1. Turn ON the lase 2. Check STB 3. Start laser status thread 
 *				4. Send "2" (SCAN) to the arduino 5. Do appropriate steps depening on the result
 *
 * Return:		bool; True: No errors; False: Errors are present with setting the ports
 * 
 *******************************************************************************************/

bool Galv_Serial_ReadWriteByte(CString PortSpecifier, char * dt, string current)
{
	
	while(true){
		// 1. Send FiO6 to high -- if lj in use do similar ; AddRequest (lngHandle, LJ_ioPUT_DIGITAL_BIT, 6, 1, 0, 0);
		while(scan_mode == 1){
			// 1. Send FiO6 to high -- if lj in use do similar ; AddRequest (lngHandle, LJ_ioPUT_DIGITAL_BIT, 6, 1, 0, 0);
			LJSetPin(6, 1);
		

			// 2. Wait till FiO5 is high then turn laser on low
			
			FiO5 = LJGetPin(5);
			while(FiO5 == 0){
				Sleep(10);
				FiO5 = LJGetPin(5);
			}
			
			//TURNING THE LASER ON
			string fileN = getTextFName() +"/LaserInitialize";
			char* laserFile = timeTextFile((char *)fileN.c_str(), ".txt");
			cout << "STARTING LASER...: "<<LaserControl(LASER_PORT, laserFile, "ON\r")<<endl;

			// 3. Wait till FiO7 turn high then turn laser to high (check FiOX is above a given voltage)
			FiO7 = LJGetPin(7);
			while(FiO7 == 0 && FiO5 != 0) {
				//cout << "waiting for FIO7 to go high"<<endl;
				Sleep(10);
				FiO7 = LJGetPin(7);
				FiO5 = LJGetPin(5);
			}
			if(FiO5==0) break;

			cout<<"Setting Diode current to task file current"<<endl;
			string fileM = getTextFName() +"/Galv_LaserStream";
			LaserControl(LASER_PORT, timeTextFile((char *)fileM.c_str(), ".txt"), current);
			FiO2 =  LJGetAnalogPin(2);
			ready_to_acquire = true;

			// 5. (ask reed) check FiO5,7 turning low then turn the laser off (FiO6 to low)
			
			//Old version
			/*while( ((FiO5 == 1) && (FiO7 == 1) && (FiO2 > 0 ))){
				Sleep(10);
				if(LJStreamFlag == 0){
					FiO5 =  LJGetPin(5);
					FiO7 =  LJGetPin(7);
					FiO2 =  LJGetAnalogPin(2);
				}
			}*/
			/////////////////////////////////////////// New Version
			bool broken = false;
		
			// While Tracking
		while( (FiO5 == 1) && (!broken)){
			
				if(LJStreamFlag == 0){
					FiO5 =  LJGetPin(5);
					FiO7 =  LJGetPin(7);
					FiO2 =  LJGetAnalogPin(2);
				}
				clock_t init_time = clock();
				bool low = false;
				while(((FiO7 == 0) || (FiO2 < FiO2_theshold)) && (!broken) ){
					if(!low)
						cout << "LASER ON LOW: "<<LaserControl(LASER_PORT, laserFile, CURRENT_LOW)<<endl;
					low = true;
					ready_to_acquire = false;
					if(LJStreamFlag == 0){
						FiO5 =  LJGetPin(5);
						FiO7 =  LJGetPin(7);
						FiO2 =  LJGetAnalogPin(2);
					}
					clock_t current_time = clock();
					if ((current_time - init_time)  > 5000) broken = true;
				}
				if (low && (!broken)) {
					cout<<"Setting Diode current to task file current"<<endl;
					LaserControl(LASER_PORT, timeTextFile((char *)fileM.c_str(), ".txt"), current);
					ready_to_acquire = true;
				}
				Sleep(10);
				
			}
			//////////////////////////////////////////////////////////////////
			
			 cout<<"LASER TURNING OFF! "<<LaserControl(LASER_PORT, laserFile, "OFF\r")<<endl;
			 ready_to_acquire = false;
			 
			while(LJStreamFlag == 1) Sleep(10);
			
			LJSetPin(6, 0);
			Sleep(((exposure_time*1000) + 4000));
		} // end of while scanning

	}
	// add easy user input method to disable scanning

	//CloseHandle(GalvhPort);
	//GalvportClosed = true;

	return true;
} 


int Galvanometer_Stream(CString PortSpecifier, char * dt)
{
	
	fstream pFile;
	pFile.open(dt, std::ofstream::out | std::ofstream::app);

	DCB dcb;
	int retVal = -99;
	DWORD dwBytesTransferred,byteswritten;
	DWORD dwCommModemStatus;
	GalvhPort = CreateFile(
					PortSpecifier,
					GENERIC_READ | GENERIC_WRITE,
					0,
					NULL,
					OPEN_EXISTING,
					FILE_ATTRIBUTE_NORMAL,
					NULL
				);

	if (!GetCommState(GalvhPort,&dcb)){
		cout<<"GALV ARDUINO ERROR: State not sget "<<PortSpecifier<<endl;
		return 0x100;
	}

	dcb.BaudRate = CBR_9600; //9600 Baud
	dcb.ByteSize = 8; //8 data bits
	dcb.Parity = NOPARITY; //no parity
	dcb.StopBits = ONESTOPBIT; //1 stop
	//dcb.fDtrControl = DTR_CONTROL_DISABLE; // disable DTR to avoid reset
	//dcb.fDtrControl = DTR_CONTROL_ENABLE;
	if (!SetCommState(GalvhPort,&dcb)){
		cout<<"GALV ARDUINO ERROR: State not set "<<PortSpecifier<<endl;
		return 0x100;
	}

	SetCommMask (GalvhPort, EV_RXCHAR | EV_ERR); //receive character event

	//Time Outs
	COMMTIMEOUTS timeouts={0};
	timeouts.ReadIntervalTimeout=40;
	timeouts.ReadTotalTimeoutConstant=40;
	timeouts.ReadTotalTimeoutMultiplier=10;
	timeouts.WriteTotalTimeoutConstant=50;
	timeouts.WriteTotalTimeoutMultiplier=10;
	if(!SetCommTimeouts(GalvhPort, &timeouts)){
		cout<<"GALV ARDUINO error occureed"<<endl;
		return 0x100;
	}

	pFile.close();
	
	char buf[200];
	memset(buf, NULL, 200);
	while( (buf[0] != 0x03)   && Galv_Ready ){
		pFile.open(dt, std::ofstream::out | std::ofstream::app);
	
		FlushFileBuffers(GalvhPort);
		memset(buf, NULL, 200);
		WaitCommEvent (GalvhPort, &dwCommModemStatus, 0); //wait for character
		if (dwCommModemStatus & EV_RXCHAR){
			//ReadFile (GalvhPort, &Byte, 2, &dwBytesTransferred, 0); //read 1
			dwBytesTransferred = 1;

			// READING FROM ARDUINO
			ReadFile (GalvhPort, &buf, sizeof(buf), &dwBytesTransferred, 0);
			int i=0;		
			for(int i=0; i<sizeof(buf); i++){
				if((int(buf[i]) < 122 && int(buf[i]) > 31) || buf[i] == 10){
					//cout<<buf[i]; // << " : " << int(buf[i]) <<endl;
					pFile<<buf[i];
				}
			}
	
		}
		else if (dwCommModemStatus & EV_ERR)
			retVal = 0x101;

		pFile.close();
	}

	pFile.close();
	CloseHandle(GalvhPort);

	return retVal;
} 