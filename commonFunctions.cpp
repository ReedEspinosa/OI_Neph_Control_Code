/************************************************************************
* UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
* Project:			OI NEPH (Reed Espinosa)
* 
* Author:			Jitin Krishnan (jkrishn1@umbc.edu)
* Last Modified:	12/24/2013
*
* File name:		commonFunctions.cpp
*
* Description:		This cpp file contains some common functions that
*					can be used in other functions/files
* 
************************************************************************/

#include <iostream>
#include <time.h>
using namespace std;

// For meadowlark
double lookupLCVolatge(double);
double lookupLCRet_Voltage(double);

char* timeTextFile(char*, char*);
bool charContains(char *, char *, int, int);

//main not used; only for testing purposes
void common_main(){
	int rotation  = -10;
		cout<<"Enter rotation angle: ";
		cin>>rotation;
		cout<<endl<<"Volatge: " <<lookupLCVolatge(rotation)<<endl;
		getchar();
		getchar();
}

/********************************************************************************** 
 * Function:		lookupLCVolatge(double rotation)
 * 
 * Arguments:		double rotation: Rotation of LC in degrees
 *
 * Description:		Input the LC rotation angle in degrees and the function 
 *					returns the corresponding voltage in volt
 *
 * Return:			voltage in volt		 
 *
 **********************************************************************************/ 

double lookupLCVolatge(double rotation){
	double voltage = 1.96;

	double rotationArray[20] = {-10, 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 160, 170};
	double voltageArray[20] = {1.96, 2.02, 2.09, 2.14, 2.20, 2.30, 2.41, 2.49, 2.59, 2.72, 2.84, 2.98, 3.19, 3.37, 3.64, 3.93, 4.36, 4.89, 6.07};

	/*for(int i=0; i< 20; i++){
		cout<<rotationArray[i]<<" -- "<< voltageArray[i]<<endl;
	}*/

	int rot = rotation/10; 

	if(rotation < -10 || rotation > 170){
		cout<<"Error: Rotation angle should be greater than -10 and less than 170.\nReturning Volatage = "<<voltage<<endl;
	}
	else if(rotation == (rot*10))
		voltage =  voltageArray[rot +1];
	else{
		double temp = rotation - (rot*10);
		voltage = voltageArray[rot+1] + ((voltageArray[rot+2] - voltageArray[rot+1]) / (10/temp));
	}


	return voltage;
}

/********************************************************************************** 
 * Function:		lookupLCRet_Voltage(double wave)
 * 
 * Arguments:		double wave: number of waves. 532nm = 1 wavelength
 *
 * Description:		Input the LC retardnce in waves and the function 
 *					returns the corresponding voltage in volt
 *
 * Return:			voltage in volt		 
 *
 **********************************************************************************/ 

double lookupLCRet_Voltage(double wave){
	double voltage = 10;

	double retArray[33] = {-40, -20, 0, 20, 40, 60, 80, 100, 120, 140, 160, 180, 200, 220, 240, 260, 280, 300, 320, 340, 360,
		380, 400, 420, 440, 460, 480, 500, 520, 540, 560, 580, 600 };
	double voltageArray[33] = {10, 8, 6.875, 6.0, 5.125, 4.5, 4.125, 3.750, 3.625, 3.375, 3.250, 3.125, 3.0, 2.875, 2.750, 2.625,
		2.563, 2.5, 2.375, 2.313, 2.281, 2.250, 2.167, 2.083, 2.0, 1.958, 1.917, 1.875, 1.833, 1.792, 1.750, 1.6875, 1.625 };

	/*for(int i=0; i< 20; i++){
		cout<<rotationArray[i]<<" -- "<< voltageArray[i]<<endl;
	}*/

	double retardance= wave * 532;
	cout<<endl<<"Retardance: "<<retardance<<endl;
	int ret = retardance/20; 

	if(retardance < -40 || retardance > 601){
		cout<<"Error:  Out of range.\nReturning Volatage = "<<voltage<<endl;
	}
	else if(retardance == (ret*20))
		voltage =  voltageArray[ret +2];
	else{
		double temp = retardance - (ret*20);
		voltage = voltageArray[ret+2] + ((voltageArray[ret+3] - voltageArray[ret+2]) / (20/temp));
	}


	return voltage;
}


/*******************************************************************************************
 * Function:	timeTextFile(char* prefix, char* postfix)
 *
 * Arguments:	prefix:		identifier for what is streaming from
 *				postfix:	file type
 *
 * Description: This function creates a distinguishable filename depending on the current time,
 *				streaming instrument, and file type
 *
 * Return:		filename (char *)
 * 
 ********************************************************************************************/

char* timeTextFile(char* prefix, char* postfix){

	//Current Time and date
		time_t now = time(0);

		char* dt = (char *) malloc(100);
		for(int i=0; i<100; i++){
			dt[i] = NULL;
		}
		
		strcat(dt,prefix);
		
		char *nowTime = ctime(&now);

		strcat(dt,nowTime);

		 for(int i=0; i<100;i++){
			if((int)dt[i] == 32 || (int)dt[i] == 10 || (int)dt[i] == 58) dt[i] = '_';
			if(dt[i] == NULL){
				dt[i] = '\0';
				break;
			}
		}
		strcat(dt,postfix);
		//cout<<endl<<dt<<endl;
		return dt;
}


/*******************************************************************************************
 * Function:	charContains(char*,char*,int,int)
 *
 * Arguments:	char *, char *, int, int : Two arrrays pointers and their correspoding sizes
 *
 * Description: This function checks if an array is a subsequence of another
 *
 * Return:		1 if second array sequence is found in the first array and 0 if not
 * 
 ********************************************************************************************/

bool charContains(char *a, char *b, int sizeA, int sizeB){
	for(int i=0; i<(sizeA-1); i++){
		for(int j=0; j<(sizeB-1); j++){
			if((i+j) < (sizeA-1)){
				if(j==(sizeB-2) && a[i+j] == b[j] ) return true;
				if(a[i+j] != b[j]){
					break;
				}
			}
		}
	}
	return false;

}