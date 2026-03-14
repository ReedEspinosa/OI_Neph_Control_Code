/************************************************************************
* UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
* Project:			OI NEPH (Reed Espinosa)
* 
* Author:			Jitin Krishnan (jkrishn1@umbc.edu)
* Last Modified:	02/27/2014
*
* File name:		folders.cpp
*
* Description:		Creates a unique folder for each run and also creates 
*					text and image folders within the run folder
* 
************************************************************************/

#include <iostream>
#include <ctime>
#include <string>
#include <sstream>
#include <direct.h>
using namespace std;

string createFolders();
string fileName = "";
string intToString(int);
string doubleToString(double);
string floatToString(float);
string getRunFName();
string getTextFName();
string getImgFName();

string intToString(int a){
	stringstream y;
	y << a;
	string temp_int = y.str();
	return temp_int;
}
string doubleToString(double a){
	stringstream y;
	y << a;
	string temp_double = y.str();
	return temp_double;
}

string floatToString(float a){
	stringstream y;
	y << a;
	string temp_double = y.str();
	return temp_double;
}

string getRunFName(){
	return fileName;
}
string getTextFName(){
	return (fileName +"/text_data");
}
string getImgFName(){
	return (fileName +"/images");
}

string createFolders()
{
   // current date/time based on current system
   time_t now = time(0);
   fileName = "Run_Folder/Run_";
   //cout << "Number of sec since January 1,1970:" << now << endl;

   tm *ltm = localtime(&now);
   char* dt = ctime(&now);

   /* print various components of tm structure.
   cout << "---------\nYear: "<< 1900 + ltm->tm_year << endl;
   cout << "Month: "<< 1 + ltm->tm_mon<< endl;
   cout << "Day: "<<  ltm->tm_mday << endl;
   cout << "Time: "<< 1 + ltm->tm_hour << ":";
   cout << 1 + ltm->tm_min << ":";
   cout << 1 + ltm->tm_sec << endl;
   cout << "---------\n";*/
   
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
  fileName = fileName + char_sec;

  //string newC = "c:/";
   mkdir(fileName.c_str());
   string img = fileName+"/images";
   mkdir(img.c_str());
   string txt = fileName+"/text_data";
   mkdir(txt.c_str());
   string txt2 = fileName+"/text_data/d1";
   mkdir(txt2.c_str());
   string txt3 = fileName+"/text_data/d2";
   mkdir(txt3.c_str());

   return fileName;
}