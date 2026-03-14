/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	04/24/2014
 *
 * File name:		LaserControl.cpp
 *
 * Description:		Laser Control; Before sending a command to the laser to execute,
 *					checks whether the laser is available or not		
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

//const int clock_offset = 10000;

//LASER GLOBAL VARIABLES
bool laser_in_use = false;

//Local variable to check if sleep is 0 and temp is safe
bool laserSleeping = false;
string laserResponse;

//LASER EXECUTE
extern string Command_Laser(CString, char*, string);

// LABJACK HEAT DATA
extern string HeatData;

// INTERNAL METHODS
string LaserControl(CString, char*, string);	// Read/Write from/to the specified port

/****************************************************************************************** 
 * Function:	LaserControl
 *
 * Arguments:	CString: Specifying which port to read from
 *				Char * : The name of the text file to write to
 *				string : laser command
 *
 * Description: send commands to laser and receive the results
 *
 * Return:		string; print "ERROR" if problems present with the port
 * 
 *******************************************************************************************/

string LaserControl(CString PortSpecifier, char * dt, string command)
{
	// Point to take laser out of sleep mode
	string safeTemp = "38.0degC";

	string result = "-NULL-";

	// LOOP: COMMAND TO RETRIEVE LASER STATUS PER SECOND
	if(command.compare("loop")==0){
		string commands[7] = {"READ:PENER?\r","READ:DIOD1:CURR?\r","READ:QSW:PRF?\r","READ:DIOD1:TEMP?\r", "READ:SHG:TEMP?\r","MODE:SLEEP?\r","READ:HEAD:BAS:TEMP?\r"};
		for(int i=0; true; i++){
			//cout<<"###new loop###"<<endl;
			while(laser_in_use == true){
				Sleep(10);
			}
			laser_in_use = true;
			clock_t t1 = clock(); 
			fstream pFile;
			pFile.open(dt, std::ofstream::out | std::ofstream::app);
			time_t now = time(0);
			//char *nowTime = ctime(&now);
			pFile<<now<<",";
			pFile.close();
			for(int i=0; i<7; i++){

				laserResponse = Command_Laser(PortSpecifier, dt, commands[i]);
				pFile.open(dt, std::ofstream::out | std::ofstream::app);
				pFile<<",";
				pFile.close();
				
				// Check if the laser is taking a nap
				if (i==5 && laserResponse.compare("1")==0){
					laserSleeping = true;
				}
				
			}
			
			// inform user of laser status through cout
			if (laserSleeping){
				cout << "LASER IN SLEEP MODE - head temperature: " << laserResponse << endl;
			} else if(i%10){
				cout << "Laser head temp - " << laserResponse << endl;
			}

			clock_t t2 = clock();
			while(t2-t1 < 1000){
				Sleep(10);
				t2 = clock();
			}
			
			pFile.open(dt, std::ofstream::out | std::ofstream::app);
			pFile<<"heater,"<<HeatData<<endl;
			pFile.close();
			laser_in_use = false; // set laser not in use 
			if (laserSleeping && laserResponse.compare(safeTemp)==0){
				cout << "Laser has cooled to " << safeTemp <<". Exiting Sleep mode..." <<endl;
				LaserControl(PortSpecifier, dt, "MODE:SLEEP 0\r");
				laserSleeping = false;
			}
				
			Sleep(10); //
		}
	}

	// DIAG: COMMAND TO RETRIEVE LASER DIAGNOSTICS; RUNS WHENEVER MENTIONED IN TASK FILE
	else if(command.compare("diag")==0){
		// IF the laser is in use THEN wait for 10ms
		while(laser_in_use == true){
			Sleep(10);
		}
		laser_in_use = true;
		string commands[13] = {"*STB?\r", "STAT:COND:CMD?\r","STAT:COND:SYST?\r","STAT:COND:EVEN?\r","STAT:COND:OPER?\r", "STAT:COND:SYST:PARSET?\r","STAT:COND:SYST:HEAD?\r",
			"STAT:COND:SYST:PSUPPLY?\r","STAT:COND:SYST:TCOUNT?\r","STAT:COND:SYST:APORT?\r","STAT:COND:SYST:DIOD1?\r","STAT:COND:SYST:COMPAT?\r","STAT:COND:SYST:SOFT?\r",};
			fstream pFile;
			pFile.open(dt, std::ofstream::out | std::ofstream::app);
			time_t now = time(0);
			char *nowTime = ctime(&now);
			pFile<<endl<<"DIAGNOSTICS Time stamp: "<<nowTime<<endl;
			pFile.close();
			for(int i=0; i<13; i++){
				Command_Laser(PortSpecifier, dt, commands[i]);
			}
			laser_in_use = false;
	}

	// DIRECT LASER COMMANDS TO EXECUTE
	else{
		// IF the laser is in use THEN wait for 10ms
		while(laser_in_use == true){
			Sleep(10);
		}
		
		laser_in_use = true;
		result = Command_Laser(PortSpecifier, dt, command);
		cout<<"LASER OUTPUT: "<<command<<" = "<<result;
		laser_in_use = false;
	}
	return result;


} 