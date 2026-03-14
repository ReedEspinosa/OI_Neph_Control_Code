/*********************************************************************************
 * 32-bit Driver Example Code 
 * ANDOR iSTAR
 * ORIGINAL AUTHOR:	Paul McKernon
 *
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 *
 * AUTHOR:			Jitin Krishnan (jkrishn1@umbc.edu)
 * LAST MODIFIED: 	07/12/2014
 *
 * File name:		OI_Neph_AndorMain_2.cpp
 * 
 * Description:		With Parameters
 *					Takes pictures in DDG mode and saves to '.fits' file
 *					Step 1: Initialize system
 *					Step 2: Set system parameters
 *					Step 3: Start Acquiring Image
 *					Step 4: Shutdown the system
 *
 * READ ME:			Variables to be changed before running
 *					Ln 137: char aBuffer[256]
 *
 ***********************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include "atmcd32d.h"        		// Andor functions
#include <windows.h>
#include <string>
#include <ctime>
#include "OI_Neph_Header.h"
using namespace std;

BOOL initializeSystem();			// Initialize Camera
void Andor_shutdown();				// Shutdown Andor system
BOOL AcquireImageData(void);		// Acquires data from card
int AllocateBuffers(void);			// Allocates memory for buffers
void FreeBuffers(void);				// Frees allocated memory
BOOL SetSystem();					// Sets hardware parameters
BOOL setSystemParameters();			// Set system parameter like exposure time, gate etc
void startAcquiringImage();			// Start Acquiring Image and save it to .fits

// Setting Camera parameters functions
bool Set_Exposure_Time(float);
bool Set_Gate();
bool Gate_Mode(int);
bool Gate_Time(double);
bool Gate_Step(double);
bool Set_Gain(int);
bool Set_Trigger(int);
bool Set_Insertion_Delay(int);
bool Set_IOC(bool);
bool Set_IOC_Freq(double);
bool Set_IOC_Num(int);
bool Set_Shutter(int, int, int, int);
bool Set_CCDTemp(int);
bool Set_A_Delay(double);
bool Set_Trigger_Invert(int);
// Setting Camera parameters functions

int bigPixelCount();
int bigPixelBlockCount(int, int, int, int, int, int, int, int);
int inc_dec_exposure_time();
float new_exposure_time(int);

extern char* timeTextFile(char*, char*);	// Returns a char* named according to the current time, file type, and streaming instrument

//CREATE FOLDERS
extern string createFolders();
extern string getRunFName();
extern string getTextFName();
extern string getImgFName();
extern string intToString(int);
extern string floatToString(float);
extern string doubleToString(double);

extern int current_time;

//Global variable from main
extern float exposure_time;
extern double retardance;

//GALV THREAD 
extern bool ready_to_acquire;
//int Andor_Main();
string camera_filename();
string lj_camera_name = "";

// Set up acquisition parameters
int acquisitionMode=1;
int readMode=4;
int xWidth=630; 
int yHeight=521; 

AndorCapabilities       caps;				// Get AndorCapabilities structure
char					model[32];			// Get Head Model
int 					gblXPixels;			// Get dims
int						gblYPixels;
int						VSnumber;			// Get speeds
int						HSnumber;
int						ADnumber;

// Declare Image Buffers
long 					*pImageArray=NULL;	// main image buffer read from card

BOOL 					errorFlag = FALSE;	// Tells us if there are any errors; used in initialization, setting parameters
BOOL 					gblData=FALSE; 		// flag is set when first acquisition is taken, tells
											//	system that there is data to display

char 					szAppName[9];     	// The name of this application
char 					szTitle[80];      	// The title bar text

#pragma argsused

//main not used; only for testing purposes
void Andor_main(){

	freopen("AndorCodeOutput.txt","w",stdout);
  //initialize system
	errorFlag = initializeSystem();		

  if(!errorFlag){						// if initialization is succesfull
	errorFlag = setSystemParameters();
	if(!errorFlag)						// if setting parameters is successful 
		startAcquiringImage();

  }

  //SHUTDOWN
	Andor_shutdown();

}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	initializeSystem()
//
//  RETURNS:		TRUE: if there are errors in initialization
//					FALSE: no errors in initialization
//
//
//  DESCRIPTION:    This function initializes the andor system
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

BOOL initializeSystem(){
	//char	aBuffer[256];
	
  int		errorValue;
  //BOOL		errorFlag;
  int 		test,test2;
  float     speed, STemp;
  int       iSpeed, iAD, nAD, index;

  caps.ulSize = sizeof(AndorCapabilities);

  errorFlag=FALSE;
  //GetCurrentDirectory(256,aBuffer);// Look in current working directory
                                    // for driver files
  char aBuffer[256] = "C:\\Documents and Settings\\Jitin\\My Documents\\Visual Studio 2010\\Projects\\OI_Neph_Main\\OI_Neph_Main";

 
    errorValue=Initialize(aBuffer);  // Initialize driver in current directory

    if(errorValue!=DRV_SUCCESS){
      cout<<"Initialize Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Get camera capabilities
    errorValue=GetCapabilities(&caps);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Get Andor Capabilities information Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Get Head Model
    errorValue=GetHeadModel(model);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Get Head Model information Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Get detector information
    errorValue=GetDetector(&gblXPixels,&gblYPixels);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Get Detector information Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Set acquisition mode
    errorValue=SetAcquisitionMode(acquisitionMode);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Set Acquisition Mode Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Set read mode
    errorValue=SetReadMode(readMode);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Set Read Mode Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Set Vertical speed to recommended
    GetFastestRecommendedVSSpeed(&VSnumber, &speed);
    errorValue=SetVSSpeed(VSnumber);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Set Vertical Speed Error\n"<<endl;
      errorFlag=TRUE;
    }

    // Set Horizontal Speed to max
    STemp = 0;
    HSnumber = 0;
    ADnumber = 0;
    errorValue = GetNumberADChannels(&nAD);
    if (errorValue != DRV_SUCCESS){
      cout<<"Get number AD Channel Error\n"<<endl;
      errorFlag = TRUE;
    }
    else {
      for (iAD = 0; iAD < nAD; iAD++) {
        GetNumberHSSpeeds(iAD, 0, &index);
        for (iSpeed = 0; iSpeed < index; iSpeed++) {
          GetHSSpeed(iAD, 0, iSpeed, &speed);
          if(speed > STemp){
            STemp = speed;
            HSnumber = iSpeed;
            ADnumber = iAD;
          }
        }
      }
    }

    errorValue=SetADChannel(ADnumber);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Set AD Channel Error\n"<<endl;
      errorFlag=TRUE;
    }
    
    errorValue=SetHSSpeed(0,HSnumber);
    if(errorValue!=DRV_SUCCESS){
      cout<<"Set Horizontal Speed Error\n"<<endl;
      errorFlag=TRUE;
    }

    if (caps.ulSetFunctions & AC_SETFUNCTION_BASELINECLAMP) {
      errorValue=SetBaselineClamp(1);
      if(errorValue!=DRV_SUCCESS){
        cout<<"Set Baseline Clamp Error\n"<<endl;
        errorFlag=TRUE;
      }
    }

	// SET COOLER and SET TEMPERATURE
	errorValue = CoolerON();
	if(errorValue!=DRV_SUCCESS){
      cout<<"COOLER ERROR\n"<<endl;
      errorFlag=TRUE;
    }
	Set_CCDTemp(0);


  // Wait for 2 seconds to allow MCD to calibrate fully before allowing an
  // acquisition to begin
  test=GetTickCount();
  do{
  	test2=GetTickCount()-test;
  }while(test2<2000);


	return errorFlag;
}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	Andor_shutdown()
//
//  RETURNS:		NONE
//
//
//  DESCRIPTION:    This function shutdowns the andor system
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

void Andor_shutdown(){

	int		errorValue;
  // shut down system
  if (caps.ulSetFunctions & AC_SETFUNCTION_TEMPERATURE) {
    errorValue=CoolerOFF();        // Switch off cooler (if used)
    if(errorValue!=DRV_SUCCESS)
		cout<<"Error switching cooler off"<<endl;
  }

  errorValue=ShutDown();
  if(errorValue!=DRV_SUCCESS)
	  cout<<"Error shutting down"<<endl;

  FreeBuffers();      // frees memory used by image buffers
  cout<<"Andor Shutting Down.."<<endl;
	getchar();
}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	AcquireImageData()
//
//  RETURNS:		TRUE: Image data acquired and displayed successfully
//									FALSE: Error acquiring or displaying data
//
//  DESCRIPTION:    This function gets the acquired data from the card and
//									stores it in the global buffer pImageArray. It is called
//									from WM_TIMER after the acquisition is complete and goes on
//									to display the data	using DrawLines() and kill the timer.
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

BOOL AcquireImageData(void)
{
  int 		size;
  int 		errorValue;

  size=AllocateBuffers();	 // Allocate memory for image data. Size is returned
                           // for GetAcquiredData which needs the buffer size
  
  errorValue=GetAcquiredData(pImageArray,size);
  if(errorValue!=DRV_SUCCESS){
    cout<<"Acquisition error!"<<endl;
    return FALSE;
  }

  
  // tell user acquisition is complete
  if(!gblData){														  // If there is no data the acq has
    cout<<"Acquisition aborted"<<endl; // been aborted
  }
  else{
    // tell user acquisition is complete
    cout<<"Acquisition complete !"<<endl;
    //cout<<"Full image acquired !"<<endl;
  }
  cout<<"pimagearray: "<<pImageArray<<endl;

  return TRUE;
}
//------------------------------------------------------------------------------
//	FUNCTION NAME:	AllocateBuffers()
//
//  RETURNS:		int size:  size of the image buffer
//
//
//  DESCRIPTION:    This function allocates enough memory for the buffers (if not
//									allocated already).
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

int AllocateBuffers(void)
{
	//cout<<"Allocating Buffers..."<<endl;
	int 	size;

	FreeBuffers();

	size=gblXPixels*gblYPixels;  // Needs to hold full image

  // only allocate if necessary
	if(!pImageArray)
  	pImageArray = (long *) malloc(size*sizeof(long));
	//cout<<"pImageArray:"<<pImageArray<<endl;

  return size;
}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	FreeBuffers()
//
//  RETURNS:		NONE
//
//  DESCRIPTION:    This function frees the memory allocated each buffer.
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

void FreeBuffers(void)
{
  // free all allocated memory
	//cout<<"Freeing Buffer..."<<endl;
  if(pImageArray){
    free(pImageArray);
    pImageArray = NULL;
  }
}


//------------------------------------------------------------------------------
//	FUNCTION NAME:	SetSystem()
//
//  ARGUMENTS:		Gain, exposure time, output A delay, gate width, reprate
//
//  RETURNS:		TRUE: if there are any errors in setting parameters
//					FALSE: if there are no errors
//
//  DESCRIPTION:    This function sets up the acquisition settings exposure time
//									shutter, trigger and starts an acquisition. It also starts a
//									timer to check when the acquisition has finished.
//
//------------------------------------------------------------------------------

BOOL SetSystem()
{
 
  int 		errorValue;
  int gain = 50;
  //float fExposure = atof("0.6");
  float fExposure = EXPOSURE_TIME;

  cout<<"Setting System..."<<endl;

  double GateDelay = 275000, PulseWidth = 70000;
  int mode = 5; 
  double gateStep = 0.00000001;
  double IOCfrequency = 250;
  double A_Delay = 20000;
  // Set Exposure Time + gate + gate mode + gate delay + pulse width + DDG Gate Step + MCP Gain + trigger + insertion delay + IOC + IOC Frequency + IOC Number 
  if(Set_Exposure_Time(fExposure) || Set_Gate() || Gate_Mode(mode) || Gate_Time(PulseWidth) || Set_A_Delay(A_Delay) || Gate_Step(gateStep) || Set_Gain(gain)
	  || Set_Trigger(1) || Set_Trigger_Invert(1) || Set_Insertion_Delay(0) || Set_IOC(true) || Set_IOC_Num(1) || Set_Shutter(1,0,1,1) ) return true;

  // took out Set_IOC_Freq(IOCfrequency)
  return false;

}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	setSystemParameters()
//
//  RETURNS:		TRUE: unable to set hardware
//					FALSE: No errors in setting hardware
//
//  DESCRIPTION:    This function starts the acquisition and saves the image to a fits 
//					after the acquisition is completed
//
//------------------------------------------------------------------------------

BOOL setSystemParameters(){
	int 	status = -99;
	int errorValue;

    gblData=TRUE;           // tells system an acq has taken place
    GetStatus(&status);
    if(status==DRV_IDLE){
      errorFlag = SetSystem();          // Set hardware
	   //cout<<"SETTING SYSTEM: "<<endl;
    }

	return errorFlag;
}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	startAcquiringImage()
//
//  RETURNS:		NONE
//
//  DESCRIPTION:    This function starts the acquisition and saves the image to a fits 
//					after the acquisition is completed
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

void startAcquiringImage(){

  int 	status = -99;
  int errorValue;

  float		fAccumTime,fKineticTime, fExposure;

  
  // This function only needs to be called when acquiring an image. It sets
  // the horizontal and vertical binning and the area of the image to be
  // captured. In this example it is set to 1x1 binning and is acquiring the
  // whole image
  errorValue=SetImage(1,1,1,gblXPixels,1,gblYPixels);
  if(errorValue!=DRV_SUCCESS){
    cout<<"SetImage Error\r\n"<<endl;
  }

  GetAcquisitionTimings(&fExposure,&fAccumTime,&fKineticTime);
  cout<<"Actual Exposure time: "<<fExposure<<endl;

  //GET--------------------------------
	cout<<"\nCAMERA PARAMETERS: "<<endl;
	double freq;
  GetDDGIOCFrequency(&freq);
  cout<<"-DDGFreq: "<<freq<<endl;
 

  unsigned long numPulse;
  GetDDGIOCNumber(&numPulse);
  cout<<"-DDGNumber: "<<numPulse<<endl;

  int pul;
  GetDDGIOCPulses(&pul);
  cout<<"-DDGPulses: "<<pul<<endl;
  int gain;

  GetMCPGain(&gain);
  cout<<"-MCPGain: "<<gain<<endl;
  //GET------------------------------------

  errorValue=StartAcquisition();
  if(errorValue!=DRV_SUCCESS){
    cout<<"Start acquisition error"<<endl;
    AbortAcquisition();
    gblData=FALSE;
  }
  else{
    cout<<"\nStarting acquisition..."<<endl;
  }

 
	GetStatus(&status);
	while(status!=DRV_IDLE){
		if(ready_to_acquire == false){
			cout<<"Acquisition Error!"<<endl;
			return;
		}
		Sleep(500);
		GetStatus(&status);
	}
	
	if(status==DRV_IDLE ){
		//cout<<"Acquiring Image Data..."<<endl;
        if(AcquireImageData()==FALSE){
          cout<<"Acquisition Error!"<<endl;
        }
      }

	//if(status!=DRV_ACQUIRING){
	if(status==DRV_IDLE){

		//Saving into a .fits file
		string fileN = getImgFName() + "/";
		string imageFile = fileN + lj_camera_name + ".fits";
		char * f = new char[imageFile.length()+1];
		strcpy(f,imageFile.c_str());
		if(ready_to_acquire == true)
			SaveAsFITS(f, 0);
		//SaveAsFITS(timeTextFile((char*)fileN.c_str(), ".fits"), 0);
		//SaveAsFITS("CCode.fits", 0);
		cout<<"\nPicture saved as .fits"<<endl;
		cout<<"----------------------------"<<endl;
		delete[] f;
	
	}


}

//------------------------------------------------------------------------------
//	FUNCTION NAME:	bigPixelCount()
//
//  RETURNS:		count: count of pixels > 63000
//
//  DESCRIPTION:    This function counts the number of pixels in the acquired data
//					whose values are >63000
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

int bigPixelCount(){
	int psize = gblXPixels*gblYPixels;
	long *arr = (long *) malloc(psize*sizeof(long)); 
	unsigned long size = AllocateBuffers();
	GetAcquiredData(arr,size);
	int count = 0; 
	for(int k=0; k<size;k++){
		if(arr[k] > 63000) count++;
	}
	free(arr);
	return count;
}

//----------------------------------------------------------------------------------------------
//	FUNCTION NAME:	bigPixelBlockCount(int a, int b, int c, int d, int w, int x, int y, int z)
//
// 	ARGUMENTS: 		Cordinates of the two blocks; (a,b) and (c,d) are the cordinates of the 
//					first block. (w,x) and (y,z) are the coordinates of the second block.
//
//  RETURN:			count; count of pixels in two blocks > 63000
//
//  DESCRIPTION:    This function counts the number of pixels in the acquired data
//					whose values are >63000
//
//----------------------------------------------------------------------------------------------

int bigPixelBlockCount(int a, int b, int c, int d, int w, int x, int y, int z){
	int psize = gblXPixels*gblYPixels;
	long *arr = (long *) malloc(psize*sizeof(long)); 
	unsigned long size = AllocateBuffers();
	GetAcquiredData(arr,size);
	cout<<"SIZE:"<< size <<endl;
	int count = 0; 
	for(int i = a; i<=c; i++){
		for(int j = b ; j<=d; j++){
			int index = i*4 + j;
			if(arr[index] > 63000) count++;
		}
	}
	for(int i = w; i<y; i++){
		for(int j = x ; j<z; j++){
			int index = i*4 + j;
			if(arr[index] > 63000) count++;
		}
	}

	free(arr);
	return count;
}


//------------------------------------------------------------------------------
//	FUNCTION NAME:	inc_dec_exposure_time()
//
//	DESCRIPTION:	Function that returns whether or not the exposure time
//					need to be incremented or decremented depending the pixel
//					values
//	RETURN:			int flag; 0 = no change, 1 = increment; 2 = decrement
//
//	ARGUMENTS: 		NONE
//------------------------------------------------------------------------------

int inc_dec_exposure_time(){
	int flag = 0;
	int psize = gblXPixels*gblYPixels;
	long *arr = (long *) malloc(psize*sizeof(long)); 
	unsigned long size = AllocateBuffers();
	GetAcquiredData(arr,size);
	int count1 = 0; 
	int count2 = 0;
	for(int k=0; k<size;k++){
		if(arr[k] > 800) count1++;
		else if (arr[k] < 800) count2++;
	}
	if(count1 > 2) flag = 1;
	else if(count2 > 2) flag =2; 
	free(arr);
	return flag;
}


//------------------------------------------------------------------------------
//	FUNCTION NAME:	new_exposure_time()
//
//	ARGUMENTS:		int flag; 0 = no change, 1 = increment; 2 = decrement
//
//	DESCRIPTION:	Function that returns the new exposure time depending on the 
//					flag
//
//	RETURN:			float fExposure; new exposure time
//
//------------------------------------------------------------------------------

float new_exposure_time(int flag){
	cout<<"SETTING NEW EXPOSURE TIME"<<endl;
	float		fAccumTime,fKineticTime, fExposure;
	GetAcquisitionTimings(&fExposure,&fAccumTime,&fKineticTime);
	if(flag == 1) return (fExposure + 1);
	else if (flag == 2) return (fExposure - 1);
	return fExposure;
}



//------------------------------------------------------------------------------
//	FUNCTIONS:		Exposure time, Gate, Gate mode, Gate delay, PulseWidth, 
//					Gate Step, Gain, trigger, insertion delay, IOC, IOC frequency,
//					IOC number, shutter, and CCD Temperature
//
//  RETURNS:		TRUE if there is any error in setting, False if no error
//
//  DESCRIPTION:    Function that set camera parameters
// 		
//------------------------------------------------------------------------------


bool Set_Exposure_Time(float fExposure){
	int errorValue;
	errorValue = SetExposureTime(fExposure);
	if (errorValue != DRV_SUCCESS){
		cout<<"Exposure time error"<<endl;
		return true;
	}
	cout<<"Camera: Exp time set to "<< fExposure<<endl;
	return false;
}

bool Set_Gate(){
	int errorValue;
	errorValue = SetGate(atof("20"),atof("500000"),atof("0") );
	if(errorValue!=DRV_SUCCESS){
		cout<<"Gate Error"<<endl;
		return true;
	}
	return false;
}

bool Gate_Mode(int mode){
	int errorValue;
	errorValue = SetGateMode(mode);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Gate Mode Error"<<endl;
		return true;
  }
	return false;
}

bool Gate_Time( double PulseWidth){
	int errorValue;
	double GateDelay = 275000;
	//double GateDelay = 10000;
	/*cout<<"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$"<<endl;
	
	errorValue =SetDDGExternalOutputEnabled(0,1);
	errorValue =SetDDGExternalOutputStepEnabled(0,1);
	errorValue = SetDDGExternalOutputTime(0,21000, 5100000);
	*/
	errorValue = SetDDGGateTime(GateDelay, PulseWidth); //npp
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGTimes Error"<<endl;
		return true;
	}
	return false;
}
bool Gate_Step(double gateStep){
	int errorValue;
	errorValue = SetDDGGateStep(gateStep);
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGGateStep Error"<<endl;
		return true;
	}
	return false;
}

