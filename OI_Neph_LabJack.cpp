/************************************************************************** 
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:				OI NEPH (Reed Espinosa)
 * 
 * Originial Author:	support@labjack.com
 *
 * Last Modified:		07/10/2014
 * Author:				Jitin Krishnan (jkrishn1@umbc.edu)
 *
 * File name:			OI_Neph_Labjack.cpp
 *
 * Description:			Labjack Streaming (Actual streaming code is not currently in use)
 *
 * READ ME:				
 *
 **************************************************************************/

#include <iostream>
#include <fstream>
#include <stdio.h>
#include <conio.h>
#include <windows.h>
#include <time.h>
#include <string>
#include "c:\program files\labjack\drivers\LabJackUD.h"
#include "LJUD_DynamicLinking.h"
#include "OI_Neph_Header.h"

using namespace std;

//GLOBAL VARIABLES
LJ_HANDLE LJHandle = 0;
string HeatData = "";
const char*CH_NAME[] = {"FiO0","FiO1","FiO2","FiO3","FiO4","FiO5","FiO6","FiO7","FiO8","FiO9","FiO10","FiO11","FiO12","FiO13","FiO14","FiO15"};
int LJ_in_use = 0;
int LJStreamFlag = 0;
int FiO5 = 0;
int FiO7 = 0;
double FiO2 = 0.0; 

// LABJACK FUNCTIONS
void LoadLabJackUD (void);
//void configureLJStream(LJ_HANDLE, int, int, bool*);
void ErrorHandler (LJ_ERROR, long, long);
char* timeTextFile(char*, char*);				// Returns a char* named according to the current time, file type, and streaming instrument
int LabJack_Stream();
extern char* timeTextFile(char*, char*);
void LJInitialize();
void LJHeaterData();
void LJSetPin(int, int);
int LJGetPin(int);
double LJGetAnalogPin(int);

//FOLDERS - GET THE PATH NAME TO STORE DATA
extern string getTextFName();
extern string intToString(int);
extern string doubleToString(double);

extern string lj_camera_name;
extern float exposure_time;

//Start of LoadLabJackUD function.
//This is the function used to dynamically load the DLL.
void LoadLabJackUD (void)
{
    //Now try and load the DLL.
    if (hDLLInstance = LoadLibrary("labjackud.dll"))
    {  
        //If successfully loaded, get the address of the functions.
        m_pListAll = (tListAll)::GetProcAddress(hDLLInstance,"ListAll");
        m_pOpenLabJack = (tOpenLabJack)::GetProcAddress(hDLLInstance,"OpenLabJack");
        m_pAddRequest = (tAddRequest)::GetProcAddress(hDLLInstance,"AddRequest");
        m_pGo = (tGo)::GetProcAddress(hDLLInstance,"Go");
        m_pGoOne = (tGoOne)::GetProcAddress(hDLLInstance,"GoOne");
        m_peGet = (teGet)::GetProcAddress(hDLLInstance,"eGet");
        m_pePut = (tePut)::GetProcAddress(hDLLInstance,"ePut");
        m_pGetResult = (tGetResult)::GetProcAddress(hDLLInstance,"GetResult");
        m_pGetFirstResult = (tGetFirstResult)::GetProcAddress(hDLLInstance,"GetFirstResult");
        m_pGetNextResult = (tGetNextResult)::GetProcAddress(hDLLInstance,"GetNextResult");
        m_peAIN = (teAIN)::GetProcAddress(hDLLInstance,"eAIN");
        m_peDAC = (teDAC)::GetProcAddress(hDLLInstance,"eDAC");
        m_peDI = (teDI)::GetProcAddress(hDLLInstance,"eDI");
        m_peDO = (teDO)::GetProcAddress(hDLLInstance,"eDO");
        m_peAddGoGet = (teAddGoGet)::GetProcAddress(hDLLInstance,"eAddGoGet");
        m_peTCConfig = (teTCConfig)::GetProcAddress(hDLLInstance,"eTCConfig");
        m_peTCValues = (teTCValues)::GetProcAddress(hDLLInstance,"eTCValues");
        m_pResetLabJack = (tResetLabJack)::GetProcAddress(hDLLInstance,"ResetLabJack");
        m_pDoubleToStringAddress = (tDoubleToStringAddress)::GetProcAddress(hDLLInstance,"DoubleToStringAddress");
        m_pStringToDoubleAddress = (tStringToDoubleAddress)::GetProcAddress(hDLLInstance,"StringToDoubleAddress");
        m_pStringToConstant = (tStringToConstant)::GetProcAddress(hDLLInstance,"StringToConstant");
        m_pErrorToString = (tErrorToString)::GetProcAddress(hDLLInstance,"ErrorToString");
        m_pGetDriverVersion = (tGetDriverVersion)::GetProcAddress(hDLLInstance,"GetDriverVersion");
        m_pTCVoltsToTemp = (tTCVoltsToTemp)::GetProcAddress(hDLLInstance,"TCVoltsToTemp");
    }
    else
    {
        printf("\nFailed to load DLL\n");
        getchar();
        exit(0);
    }
     // m_pOpenLabJack now holds a pointer to the OpenLabJack function.  The compiler
     // automatically recognizes m_pOpenLabJack as a pointer to a function and
     // calls the function with the parameters given.  If we created another
     // variable of type tOpenLabJack and simply put "pNewVar = m_pOpenLabJack",
     // then the compiler might not know to call the function.
}
//End of LoadLabJackUD function.

