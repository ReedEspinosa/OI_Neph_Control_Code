/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	07/12/2014
 *
 * File name:		OI_Neph_Serial_Stream.cpp
 *
 * Description:		Serial streaming from the port (ex: COM6) and
 *					writes "1" to the stream every 1 seconds
 * 		
 *
 ************************************************************************/

#include <string.h>
#include <iostream>
#include <afx.h>
#include <ctime>
#include <conio.h>
#include <time.h>
#include <fstream>
using namespace std;

////////////MODIFIABLE/////////////////
const CString port = "COM6";					// Port to be streamed (used only for testing)
////////////MODIFIABLE/////////////////


HANDLE hPort;									// Global port variable
bool portClosed = false;						// Port is open [comes useful when using thread; 
												// refer ReadTask_Main and closePort()]
void closePort();								// Closing the port 

int Serial_ReadWriteByte(CString, char*);		// Read/Write from/to the specified port
//char* timeTextFile(char*, char*);				// Returns a char* named according to the current time, file type, and streaming instrument

extern char* timeTextFile(char*, char*);
extern bool charContains(char*,char*,int,int);	// Find if an array sequence is present in another
extern bool system_shutdown();
extern bool shutdown;
extern bool laser_off();

//MAIN IS USED FOR TESTING PURPOSES ONLY
int serial_main(){

		//cout<<dt<<endl;
		//freopen(dt,"w",stdout);
		cout<<Serial_ReadWriteByte(port, timeTextFile("ArduinoStreamTest", ".txt"))<<endl;

	getchar();
	return 0;

}

/****************************************************************************************** 
 * Function:	Serial_ReadWriteByte
 *
 * Arguments:	CString: Specifying which port to read from
 *				Char * : The name of the text file to write to
 *
 * Description: The argument is a string that describes the port. Ex: "COM3". 
 *				The funnction reads information from the serial port and writes
 *				"1" to it every 5 seconds
 *
 * Return:		integer value; 0x100 if there is any error; -99 if no errors
 * 
 *******************************************************************************************/

int Serial_ReadWriteByte(CString PortSpecifier, char * dt)
{
	portClosed = false;
	fstream pFile;
	pFile.open(dt, std::ofstream::out | std::ofstream::app);

	clock_t init_time = clock();
	DCB dcb;
	int retVal = -99;
	DWORD dwBytesTransferred,byteswritten;
	DWORD dwCommModemStatus;
	hPort = CreateFile(
					PortSpecifier,
					GENERIC_READ | GENERIC_WRITE,
					0,
					NULL,
					OPEN_EXISTING,
					FILE_ATTRIBUTE_NORMAL,
					NULL
				);

	if (!GetCommState(hPort,&dcb)){
		cout<<"ENV ARDUINO ERROR: State not sget "<<PortSpecifier<<endl;
		return 0x100;
	}

	dcb.BaudRate = CBR_9600; //9600 Baud
	dcb.ByteSize = 8; //8 data bits
	dcb.Parity = NOPARITY; //no parity
	dcb.StopBits = ONESTOPBIT; //1 stop
	//dcb.fDtrControl = DTR_CONTROL_DISABLE; // disable DTR to avoid reset
	//dcb.fDtrControl = DTR_CONTROL_ENABLE;
	if (!SetCommState(hPort,&dcb)){
		cout<<"ENV ARDUINO ERROR: State not set "<<PortSpecifier<<endl;
		return 0x100;
	}

	SetCommMask (hPort, EV_RXCHAR | EV_ERR); //receive character event

	//Time Outs
	COMMTIMEOUTS timeouts={0};
	timeouts.ReadIntervalTimeout=40;
	timeouts.ReadTotalTimeoutConstant=40;
	timeouts.ReadTotalTimeoutMultiplier=10;
	timeouts.WriteTotalTimeoutConstant=50;
	timeouts.WriteTotalTimeoutMultiplier=10;
	if(!SetCommTimeouts(hPort, &timeouts)){
		cout<<"ENV ARDUINO error occureed"<<endl;
		return 0x100;
	}

	pFile.close();
	int j = 0;
	char buf[200];
	memset(buf, NULL, 200);
	while(buf[0] != 0x03){
		pFile.open(dt, std::ofstream::out | std::ofstream::app);
		//while (j<2){
		if(_kbhit()){
			char c = getch();
			if(c== 'S' || c == 's') break;
		}

		FlushFileBuffers(hPort);
		memset(buf, NULL, 200);
		WaitCommEvent (hPort, &dwCommModemStatus, 0); //wait for character
		if (dwCommModemStatus & EV_RXCHAR){
			//ReadFile (hPort, &Byte, 2, &dwBytesTransferred, 0); //read 1
			dwBytesTransferred = 1;

			clock_t current_time = clock();
			
			if(current_time - init_time > 1000){
				// WRITING TO ARDUINO
				WriteFile(hPort,"1",2,&byteswritten,NULL); //"123\r",4
				//cout<<"Sending 1 to "<<PortSpecifier<<endl;
				init_time = current_time;
			}

			// READING FROM ARDUINO
			ReadFile (hPort, &buf, sizeof(buf), &dwBytesTransferred, 0);
			int i=0;		
			for(int i=0; i<sizeof(buf); i++){
				if((int(buf[i]) < 122 && int(buf[i]) > 31) || buf[i] == 10){
					//cout<<buf[i]; // << " : " << int(buf[i]) <<endl;
					pFile<<buf[i];
				}
			}
			//cout<<endl;

			char shutdown_command[] = "sys_stat,3";
			if(charContains(buf, shutdown_command, sizeof(buf), sizeof(shutdown_command))){
				cout<<"ENV ARDUINO: sys_stat,3: Shutdown = true"<<endl;
				shutdown = true;
				//Sleep(2000);
			}


		}
		else if (dwCommModemStatus & EV_ERR)
			retVal = 0x101;

		j++;
		pFile.close();
	}

	pFile.close();
	CloseHandle(hPort);
	portClosed = true;

	return retVal;
} 
/****************************************************************************************** 
 * Function:	closePort
 *
 * Arguments:	NONE
 *
 * Description: Function to close the port
 *
 * Return:		NONE
 * 
 *******************************************************************************************/

void closePort(){
	if(!portClosed) CloseHandle(hPort);
}