bool Set_Gain(int gain){
	int errorValue;
	errorValue = SetDDGGain(gain);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Gain Error"<<endl;
		return true;
	}
	return false;
}

bool Set_Trigger(int trig){
	int errorValue;
	errorValue=SetDDGTriggerMode(trig);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Set Trigger Mode Error"<<endl;
		return true;
	}
	return false;
}
bool Set_Insertion_Delay(int delay){
	int errorValue;
	errorValue = SetDDGInsertionDelay(delay);
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGInsertionDelay Error"<<endl;
		return true;
	}
	return false;
}

bool Set_IOC(bool flag){
	int errorValue;
	errorValue = SetDDGIOC(flag);
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGIOC Error"<<endl; 
		return true;
	}
	return false;
}

bool Set_IOC_Freq(double IOCfrequency){ //rep rate
	int errorValue;
	errorValue = SetDDGIOCFrequency(IOCfrequency);
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGIOCFrequency Error"<<endl;
		return true;
	}
	return false;
}

bool Set_IOC_Num(int num){
	int errorValue;
	errorValue = SetDDGIOCNumber(num);
	if(errorValue!=DRV_SUCCESS){
		cout<<"SetDDGIOCNumber Error"<<endl;
		return true;
	}
	return false;
}

bool Set_Shutter(int ttl, int shutter, int open, int close){
	int errorValue;
	errorValue=SetShutter(ttl,shutter,open,close);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Shutter error"<<endl;
		return true;
	}
	cout<<"Hold close both shutters"<<endl;
	return false;
}

