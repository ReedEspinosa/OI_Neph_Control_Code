/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	07/12/2014
 *
 * File name:		OI_Neph_Main.cpp
 *
 * Description:		Read commands from the input Task file
 *					Project's main is located in this file
 * 
 * READ ME: 
 *
 *
 ************************************************************************/

#include <time.h>
#include <stdlib.h>
#include <string>
#include <iostream>
#include <stdio.h>
#include <fstream>
#include <vector>
#include <afx.h>
#include <conio.h>
#include <sstream>
#include "OI_Neph_Header.h"
using namespace std;

// GLOBAL VARIABLES
string current =  CURRENT_LOW;
bool cameraON = true;
int current_time = 0;
float exposure_time = 0;
bool exposure_flag = false;
char* laserFile ="";
bool shutdown = false;
bool debug = false;
int scan_mode = 1;
double retardance = -99;
bool Galv_Ready = false;

// INTERNAL METHODS
bool execute_loop(vector<string>);		// function that executes the infinite loop in task file
bool system_shutdown();
bool laser_off();

// LABJACK
extern int LabJack_Stream();
extern int LJStreamFlag;
extern void LJInitialize();
extern void LJHeaterData();
extern void LJSetPin(int, int);

// ENVIRONMENTAL ARDUINO
extern int Serial_ReadWriteByte(CString, char*);				// Read/Write from/to the specified port
extern void closePort();										// Close the port

// GALVANOMETER ARDUINO
extern bool Galv_Serial_ReadWriteByte(CString, char*, string);	// Read/Write from/to the specified port
extern bool ready_to_acquire;
extern int Galvanometer_Stream(CString, char*);

//COMMON FUNCTIONS
extern char* timeTextFile(char*, char*);

//CAMERA
extern BOOL initializeSystem();						// Initialize Camera
extern void Andor_shutdown();						// Shutdown Andor system
extern void startAcquiringImage();					// Start Acquiring Image and save it to .fits
extern BOOL setSystemParameters();					// Set system parameter like exposure time, gate etc

// SETTING CAMERA PARAMETERS 
extern bool Set_Exposure_Time(float);
extern bool Set_Gate();
extern bool Gate_Mode(int);
extern bool Gate_Time(double);
extern bool Gate_Step(double);
extern bool Set_Gain(int);
extern bool Set_Trigger(int);
extern bool Set_Insertion_Delay(int);
extern bool Set_IOC(bool);
extern bool Set_IOC_Freq(double);
extern bool Set_IOC_Num(int);
extern bool Set_Shutter(int, int, int, int);
extern bool Set_CCDTemp(int);
extern bool Set_A_Delay(double);
// SETTING CAMERA PARAMETERS
extern string camera_filename();
extern string lj_camera_name;

// AUTO-ADJUST EXPOSURE TIME
extern int bigPixelCount();												// returns the number of pixels above 63,000
extern int bigPixelBlockCount(int, int, int, int, int, int, int, int);	// returns the number of pixels above 63,000 in two blocks;
																		// given the coordinates in arguments
extern int inc_dec_exposure_time();										// inc/dec/same exposure time
extern float new_exposure_time(int);									// returns the new exposure time

// MEADOWLARK
extern void OpenMeadowLark();				// detect the meadowlark device and open the device and pipes
extern void CloseMeadowLark();				// close the device and pipes
extern void SetTemperatureSetPoint(int);	// Sets temperature setpoint for temperature control
extern int GetTemperatureSetPoint();		// Query current temperature setpoint
extern double GetCurrentTemperature();		// Query current temperature of temperature controlled LC
extern void SetVoltage(int, double);		// Sets the modulation volatge on the specified LC channel
extern int GetVoltage(int);					// Query voltage setting on specified LC channel
extern double lookupLCVolatge(double);		// Looks up the corresponding voltage for a given rotation angle on LC1
extern double lookupLCRet_Voltage(double);  // Looks up the corresponding voltage for a given number of waves on LC2

//LASER
extern string LaserControl(CString, char*, string);					// Read/Write from/to the specified port

//CREATE FOLDERS
extern string createFolders();
extern string getRunFName();
extern string getTextFName();
extern string getImgFName();

// DECLARE THREADS
HANDLE threads[5] = {NULL};
DWORD threadIds[5] = {0};

