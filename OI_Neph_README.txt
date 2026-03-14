/******************************************************************* 
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project: OI NEPH (Reed Espinosa)
 * 
 * Author: Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified: 07/12/2014
 *
 * File name: README.txt
 *
 * Description: This file provides the details of all the files used and
 *			instructions about how to run the code
 * 			_README_: Read the description inside the file
 * 
 ********************************************************************/

--------------------
GENERAL
--------------------
- Jetway PC psswd: lacoumbc
- username: OI-NEPH
- psswd hint: reed

--------------------
VISUAL STUDIO FILES:
--------------------
.CPP FILES
-MAIN: OI_Neph_Main.cpp			## Reads the Task file
-OI_Neph_AndorCam.cpp			## Andor Camera Code; _README_
-OI_Neph_LabJack.cpp			## Labjack Stream Code; _README_
-OI_Neph_meadowlarkControl.cpp		## Liquid Crystal Code
-OI_Neph_LaserControl.cpp		## Laser Control Code	
-OI_Neph_LaserExecute.cpp		## Laser Execute Code
-OI_Neph_Serial_Stream.cpp 		## Environmental Arduino Stream Code
-OI_Neph_Galv_Thread.cpp		## Galvanometer Arduino Stream Code
-commonFunctions.cpp				## some common functions
-folders.cpp					## create Run folders

.H FILES
-ATMCD32D.H						## Andor Camera
-LJUD_DynamicLinking.h				## Labjack
-USBDRVD.H						## Meadowlark LC
-OINephHeader.h					## Variables

DLL FILES
-ATMCD32CS.dll					## Andor Camera
-atmcd32d.dll					## Andor Camera
-usbdrvd.dll					## Meadowlark LC

LIB FILES
ATMCD32M.LIB					## Andor Camera
usbdrvd.lib					## Meadowlark LC


--------------
ARDUINO FILES
--------------
-OI_Neph_Arduino.ino				## Arduino Control Code
-OI_Neph_Arduino_README.txt			## Read_Me for Arduino

---------------
ARDUINO DIAGRAM
---------------
Pressure Sensor (x1):
Pin 1: Vs
Pin 2: Vout
Pin 3: Gnd

Temperature Sensor (x3):
Pin 1: Vdd
Pin 2: Vout
Pin 3: Gnd

Arduino:
Gnd; 5v = Vs; Vout: A0-A7

-----------	
TASK FILES
-----------
-TASKFILE_EXAMPLE.txt				## Sample task file
-TASK_INFO.txt					## Task file rules and info


-----------
HOW TO Compile/RUN:
----------- 
-Step 1: Upload "OI_Neph_Arduino.ino" on the Arduino
-Step 2: Start Visual studio, add all the files listed, 
		and build solution
-Step 3: Go TO Release folder: ...Projects\OI_Neph_Main\
-Step 4: Run the exe file


------------
Useful Info:
------------
- .lib files sometimes need to be added to "Additional dependencies"
	under Properties->Linker-> Input
- Steps to Convert .dll to lib: http://adrianhenke.wordpress.com/2008/12/05/create-lib-file-from-dll/