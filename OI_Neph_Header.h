/***********************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project:			OI NEPH (Reed Espinosa)
 * 
 * Author:			Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified:	07/09/2014
 *
 * File name:		OI_Neph_Header.h
 *
 * Description:		Contains all CONSTANTS 		
 * 
 ************************************************************************/
#ifndef OINEPHHEADER_H
#define OINEPHHEADER_H

////////////CAMERA////////////////////
#define EXPOSURE_TIME 1.0			// (Used in OI_Neph_AndorCam.cpp)
////////////CAMERA////////////////////

////////////LabJack///////////////////
//LabJack Streaming CONSTANTS (not in use) in OI_Neph_LabJack.cpp//
#define LJ_MAX_NUM_CHANNELS 16		
#define NUM_CHANNELS 8			// Numchannels should be the number of ones in STREAM[]
#define SCANSECS 1					
#define BUFSECS 10*SCANSECS		// This seems to be big enough but for many samples, might need to be bigger
								// the execution time of the while loop at line 216 in OI_Neph_LabJack.cpp is APPROX 25ms
#define SCANRATE 100.0			// (Hertz) TRUE SCANRATE should be greater than 1 / EXECUTION TIME

const int STREAM[] = {1,1,1,1,1,1,1,1}; // (used in OI_Neph_LabJack.cpp)
//char*CH_NAME[] = {"FiO0","FiO1","FiO2","FiO3","FiO4","FiO5","FiO6","FiO7","FiO8","FiO9","FiO10","FiO11","FiO12","FiO13","FiO14","FiO15"};
#define LJ_FLAG_DELAY 100.0		// (ms) greater than execution time; (used in OI_Neph_main.cpp)
#define LJ_EXPOSURE_DELAY 100.0 // between labjack streaming and image acquisition; (used in OI_Neph_main.cpp)
#define LJ_EXIT_DELAY 100.0		// between labjack streaming and image acquisition; (used in OI_Neph_main.cpp)
#define FiO2_theshold 0.0       // FiO2 threshold
////////////LabJack///////////////////

///////////LASER///////////
#define LASER_PORT "COM1"		//(used in OI_Neph_main.cpp)
#define CURRENT_LOW "DIOD1:CURR 1.5\r" //(used in OI_Neph_main.cpp, OI_NephLaserExecute.cpp)
///////////LASER///////////

///////ARDUINO PORTS (used in OI_Neph_main.cpp)//////////////
#define ENV_ARDUINO_PORT "COM6"
#define GAL_ARDUINO_PORT "COM4"
///////ARDUINO PORTS//////////////

#endif