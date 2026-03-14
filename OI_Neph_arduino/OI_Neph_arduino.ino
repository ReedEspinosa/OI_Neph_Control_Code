/******************************************************************* 
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project: OI NEPH (Reed Espinosa)
 * 
 * Author: Jitin Krishnan (jkrishn1@umbc.edu)
 * Last Modified: 08/09/2013
 *
 * File name: OI_Neph_Arduino.ino
 *
 * Description: Control Code
 * 
 ********************************************************************/

//PIN numbers                                                                                                                                                                                                                                                                                                                                                                                                                                                                  //PINS
int ledPin = 13; //Digital OUT
int powerRelayPin = 10; //Digital OUT
int computerPowerPin = 12; // Computer Switch
int interlockRelayPin = 3; //Digital OUT
int temp1Pin = 0, temp2Pin = 1, temp3Pin = 2, presPin = 7; //Analog In
int galvanometerPin = 4; //Digital INPUT

//Status Variables
int system_status, laser_status;

//Sensor Variables
int temp1_start, temp1_warn, temp1_shutdown;
int temp2_start, temp2_warn, temp2_shutdown;
int temp3_start, temp3_warn, temp3_shutdown;
int pres_start, pres_warn, pres_shutdown;
int streamText;
boolean debugMode = false;

float pressure, temperature1, temperature2, temperature3;

//Time Variables
signed long current_time, stream_time, interval, comp_start_time, warn_time, max_bootup, max_shutdown;

//Other variables
int boot_count; //number of times the computer reboots

//Boolean variables
int computer_running, laser_safe, stream; //Stream = 1 => input stream is "1" Stream = 0 => input stream is something else

// the setup routine runs once when you press reset:
void setup() {  

  //Power Relay pins
  pinMode(powerRelayPin, OUTPUT); // setup power relay pin
  pinMode(computerPowerPin, OUTPUT); // setup computer power pinmode
  digitalWrite(powerRelayPin, LOW); // set relay pin to low
  digitalWrite(computerPowerPin, LOW); // set computer power pin to low
  
  //Interlock Relay pin
  pinMode(interlockRelayPin, OUTPUT); 
  digitalWrite(interlockRelayPin, LOW);
  
  //Led Pin
  pinMode(ledPin, OUTPUT);
  
  //Galvanometer Pin
  pinMode(galvanometerPin, INPUT);
  
  //set system status and laser status off 
  system_status = 0; //1->starting, 2->on, 3->shutting down, 4->error
  laser_status = 0; //0->off, 1->on
  
  //initializing variables
  temp1_start = 40, temp1_warn = 45, temp1_shutdown = 50;
  temp2_start = 40, temp2_warn = 45, temp2_shutdown = 50;
  temp3_start = 40, temp3_warn = 45, temp3_shutdown = 50;
  pres_start = 12, pres_warn = 10, pres_shutdown = 7;
  boot_count = 0, computer_running = 0, laser_safe = 0;
  current_time = 0, stream_time = -10000000, interval = 5000; //Make sure interval must be less than 10,000
  max_bootup = 300000, max_shutdown = 120000; //im assuming this is the amount of time it takes the computer to boot and shutdown
  comp_start_time = 0, warn_time = 0; 
  stream = 0; //Stream = 1 => input stream is "1" Stream = 0 => input stream is something else
  
  // initialize serial communication with baud rate of 9600
  Serial.begin(9600);
}

void printInfo() {
  Serial.print("Current time = ");
  Serial.print(current_time);
  Serial.print(" | Stream time = ");
  Serial.print((current_time - stream_time));
  Serial.print(" | interlock relay pin = ");
  Serial.print(digitalRead(interlockRelayPin));
  Serial.print(" | Galvo safe pin = ");
  Serial.print(digitalRead(galvanometerPin));
  Serial.print(" | laser safe = ");
  Serial.print(laser_safe);
  Serial.print(" | boot count = ");
  Serial.print(boot_count);
  Serial.print(" | sys stat = ");
  Serial.print(system_status);
  Serial.print(" | T1 = ");
  Serial.print(temperature1);
  Serial.print(" | T2 = ");
  Serial.print(temperature2);
  Serial.print(" | T3 = ");
  Serial.print(temperature3);
  Serial.print("| P = ");
  Serial.print(pressure);
  Serial.println();
  
}
  
