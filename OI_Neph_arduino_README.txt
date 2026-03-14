/****************************************************************
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project: OI NEPH (Reed Espinosa)
 * 
 * Author: Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified: 06/25/2013
 *
 * File name: OI_Neph_Arduino_README.txt
 *
 * Description: READ_ME FOR ARDUINO CONTROL CODE
 * 
 *****************************************************************/
 
##PIN NUMBERS##

LEDPIN: 13 : DIGITAL OUT
POWER RELAY PIN: D2 : DIGITAL OUT
INTERLOCK RELAY PIN: D3 : DIGITAL OUT

TEMPERATURE SENSOR 1: A0 : ANALOG OUT
TEMPERATURE SENSOR 2: A1 : ANALOG OUT
TEMPERATURE SENSOR 3: A2 : ANALOG OUT
PRESSURE SENSOR: A7 : ANALOG OUT


##CONTROL VARIABLES##

TEMPERATURE START: 40 DEG CELCIUS
WARNING TEMPERATURE: 45 DEG CELCIUS
SHUTDOWN TEMPERATURE: 50 DEG CELCIUS

PRESSURE START: 12 PSI
WARNING PRESSURE: 10 PSI
SHUTDOWN PRESSURE: 7 PSI

/* interval: time in milliseconds between current time and stream time (last time aN input occured)
 * Make sure interval must be less than 10,000
 */
INTERVAL: 5000

MAX_BOOTUP: 300000

MAX_SHUTDOWN: 120000

MAX_BOOT_COUNT: 5


##INPUT TO STREAM##

"1" : SAFE TO TURN ON THE LASER
ANYTHING ELSE: LASER OFF

##SYSTEM STATUS##

0: SYSTEM NOT ACTIVATED
1: SYSTEM ACTIVATED 
2: SYSTEM ACTIVATED AND COMPUTER IS RUNNING
3: WAITING TO SHUTDOWN
4: SHUTDOWN

