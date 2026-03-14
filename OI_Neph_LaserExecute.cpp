/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	04/24/2014
 *
 * File name:		OI_Neph_LaserExecute.cpp
 *
 * Description:		Laser Read/Write given a file to write and the command.
 *					Returns the result 		
 * 
 ************************************************************************/

#include <string.h>
#include <iostream>
#include <stdio.h>
#include <afx.h>
#include <ctime>
#include <conio.h>
#include <time.h>
#include <fstream>
#include <string>
#include "OI_Neph_Header.h"
using namespace std;

// INTERNAL METHODS
string Command_Laser(CString, char*, string);	// Read/Write from/to the specified port

/****************************************************************************************** 
 * Function:	Command_Laser
 *
 * Arguments:	CString: Specifying which port to read from
 *				Char * : The name of the text file to write to
 *				string : laser command
 *
 * Description: sending commands to laser and receiving the results
 *
 * Return:		bool; false if problems are present with the port
 * 
 *******************************************************************************************/

string Command_Laser(CString PortSpecifier, char * dt, string command)
{
		string ret = "ERROR";
		// IF THE COMMAND IS TO TURN LASER ON; IF MODE AND CURRENT ARE NOT SET, SET THEM TO DEFAULT VALUES
		string temp = command.substr(0,2);
		if(temp.compare("ON")==0 ){
			cout<<"TURNING ON LASER in low power"<<endl;

			cout<<"Setting mode to 1"<<endl;
			Command_Laser(PortSpecifier, dt, "MODE:RMT 1\r");

			cout<<"Setting Diode current: "<<CURRENT_LOW<<endl;
			Command_Laser(PortSpecifier, dt,  CURRENT_LOW);
		}
	
		// SEND/RECEIVE FROM LASER 
		fstream pFile;
		pFile.open(dt, std::ofstream::out | std::ofstream::app);

		DCB dcb;
		int retVal = -99;
		DWORD dwBytesTransferred,byteswritten;
		DWORD dwCommModemStatus;
		//CloseHandle(lPort);
		HANDLE lPort = CreateFile(
						PortSpecifier,
						GENERIC_READ | GENERIC_WRITE,
						0,
						NULL,
						OPEN_EXISTING,
						FILE_ATTRIBUTE_NORMAL,
						NULL
					);

		if (!GetCommState(lPort,&dcb)){
			cout<<"GET-ERROR-Laser port: State not sget; "<<command<<endl;
			return ret;
		}

		dcb.BaudRate = CBR_9600; //9600 Baud
		dcb.ByteSize = 8; //8 data bits
		dcb.Parity = NOPARITY; //no parity
		dcb.StopBits = ONESTOPBIT; //1 stop
		//dcb.fDtrControl = DTR_CONTROL_DISABLE; // disable DTR to avoid reset
		//dcb.fDtrControl = DTR_CONTROL_ENABLE;
		if (!SetCommState(lPort,&dcb)){
			cout<<"SET-ERROR-Laser port: State not set; "<<command<<endl;
			return ret;
		}

		SetCommMask (lPort, EV_RXCHAR | EV_ERR); //receive character event

		//Time Outs
		COMMTIMEOUTS timeouts={0};
		timeouts.ReadIntervalTimeout=40;
		timeouts.ReadTotalTimeoutConstant=40;
		timeouts.ReadTotalTimeoutMultiplier=10;
		timeouts.WriteTotalTimeoutConstant=50;
		timeouts.WriteTotalTimeoutMultiplier=10;
		if(!SetCommTimeouts(lPort, &timeouts)){
			cout<<"TIME OUT ERROR-Laser port error occureed; "<<command<<endl;
			return ret;
		}
		//cout << "past timeout defs." << endl;
		pFile.close();
		char buf[200];
		memset(buf, NULL, 200);
		pFile.open(dt, std::ofstream::out | std::ofstream::app);
		FlushFileBuffers(lPort);
		memset(buf, NULL, 200);
		dwBytesTransferred = 1;

		// WRITING TO LASER
		WriteFile(lPort,command.c_str(),command.length(),&byteswritten,NULL);
		
		// READING FROM LASER
		ReadFile (lPort, &buf, sizeof(buf), &dwBytesTransferred, 0);
		//cout << endl << "just read from laser"<<endl;	
		int i=0;	
		ret = "";
		for(int i=0; i<sizeof(buf); i++){
			if((int(buf[i]) < 122 && int(buf[i]) > 31)){ // || (buf[i] == 10 && i!=sizeof(buf)-1)){
				ret += buf[i];
				pFile<<buf[i];
			}
		}

		pFile.close();
		CloseHandle(lPort);
		return ret;
	
} 