//This is our simple error handling function that is called after every UD
//function call.  This function displays the errorcode and string description
//of the error.  It also has a line number input that can be used with the
//macro __LINE__ to display the line number in source code that called the
//error handler.  It also has an iteration input is useful when processing
//results in a loop (getfirst/getnext).
void ErrorHandler (LJ_ERROR lngErrorcode, long lngLineNumber, long lngIteration)
{
	char err[255];

	if (lngErrorcode != LJE_NOERROR)
	{	
		m_pErrorToString(lngErrorcode,err);
		printf("Error number = %d\n",lngErrorcode);
		printf("Error string = %s\n",err);
		printf("Source line number = %d\n",lngLineNumber);
		printf("Iteration = %d\n\n",lngIteration);
		if(lngErrorcode > LJE_MIN_GROUP_ERROR)
		{
			//Quit if this is a group error.
			getchar();
			exit(0);
		}
   }
}

/****************************************
 * FUNCTION: LJInitalize
 * 
 * DESCRIPTION: Initializes Lab jack;
	drivers, handle,load the dll, and does a configuration reset 
 *
 ****************************************/
void LJInitialize(){

	double dblDriverVersion;
	LJ_ERROR lngErrorcode;

	//Load the DLL.
    LoadLabJackUD();
    
    //Read and display the UD version.
	dblDriverVersion = m_pGetDriverVersion();
	printf("LABJACK: UD Driver Version = %.3f\n\n",dblDriverVersion);
	
    //Open the first found LabJack U3.
	lngErrorcode = m_pOpenLabJack (LJ_dtU3, LJ_ctUSB, "1", 1, &LJHandle);
	ErrorHandler(lngErrorcode, __LINE__, 0);

	lngErrorcode = m_pePut (LJHandle, LJ_ioPIN_CONFIGURATION_RESET, 0, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);

	lngErrorcode = m_pePut (LJHandle, LJ_ioGET_ANALOG_ENABLE_PORT, 0,31,8);
	ErrorHandler(lngErrorcode, __LINE__, 0);

	lngErrorcode = m_pePut (LJHandle, LJ_ioPUT_ANALOG_ENABLE_PORT, 6,0,1);
	ErrorHandler(lngErrorcode, __LINE__, 0);

	LJSetPin(6, 0);

}

/****************************************
 * FUNCTION: LabJack_Stream
 * 
 * DESCRIPTION: Streams data from labjack pins
 *
 ****************************************/