// the loop routine runs over and over again forever:
void loop() {
  
  //Pressure and temperature analog inputs:
  float presSensor = analogRead(presPin);
  float temp1Sensor = analogRead(temp1Pin);
  float temp2Sensor = analogRead(temp2Pin);
  float temp3Sensor = analogRead(temp3Pin);
  
  //Convert to Voltage
  float pres = presSensor * 5.0 / 1023;
  float temp1 = temp1Sensor * 5.0 / 1023;
  float temp2 = temp2Sensor * 5.0 / 1023;
  float temp3 = temp3Sensor * 5.0 / 1023;
  
  //Convert to Pressure and Temperature in psi and celcius respectively
  pressure = (pres - 0.1 * 5) * 30 / (0.8 * 5);
  temperature1 = (temp1 * 1000 - 400) / 19.53;
  temperature2 = (temp2 * 1000 - 400) / 19.53;
  temperature3 = (temp3 * 1000 - 400) / 19.53;


  //galvanometer_ok
  //Serial.println(digitalRead(galvanometerPin));
  
  //Time since the Arduino board began running the current program
  current_time = millis();
  
  /*Serial.print("current_time: ");
  Serial.println(current_time);
  Serial.print("stream_time: ");
  Serial.println(stream_time);*/
  
  while (Serial.available() > 0){
    //Serial.println("Stream is availbale!");
    //Serial.println(Serial.read());
   streamText = Serial.read(); 
   if (streamText == 57){
     Serial.println("***** ENTERING DEBUG MODE - SYSTEM WILL NOT SHUT DOWN AUTOMATICALLY *****");
     Mode = true;
   }     
   stream_time = millis();
  }
  
  
  printInfo();
  
  //get stream time and stream = value
  if( (current_time - stream_time) < interval && (system_status == 1 || system_status == 2) ){
        computer_running = 1;
        laser_safe = 1;
  }
  else{
        computer_running = 0;
        laser_safe = 0;
  }
  
  if(system_status == 0 && boot_count < 5){ // system needs to be activated if environment is safe
        if(temperature1 < temp1_start && temperature2 < temp2_start && temperature3 < temp3_start && pressure > pres_start){
            
            // Turn on Computer
            digitalWrite(computerPowerPin, HIGH);
            delay(1000);
            digitalWrite(computerPowerPin, LOW);
            
            // Turn on Power Supplies
            digitalWrite(powerRelayPin, HIGH); //set "power Relay pin" to digital high
            
            
            system_status = 1;
            digitalWrite(ledPin, HIGH); //turn led on
            comp_start_time = current_time; //(does the arduino have a clock?)
            boot_count++;
        }
        
  }
  else if (system_status == 0  && boot_count == 5) // to many boot failures, permanent shutdown
        system_status = 4;
        
  else if (system_status == 1 && !debugMode){ // check if all is safe while computer is booting
        if ( temperature1 > temp1_shutdown || temperature2 > temp2_shutdown || temperature3 > temp3_shutdown || pressure < pres_shutdown || (current_time - comp_start_time) > max_bootup){
          
          if(pressure < pres_shutdown) boot_count = 5; //new code Aug 9

          //set "power Relay pin" to digital low
          digitalWrite(powerRelayPin, LOW); 

	  // turn off computer
	  digitalWrite(computerPowerPin, HIGH);
          delay(5000);
          digitalWrite(computerPowerPin, LOW);

          system_status = 0;
          digitalWrite(ledPin, LOW); //turn led off
          delay (10000); //wait 10 seconds 
        }
        else if( computer_running == 1){
          //Serial.println("Computer is Running!");
            system_status = 2;
        }
  }
  
  else if( system_status == 2  && !debugMode) { // check if unsafe while running
        if (laser_safe == 1 && digitalRead(galvanometerPin)== 1 && laser_status == 0){
            digitalWrite(interlockRelayPin, HIGH); //set interlock Relay pin to digital high
            laser_status = 1;
        }
        else if (laser_status == 1 && (laser_safe == 0 || (digitalRead(galvanometerPin)== 0)) ){
            digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
            laser_status = 0;
        }
        
        if (temperature1 > temp1_shutdown || temperature2 > temp2_shutdown || temperature3 > temp3_shutdown || pressure < pres_shutdown) { // environment unsafe, shutdown NOW
        
          if(pressure < pres_shutdown) boot_count = 5; //new code Aug 9
          
          digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
          laser_status = 0;
          //set "power Relay pin" to digital low
          digitalWrite(powerRelayPin, LOW); 
          
          // turn off computer
          digitalWrite(computerPowerPin, HIGH);
          delay(5000);
          digitalWrite(computerPowerPin, LOW);
          
          system_status = 0;
          digitalWrite(ledPin, LOW); //turn led off
          delay (10000); //wait 10 seconds
        } 
        
        else if ( computer_running == 0) { // computer not responding, give warning and shutdown (laser interlock should already be off)
            Serial.println("SHUTDOWN  - no response");
            warn_time = current_time;
            system_status = 3;
        }
        else if (temperature1 > temp1_warn){ // temp too high, give warning and shutdown 
            Serial.println("SHUTDOWN - temp1 high"); 
            warn_time = current_time;
            system_status = 3;
            digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
            laser_status = 0;
        }
        else if (temperature2 > temp1_warn) { // temp too high, give warning and shutdown 
            Serial.println("SHUTDOWN - temp2 high");
            warn_time = current_time;
            system_status = 3;
            digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
            laser_status = 0;
        }
        else if (temperature3 > temp3_warn){ // temp too high, give warning and shutdown 
            Serial.println("SHUTDOWN - temp3 high");
            warn_time = current_time;
            system_status = 3;
            digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
            laser_status = 0;
        }
        else if (pressure < pres_warn){ // temp too high, give warning and shutdown 
            Serial.println("SHUTDOWN - pres too low");
            warn_time = current_time;
            system_status = 3;
            digitalWrite(interlockRelayPin, LOW); //set interlock Relay pin to digital low
            laser_status = 0;
            boot_count = 5; //new code Aug 9
        }
        
  }
  
  else if (system_status == 3){ // waiting to shutdown 
        if (temperature1 > temp1_shutdown || temperature2 > temp2_shutdown || temperature3 > temp3_shutdown || pressure < pres_shutdown || (current_time - warn_time) > max_shutdown){  
          
          if(pressure < pres_shutdown) boot_count = 5; //new code Aug 9
          
          //set "power Relay pin" to digital low         
          digitalWrite(powerRelayPin, LOW); 
          
          // turn off computer
        	    digitalWrite(computerPowerPin, HIGH);
          delay(5000);
          digitalWrite(computerPowerPin, LOW);
          
          system_status = 0;
          digitalWrite(ledPin, LOW); //turn led off
          delay(10000); //wait 10 seconds 
        }
  }
    
    else if (system_status == 4){ //flash led and do nothing
        if( digitalRead(ledPin) == 1) // led is on
           digitalWrite(ledPin, LOW); //turn led off
        else
            digitalWrite(ledPin, HIGH); //turn led on 
        delay(1000); //wait 1 second 
    }
  
  delay(100);        // delay in between reads for stability
}