// THREAD: Read from Lab jack
DWORD WINAPI Thread0(LPVOID param){ 
	LabJack_Stream();
	return 0;
}

// THREAD: Read from Environmental arduino
DWORD WINAPI Thread1(LPVOID param){
	string fileN = getTextFName() +"/Env_ArduinoStream";
	cout<<Serial_ReadWriteByte(ENV_ARDUINO_PORT, timeTextFile((char*)fileN.c_str(), ".txt"))<<endl;
	return 0;
}
 
// THREAD: Read from Galvanometer arduino
DWORD WINAPI Thread2(LPVOID param){
	string fileN = getTextFName() +"/Galv_ArduinoStream";
	cout<<Galv_Serial_ReadWriteByte(GAL_ARDUINO_PORT, timeTextFile((char*)fileN.c_str(), ".txt"), current)<<endl;
	return 0;
}

// THREAD: LASER STATUS PER SECOND 
DWORD WINAPI Thread3(LPVOID param){
	string fileN = getTextFName() +"/LaserStreamPerSecond.txt";
	char *cstr = new char[fileN.length() + 1];
	strcpy(cstr, fileN.c_str());
	cout<<LaserControl(LASER_PORT,cstr, "loop")<<endl;
	return 0;
}

// THREAD: Galvanometer Stream MODIFIED  
DWORD WINAPI Thread4(LPVOID param){
	while(true){
		while(Galv_Ready){
			string fileN = getTextFName() +"/d2/d2"+lj_camera_name.substr(3,lj_camera_name.length())+".txt";
			char *cstr = new char[fileN.length() + 1];
			strcpy(cstr, fileN.c_str());
			Galvanometer_Stream(GAL_ARDUINO_PORT,cstr);
			}
	}
	return 0;
}

//MAIN of the whole OI_NEPH program
void main(){
	current_time = clock();
	createFolders();  // Create text and Image Folders
	string filename =  "taskfile.txt";
	//cout<<"ENTER TASKFILE (.txt): "; //manual filename entry
	//cin >> filename;
	//freopen("CommandLineOutput.txt","w",stdout);

	vector<string> loopArray;
	string line;
	ifstream myfile (filename);
	if (myfile.is_open())
	{
		while ( myfile.good() )
		{
			getline (myfile,line);	
			if(line.empty() !=1 && line.find(" ",0) !=0 && line.find("#",0) !=0 ){
				loopArray.push_back(line);
			}
		}
		myfile.close();

		//-------------START ESENTIALS---------------//
		// Open Meadowlark
		cout<<"OPENING MEADOWLARK.. "<<endl;
		OpenMeadowLark();
		// Open Labjack
		cout<<"INITIALIZING LABJACK.. "<<endl;
		LJInitialize();
		//INITIALIZE CAMERA
		if(!initializeSystem()){
				setSystemParameters();
				//START LAB JACK THREAD
				//SET LABJACK KEY = 0
				LJStreamFlag =0;
				threads[0] = CreateThread(NULL, 0, Thread0, NULL, 0, &threadIds[0]);
		}
		else{
			cameraON = false;
			cout<< "Error: Camera cannot be initialized!"<<endl;
		}
		//START LASER
		string fileN = getTextFName() +"/LaserID";
		//laserFile = timeTextFile("TextFolder//LaserStream", ".txt");
		laserFile = timeTextFile((char*) fileN.c_str(), ".txt");
		cout << "LASER ID: "<<LaserControl(LASER_PORT,laserFile, "*IDN?\r")<<endl;
		//SET LASER MODE = 1
		string mode = "MODE:RMT 1\r";
		cout << "LASER MODE SET TO "<<LaserControl(LASER_PORT, laserFile, mode)<<endl;
		//SET LASER WATCH DOG = 3 SECS
		string wdog = "WDOG 3\r";
		cout << "LASER WDOG: "<<LaserControl(LASER_PORT, laserFile, wdog)<<endl;
        
		//START ENVIRONMENTAL CONTROL ARDUINO
		cout << "STARTING  ENV STREAM..."<<endl;
		threads[1] = CreateThread(NULL, 0, Thread1, NULL, 0, &threadIds[1]);
		//START LASER STREAM PER SECOND
		cout << "STARTING  LASER STREAM..."<<endl;
		threads[3] = CreateThread(NULL, 0, Thread3, NULL, 0, &threadIds[3]);
		//START galvanometer STREAM PER SECOND
		threads[4] = CreateThread(NULL, 0, Thread4, NULL, 0, &threadIds[4]);
		//Execute the Task file Items
		execute_loop(loopArray);

		//-------------CLOSE ESSENTIALS---------------//
		LJSetPin(6, 0);
		system_shutdown();
	}
	else cout << "UNABLE TO OPEN FILE!"; 

   getchar();
   getchar();
	
}