int LabJack_Stream(){
    LJ_ERROR lngErrorcode;
	long lngGetNextIteration;
	long lngIOType=0, lngChannel=0;
	double dblValue=77;
	double Value2=9999,Value3=9999;
	double ValueDIBit=9999,ValueDIPort=9999,ValueCounter=9999;
	
	//file = fopen ("output.txt", "w");
	
	//LJInitialize();

	long arrayPSerial[128];
	long arrayPID[128];
	double arrayPAddress[128];
	long pNumFound = 7;
	long *p = arrayPSerial;
	long *q = arrayPID;
	double *r = arrayPAddress;
	arrayPAddress[0] = 0;
	arrayPAddress[1] = 0;
	arrayPAddress[2] = 0;
	arrayPID[0] = 0;
	arrayPID[1] = 5;
	
	long i=0;
	int stream_complete = 0;
	
	while(true){

		while(LJ_in_use == 1) Sleep(10);

		if((stream_complete ==0) && (LJStreamFlag ==1)){
			LJ_in_use = 1;
			/*****FILE****/
			FILE *file; //lj_camera_name
			string fileName = "/d1/d1"+lj_camera_name.substr(3,lj_camera_name.length())+".txt";
			//string fileN = getTextFName() +"/LabJackStream.txt";
			string fileN = getTextFName() +fileName;
			file = fopen (fileN.c_str(), "w");
			
			int stream_time = clock();
			while(LJStreamFlag==1){

				lngErrorcode = m_pePut (LJHandle, LJ_ioPUT_ANALOG_ENABLE_PORT, 0,31,5);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				//Adding the channels
				int current_stream_time = clock();
				fprintf(file, "%d: ",(current_stream_time - stream_time));
				for(int j =0; j<sizeof(STREAM);j++){ 
					if(STREAM[j] == 1){
						lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_AIN, j, 0, 0, 0);
						ErrorHandler(lngErrorcode, __LINE__, 0);
						cout << "about to sent GetFirstResult" << endl;
						lngErrorcode = m_pGoOne (LJHandle);
						ErrorHandler(lngErrorcode, __LINE__, 0);
						cout << "about to sent GetFirstResult" << endl;
						lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
						ErrorHandler(lngErrorcode, __LINE__, 0);
						if(j != 0) fprintf(file,",");
						fprintf(file,CH_NAME[j]);
						fprintf(file, ",%.3f",dblValue);
					}
				}

				//FiO5
				lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_DIGITAL_BIT, 5, 0, 0, 0);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				lngErrorcode = m_pGoOne (LJHandle);
				lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				FiO5 = dblValue;

				//FiO7
				lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_DIGITAL_BIT, 7, 0, 0, 0);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				lngErrorcode = m_pGoOne (LJHandle);
				lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				FiO7 = dblValue;

				//FiO2
				lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_AIN, 2, 0, 0, 0);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				lngErrorcode = m_pGoOne (LJHandle);
				ErrorHandler(lngErrorcode, __LINE__, 0);
				lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
				FiO2 = dblValue;

				fprintf(file,"\n");
				//int sleep_time = (1/SCANRATE)*1000;
				//Sleep(sleep_time);
			}
			stream_complete = 1;
			fclose(file);
			LJ_in_use = 0;
		}

		if(LJStreamFlag ==0){
			stream_complete = 0;
		}

	}
    
    printf("\nDone");
    //fprintf(file, "\nDONE");
    //fclose(file);
    getchar();
    getchar();
    
    return 0;
      
 }

 /****************************************
 * FUNCTION: LJHeaterData
 * 
 * DESCRIPTION: Saves all Labjack pin values
 *
 ****************************************/

 void LJHeaterData(){

	 while(LJ_in_use == 1) Sleep(10);

	 LJ_in_use = 1;

    LJ_ERROR lngErrorcode;
	long lngGetNextIteration;
	
	long lngIOType=0, lngChannel=0;
	double dblValue=77;
	double Value2=9999,Value3=9999;
	double ValueDIBit=9999,ValueDIPort=9999,ValueCounter=9999;
	//LJInitialize();

	long arrayPSerial[128];
	long arrayPID[128];
	double arrayPAddress[128];
	long pNumFound = 7;
	long *p = arrayPSerial;
	long *q = arrayPID;
	double *r = arrayPAddress;
	arrayPAddress[0] = 0;
	arrayPAddress[1] = 0;
	arrayPAddress[2] = 0;
	arrayPID[0] = 0;
	arrayPID[1] = 5;


	lngErrorcode = m_pePut (LJHandle, LJ_ioPUT_ANALOG_ENABLE_PORT, 0,31,5);
				ErrorHandler(lngErrorcode, __LINE__, 0);

	HeatData = "";

	//Adding the channels
	for(int j =0; j<sizeof(STREAM);j++){ 
		if(STREAM[j] ==1 ){
			lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_AIN, j, 0, 0, 0);
			ErrorHandler(lngErrorcode, __LINE__, 0);
			lngErrorcode = m_pGoOne (LJHandle);
			cout<<"About to get first results at 340"<<endl;
			lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
			ErrorHandler(lngErrorcode, __LINE__, 0);
			if(j != 0) HeatData = HeatData +",";
			HeatData = HeatData + CH_NAME[j] + "," +doubleToString(dblValue);
		}
	}

    //printf("\nDone Updating Heat Values");
	LJ_in_use = 0;
      
 }

 // Set FiOX to high/low
 void LJSetPin(int pin, int highlow){

	 while(LJ_in_use == 1) Sleep(10);

	 LJ_in_use = 1;

    LJ_ERROR lngErrorcode;
	long lngGetNextIteration;
	
	long lngIOType=0, lngChannel=0;
	double dblValue=77;
	double Value2=9999,Value3=9999;
	double ValueDIBit=9999,ValueDIPort=9999,ValueCounter=9999;
	//LJInitialize();

	long arrayPSerial[128];
	long arrayPID[128];
	double arrayPAddress[128];
	long pNumFound = 7;
	long *p = arrayPSerial;
	long *q = arrayPID;
	double *r = arrayPAddress;
	arrayPAddress[0] = 0;
	arrayPAddress[1] = 0;
	arrayPAddress[2] = 0;
	arrayPID[0] = 0;
	arrayPID[1] = 5;


    /*lngErrorcode = m_pePut (LJHandle, LJ_ioPIN_CONFIGURATION_RESET, 0, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);
    //cout<<"Configuration Reset"<<endl;
    lngErrorcode = m_pePut (LJHandle, LJ_ioPUT_ANALOG_ENABLE_PORT, 0,65535,16);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	//cout<<"Ananlog Enable Port"<<endl;*/
	if(highlow == 1){
		lngErrorcode = m_pAddRequest (LJHandle,LJ_ioPUT_DIGITAL_BIT, pin, 1, 0, 0);
		ErrorHandler(lngErrorcode, __LINE__, 0);
	}
	else{
		lngErrorcode = m_pAddRequest (LJHandle,LJ_ioPUT_DIGITAL_BIT, pin, 0, 0, 0);
		ErrorHandler(lngErrorcode, __LINE__, 0);
	}

	lngErrorcode = m_pGoOne (LJHandle);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	LJ_in_use = 0;
	cout<<"Setting FiO"<<pin<<" = "<<highlow<<endl;
      
 }

 int LJGetPin(int pin){

	 while(LJ_in_use == 1) Sleep(10);

	 LJ_in_use = 1;

    LJ_ERROR lngErrorcode;
	long lngGetNextIteration;
	
	long lngIOType=0, lngChannel=0;
	double dblValue=77;
	double Value2=9999,Value3=9999;
	double ValueDIBit=9999,ValueDIPort=9999,ValueCounter=9999;
	//LJInitialize();

	long arrayPSerial[128];
	long arrayPID[128];
	double arrayPAddress[128];
	long pNumFound = 7;
	long *p = arrayPSerial;
	long *q = arrayPID;
	double *r = arrayPAddress;
	arrayPAddress[0] = 0;
	arrayPAddress[1] = 0;
	arrayPAddress[2] = 0;
	arrayPID[0] = 0;
	arrayPID[1] = 5;


    lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_DIGITAL_BIT, pin, 0, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	lngErrorcode = m_pGoOne (LJHandle);
	lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	//cout<<"FiO"<<pin<<" = "<<dblValue<<endl;

	LJ_in_use = 0;
	return dblValue;
      
 }

 
 /****************************************
 * FUNCTION: LJGetAnalogPin
 *
 * Arguments: int pin number
 * Return: double (volatge)
 *
 * DESCRIPTION: Saves all Labjack pin values
 *
 ****************************************/

 double LJGetAnalogPin(int pin){

	 while(LJ_in_use == 1) Sleep(10);

	 LJ_in_use = 1;

    LJ_ERROR lngErrorcode;
	long lngGetNextIteration;
	
	long lngIOType=0, lngChannel=0;
	double dblValue=77;
	double Value2=9999,Value3=9999;
	double ValueDIBit=9999,ValueDIPort=9999,ValueCounter=9999;
	//LJInitialize();

	long arrayPSerial[128];
	long arrayPID[128];
	double arrayPAddress[128];
	long pNumFound = 7;
	long *p = arrayPSerial;
	long *q = arrayPID;
	double *r = arrayPAddress;
	arrayPAddress[0] = 0;
	arrayPAddress[1] = 0;
	arrayPAddress[2] = 0;
	arrayPID[0] = 0;
	arrayPID[1] = 5;


	lngErrorcode = m_pePut (LJHandle, LJ_ioPUT_ANALOG_ENABLE_PORT, 0,31,5);
				ErrorHandler(lngErrorcode, __LINE__, 0);

	lngErrorcode = m_pAddRequest (LJHandle, LJ_ioGET_AIN, pin, 0, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	lngErrorcode = m_pGoOne (LJHandle);
	lngErrorcode = m_pGetFirstResult(LJHandle, &lngIOType, &lngChannel, &dblValue, 0, 0);
	ErrorHandler(lngErrorcode, __LINE__, 0);
	
	LJ_in_use = 0;

	return dblValue;
      
 }