bool Set_CCDTemp(int temp){
	if (temp < 0) temp = 0; // temperature always >= 0
	int errorValue = SetTemperature(temp);
	if(errorValue!=DRV_SUCCESS){
      cout<<"Error: Didn't set Temperature\n"<<endl;
      return true;
    }
	return false;
}

bool Set_A_Delay(double A_Delay){
	double A_Width = 5000000;
	int errorValue;
	errorValue = SetDDGExternalOutputEnabled(0,1);
	if(errorValue!=DRV_SUCCESS) return true;
	errorValue =  SetDDGExternalOutputPolarity(0,1);
	if(errorValue!=DRV_SUCCESS) return true;
	errorValue =SetDDGExternalOutputStepEnabled(0,1);
	if(errorValue!=DRV_SUCCESS) return true;
	errorValue = SetDDGExternalOutputTime(0, A_Delay, A_Width);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Error: Didn't set A_Delay\n"<<endl;
		return true;
	}
	return false;

}

bool Set_Trigger_Invert(int riseFall){
	int errorValue=SetTriggerInvert(riseFall);
	if(errorValue!=DRV_SUCCESS){
		cout<<"Set Trigger Invert Mode Error"<<endl;
		return true;
	}
	return false;
}

string camera_filename(){

	// current date/time based on current system
   time_t now = time(0);
   string fileName = "img_";
   //cout << "Number of sec since January 1,1970:" << now << endl;

   tm *ltm = localtime(&now);
   char* dt = ctime(&now);
   
   // year
  int year= 1900 + ltm->tm_year;
  string char_year = intToString(year);
  fileName = fileName + char_year;

  //day	
  int day = ltm->tm_mday;
  string char_day = intToString(day);
  if(day/10 ==0) fileName = fileName + "0";
  fileName = fileName + char_day;

  // month
  int month= 1 + ltm->tm_mon;
  string char_month = intToString(month);
  if(month/10 ==0) fileName = fileName + "0";
  fileName = fileName + char_month+"_";
  
  // hour
  int hour = ltm->tm_hour;
  string char_hour = intToString(hour);
  if(hour/10 ==0) fileName = fileName + "0";
  fileName = fileName + char_hour;

  // minutes
  int minutes = 1 + ltm->tm_min;
  string char_min = intToString(minutes);
  if(minutes/10 ==0) fileName = fileName + "0";
  fileName = fileName + char_min;

  // seconds
  int sec = 1 + ltm->tm_sec;
  string char_sec = intToString(sec);
  if(sec/10 ==0) fileName = fileName + "0";
  fileName = fileName + char_sec+"_T";

  int cur_time = clock()-current_time;

  fileName = fileName + intToString(cur_time)+"ms";
  fileName = fileName +"_E"+floatToString(exposure_time)+"ms_R"+doubleToString(retardance);

   return fileName;
}