bool system_shutdown(){

	cout<< "SHUTTING EVERYTHING DOWN"<<endl;

						//STOP ENVIRONMENTAL CONTROL ARDUINO
						GetExitCodeThread(threads[1], &threadIds[1]);
						TerminateThread(threads[1], threadIds[1]);
						CloseHandle(threads[1]);
						closePort();
						// LASER OFF
						// Stop galv_thread
						GetExitCodeThread(threads[2], &threadIds[2]);
						TerminateThread(threads[2], threadIds[2]);
						CloseHandle(threads[2]);

						// Laser stops in the galv_thread
						cout << "STOP LASER: "<<LaserControl(LASER_PORT, laserFile, "OFF\r")<<endl;
						closePort();

						// LASER STREAM PER SECOND OFF
						GetExitCodeThread(threads[3], &threadIds[3]);
						TerminateThread(threads[3], threadIds[3]);
						CloseHandle(threads[3]);

						//   SHUTDOWN CAMERA
						Andor_shutdown();
						//STOP LABJACK THREAD
						Sleep(LJ_EXIT_DELAY); // Labjack pause
						GetExitCodeThread(threads[0], &threadIds[0]);
						TerminateThread(threads[0], threadIds[0]);
						CloseHandle(threads[0]);

						CloseMeadowLark();       // CLOSE MEADOWLARK
						cout<<"END OF TASKFILE."<<endl;

						if (shutdown==true && debug == false){
							cout<<"Windows shutting down...!";
							system("C:\\WINDOWS\\System32\\shutdown -s");
						}
					
	return true;

}

bool laser_off(){
	// LASER OFF
	// Stop galv_thread
	GetExitCodeThread(threads[2], &threadIds[2]);
	TerminateThread(threads[2], threadIds[2]);
	CloseHandle(threads[2]);

						// Laser stops in the galv_thread
	cout << "STOP LASER: "<<LaserControl(LASER_PORT, laserFile, "OFF\r")<<endl;
	closePort();
	return true;
}

/****************************************************************************************** 
 * Function:	execute_loop
 *
 * Arguments:	vector<string>: instructions from the task file to be executed 
 *
 * Description: The instructions stored in the vector are excuted one by one.
 *				If the instruction is "LOOP_INDEF", rest of the instructions are stored 
 *				in another vector and executed indefintelyby calling this same function
 *
 * Return:		a boolean value which is false when either 'Q' or 'q' is pressed. 
 *				This is used for "LOOP_INDEF" to stop the infinite loop
 * 
 *******************************************************************************************/

bool execute_loop(vector<string> loopArray){

	cameraON = true;
	for(int i=0; i<loopArray.size(); i++){
		if(shutdown == true){
			cout<<"Env Arduino; Sys_stat =3"<<endl;
			return false;
		}
		if(_kbhit()){
			 char c = getch();
			 cout<<"---->"<<c;
			if(c== 'Q' || c == 'q'){
				cout<<"EXITING TASKS: Q was pressed!"<<endl;    // Q to quit executing
				return false;
			}
			else if (c == '1'){
				scan_mode = 1;
			}
			else if (c == '0'){
				scan_mode = 0;
				
			}
		}

		if(scan_mode == 0) cout<<"Scan Mode: NO"<<endl;
		else cout<<"Scan Mode: YES"<<endl;

		string task = loopArray.at(i);
		int pos = task.find(" ",0);
		string token1 = task.substr(0,pos);
		cout<<"TASK FILE COMMAND: "<<task<<endl;
		//cout<<"Token: "<<token1<<endl;


		/************************************TASKS*************************************/

		/////////////START LASER TASKS//////////////////////

		if(strcmpi(token1.c_str(), "LASER_ON") == 0){
			// Start Galvanometer arduino thread
			threads[2] = CreateThread(NULL, 0, Thread2, NULL, 0, &threadIds[2]);
		
		}
		else if(strcmpi(token1.c_str(), "LASER_OFF") == 0){
			LJSetPin(6, 0);
			// Stop galv_thread
			GetExitCodeThread(threads[2], &threadIds[2]);
			TerminateThread(threads[2], threadIds[2]);
			CloseHandle(threads[2]);

			// Laser stops in the galv_thread
			cout << "TURNING LASER OFF: "<<LaserControl(LASER_PORT, laserFile, "OFF\r")<<endl;
			closePort();
		}
		
		else if(strcmpi(token1.c_str(), "LASER_SETCURR") == 0){
			float count = atof(task.substr(pos+1,sizeof(task)).c_str());
			stringstream convert;
			convert<< count;
			string s = convert.str();
			current = "DIOD1:CURR "+s+"\r";
			cout<<"LASER CURRENT SET TO(but doesn't take effect right away): "<<current<<endl;
			//cout << "SET CURR: "<<LaserControl(LASER_PORT, laserFile, current)<<endl;
		}
		else if(strcmpi(token1.c_str(), "LASER_SET_PRF") == 0){
			double count = atof(task.substr(pos+1,sizeof(task)).c_str());
			stringstream convert;
			convert<< count;
			string s = convert.str();
			string qsw = "QSW:PRF "+s+"\r";
			cout << "LASER PRF: "<<LaserControl(LASER_PORT,laserFile, qsw)<<endl;
		}

		else if(strcmpi(token1.c_str(), "LASER_DIAGNOSTICS") == 0){
			string fileN = getTextFName() +"/LaserStreamDiagnostics";
			laserFile = timeTextFile((char*) fileN.c_str(), ".txt");
			cout<<"STARTING LASER DIAGNOSTICS..  "<<LaserControl(LASER_PORT,laserFile, "diag")<<endl;
		}

		//////////END LASER TASKS//////////////////////////

		else if(strcmpi(token1.c_str(), "ACQUIRE_IMAGE") == 0){
			if(exposure_flag == true){
				if(cameraON == true){
					//SET LABJACK KEY = 1
					lj_camera_name = camera_filename();

					//START ACQUIRING IMAGE
					cout<<"Waiting for Galvanometer.."<<endl;
					while(ready_to_acquire == false) {
						//Sleep(10);

						if(_kbhit()){
							char c = getch();
							if(c =='1') scan_mode = 1;
						}

					}

					LJStreamFlag = 1;
					Galv_Ready = true;
					Sleep(LJ_EXPOSURE_DELAY); // Labjackpause
					startAcquiringImage();
					Sleep(LJ_EXIT_DELAY); // Labjack pause
					//SET LABJACK KEY = 0
					LJStreamFlag = 0;
					Galv_Ready = false;
					Sleep(LJ_FLAG_DELAY); // Labjack delay after flag set to 0
					
				}
			}
			else{
				cout<<"error: CANNOT ACQUIRE IMAGE.. EXPOSURE TIME NOT SET!"<<endl;
			}
		}
		else if(strcmpi(token1.c_str(), "SHUTDOWN_CAMERA") == 0){
			if(cameraON == true){
				Andor_shutdown();
				//STOP LABJACK THREAD
				Sleep(LJ_EXIT_DELAY); // Labjack pause
				GetExitCodeThread(threads[0], &threadIds[0]);
				TerminateThread(threads[0], threadIds[0]);
				CloseHandle(threads[0]);
				exposure_flag = false;
			}
		}
		else if(strcmpi(token1.c_str(), "SET_EXPOSURE") == 0){
			if(cameraON == true){
				float count = atof(task.substr(pos+1,sizeof(task)).c_str());
				cout<<"CAMERA EXPOSURE SET TO "<<count<<endl;
				Set_Exposure_Time(count);
				exposure_flag = true;
				exposure_time = count;
			}
		}
		
		else if(strcmpi(token1.c_str(), "GAIN") == 0){
			if(cameraON == true){
				int count = atoi(task.substr(pos+1,sizeof(task)).c_str());
				cout<<"CAMERA GAIN SET TO "<<count<<endl;
				// if (Set_Gain(int)) else cout<<"Gain was not set"<<endl;
				Set_Gain(count);
			}
		}
		else if(strcmpi(token1.c_str(), "A_DELAY") == 0){
			if(cameraON == true){
				double count = atof(task.substr(pos+1,sizeof(task)).c_str());
				Set_A_Delay(count);
				cout <<"CAMERA A_DELAY SET TO "<<count<<endl;
			}
		}
		else if(strcmpi(token1.c_str(), "GATE_WIDTH") == 0){
			if(cameraON == true){
				double count = atof(task.substr(pos+1,sizeof(task)).c_str());
				cout<<"CAMERA GATE_WIDTH SET TO "<<count<<endl;
				Gate_Time(count);
			}
		}
		else if(strcmpi(token1.c_str(), "REP_RATE") == 0){
			if(cameraON == true){
				double count = atof(task.substr(pos+1,sizeof(task)).c_str());
				cout<<"CAMERA REP RATE SET TO "<<count<<endl;
				Set_IOC_Freq(count);
			}
		}
		else if(strcmpi(token1.c_str(), "CCD_TEMP") == 0){
			int count = atoi(task.substr(pos+1,sizeof(task)).c_str());
			cout<<"CCD TEMPERATURE SET TO "<<count<<endl;
			Set_CCDTemp(count);
		}
		else if(strcmpi(token1.c_str(), "LC2_RETARDANCE") == 0){
			double count = atof(task.substr(pos+1,sizeof(task)).c_str());
			cout<<"LC2_RETARDANCE SET TO "<<count<<endl;
			SetVoltage(2, lookupLCRet_Voltage(count));
			retardance = count;
		}
		else if(strcmpi(token1.c_str(), "LC1_ROTATION") == 0){
			double count = atof(task.substr(pos+1,sizeof(task)).c_str());
			cout<<"LC1 ROTATION SET TO "<<count<<endl;
			SetVoltage(1, lookupLCVolatge(count));

		}
		else if(strcmpi(token1.c_str(), "DEBUG") == 0){
			debug = true;
			cout<<"Running in Debug mode; no shutdown!"<<endl;
		}
		else if(strcmpi(token1.c_str(), "WAIT") == 0){
			int count = atoi(task.substr(pos+1,sizeof(task)).c_str());
			cout<<"WAITING.. "<<count<<"ms"<<endl;
			int c =0;
			while(c<count){
				if(_kbhit()){
					char c = getch();
					if(c== 'w' || c == 'W') break;

				}
				Sleep(100);
				c=c+100;
			}
		}
		else if(strcmpi(token1.c_str(), "TAKE_DARK_IMAGE") == 0){
			cout << "TAKE_DARK_IMAGE "<<endl;
			Gate_Time(0);
		}
		else if(strcmpi(token1.c_str(), "TAKE_NORMAL_IMAGE") == 0){
			cout << "TAKE_NORMAL_IMAGE "<<endl;
			Gate_Time(500000000);
		}

		else if(strcmpi(token1.c_str(), "LOOP_INDEF") == 0){
			cout<<"LOOP_INDEF"<<endl;
		// rest of the text file - loop defintely
			vector<string> temploopArray;
			
			for(int j=i+1; j<loopArray.size(); j++){
				temploopArray.push_back(loopArray.at(j));
			}

			bool b = true;
			while(b){
				b = execute_loop(temploopArray);
				if(shutdown == true) b = false;
				if(_kbhit()){
					char c = getch();
					if(c== 'q' || c == 'Q')		b = false;
				}
	
			}
			//system_shutdown();
			//getch();
			return true;

		}
		else{
			// Case of Invalid task file item
			cout<<"INVALID TASK at Line "<<i+1<<endl<<"Press C to Ignore and Continue or Q to quit."<<endl;
			char cont = getch();
			if(cont == 'q' || cont == 'Q') return false;

			while(!(cont== 'C' || cont == 'c')){
				cout<<"Press C to Ignore and Continue or Q to quit."<<endl;
				cont = getch();
				if(cont == 'q' || cont == 'Q') return false;
			}
		}
			
		/************************************END TASKS*************************************/

		
		LJHeaterData();          // UPDATE HEATER DATA
		
		
	}

	return true;

}