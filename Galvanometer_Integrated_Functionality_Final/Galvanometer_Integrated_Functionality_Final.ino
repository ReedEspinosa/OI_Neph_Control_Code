/******************************************************************* 
 * UMBC: Laboratory for Aerosols, Clouds, and Optics (LACO)
 * Project: OI NEPH (Reed Espinosa)
 * 
 * Author: Daniel Christner (D.C@umbc.edu)
 * Last Modified: 06/26/2014
 *
 * File name: mirror_ctrl_square_search.ino
 *
 * Description: controls laser search patter and beam tracking
 *
 * WARNING - DO NOT ADD ADDITIONAL OUTPUT FUNCTIONS, USE THE ONES ALREADY COMMENTED
 * OUT IN THE CODE. FAILURE TO DO THIS MAY CAUSE OVERFLOW OF THE SERIAL BUFFER
 * AND SYSTEM FAILURE.
 ********************************************************************/

//sets the initial startup delay time (in milliseconds)
int delay_time = 5000;
int scans;
unsigned long lostTime;
int firstLost = true;

//initializes the last "known" Pos_X and Pos_Y to 32000, 32000 (0, 0)
unsigned int Initial_X = 32400;
unsigned int Initial_Y = 14000;

//Initializes Pos_X and Pos_Y to 32000, 32000 (0, 0)
unsigned int Pos_X = Initial_X;
unsigned int Pos_Y = Initial_Y;

//preallocates Signal_X and Signal_Y, these will be read from analog
//pins 2 and 3 respectively
int Signal_X;
int Signal_Y;

//sets the combined signal threshold for position sensor
int threshold = 440;

//tested X and Y sensor outputs at (0, 0)
int centerX = 509; 
int centerY = 509;

//single X and Y step values
int stepX = 3;
int stepY = stepX;

//sets scale factor for step size over varying beam travel path lengths
int Scale_factor = 80;

//preallocates Signal, will be read from analog pin 0
int Signal;
int foundOnce;
int minThreshold = 0;  //this needs changed to a real values
int maxThreshold = 1000; //this needs changed to a real value

void initialize() {
	Serial.print("\n\e[KInitializing...\e[K\r\n");
	scans = 0;
        foundOnce  = 0;
        firstLost = true;
        int countDots = 0;
	String waiting = "Waiting for CTS from lab-jack.";
	while((PINF & _BV (6)) == 0) { 
		Serial.print("\e[K");
		Serial.print(waiting);
		if (countDots > 5) {
                  waiting = "Waiting for CTS from lab-jack.";
                  countDots = 0;
                }
                else {
                  waiting += ".";
                  countDots++;
                }
		Serial.print("\e[K\r"); 
		delay(500);
	}
	openInterlock();
	checkPower();
        
	openShutter();

}

void openInterlock() {
	//interlock pin goes high, lab-jack pin goes high to tell computer it is ok
	//to turn on laser
    PORTE |= _BV(3); //digitalWrite(5, HIGH)
    PORTH |= _BV(3); //digitalWrite(6, HIGH)
    Serial.print("\n\e[KClosing interlock, sending 'CTF' to Lab-jack...\e[K\r\n");
    delay(400);
	
	
}

void checkPower() {
	//check the power of the laser using an analog pin
	//check how to bitwise read an analog pin
	int countDots = 0;
        String waiting = "Detecting laser power level, please wait.";
	while (analogRead(A7) < minThreshold || analogRead(A7) > maxThreshold) { 
		Serial.print("\e[K");
		Serial.print(waiting);
		Serial.print("\e[K\r"); 
		if (countDots > 5) {
                  waiting = "Detecting laser power level, please wait.";
                  countDots = 0;
                }
                else {
                  waiting += ".";
                  countDots++;
                }
		delay(300);
	}
    
    Serial.print("\e[KPower level ok, waiting to open shutter...\e[K\r\n\e[KPower level:");
    Serial.print(analogRead(A7));
    Serial.print("\e[K\r\n");
    delay(5000);
    Serial.print("\e[KPower Level:\e[K");
    Serial.print(analogRead(A7));
    Serial.print("\e[K\r\n");

}

void openShutter() {
	//open shutter by sending digital pin 4 high
	PORTG |= _BV (5); //digitalWrite(4, HIGH);
	Serial.print("\e[KShutter Open...\e[K\r\n");
}

void setup() {
  //initializes serial port (default baud rate is 9600)
  Serial.begin(9600);
  Serial.print("\e[?25l");
  Serial.print("\e[2J");
  
  //delays 4 seconds to give galvanometer time to initialize
  for (int wait=0; wait<=(delay_time/1000); wait++) {
    delay(1000);
    Serial.print("Allowing galvanometer to initialize: ");
    Serial.print(((delay_time - wait*1000)/1000));
    Serial.print("\r");
    
  }
  
  //Sets the system controller pins as outputs 
  //DDRG  |= 0b00000111;  
  //DDRD  |= 0b10000000;
  DDRG |= _BV(0); //pinMode(41, OUTPUT)
  DDRG |= _BV(1); //pinMode(40, OUTPUT)
  DDRG |= _BV(2); //pinMode(39, OUTPUT)
  DDRD |= _BV(7); //pinMode(38, OUTPUT)
  
  //outputs from galvanometer
  //output to open interlock
  DDRE |= _BV(3); //pinMode(5, OUTPUT)
  //output to open shutter
  DDRG |= _BV(5); //pinMode(4, OUTPUT)
  //output to labjack/computer (beam found)
  DDRH |= _BV(4); //pinMode(7, OUTPUT);
  //add addition digital output pin to lab-jack (CTF Laser)
  DDRH |= _BV(3); //pinMode(6, OUTPUT);
  
  //inputs to galvanometer
  //input pin from labjack for "clear to scan"
  DDRF &= ~_BV(6); //pinMode(A6, INPUT);
  //Analog pin 7 is used to check laser power
  
  //Initialize the motor controller
  //PORTG |= 0b00000011;
  PORTG |= _BV(0); //digitalWrite(41, HIGH)
  PORTG |= _BV(1); //digitalWrite(40, HIGH)
  
  //Set R/W low  
  PORTD &= ~_BV (7); //digitalWrite(38, LOW)
  
  // Set LDAC low
  PORTD &= ~_BV (7); //digitalWrite(39, LOW)
  
  //Set the minor galvometer's high and low bytes to all outputs
  //Minor galvometer uses Port A and Port C
  //DDRA |= 0b11111111; // pinMode (22, OUTPUT) - pinMode (29, OUTPUT)
  //DDRC |= 0b11111111; // pinMode (30, OUTPUT)  pinMode (37, OUTPUT)
  DDRA |= _BV (0); //pinMode(22, OUTPUT)
  DDRA |= _BV (1); //pinMode(23, OUTPUT)
  DDRA |= _BV (2); //pinMode(24, OUTPUT)
  DDRA |= _BV (3); //pinMode(25, OUTPUT)
  DDRA |= _BV (4); //pinMode(26, OUTPUT)
  DDRA |= _BV (5); //pinMode(27, OUTPUT)
  DDRA |= _BV (6); //pinMode(28, OUTPUT)
  DDRA |= _BV (7); //pinMode(29, OUTPUT)
  DDRC |= _BV (7); //pinMode(30, OUTPUT)
  DDRC |= _BV (6); //pinMode(31, OUTPUT)
  DDRC |= _BV (5); //pinMode(32, OUTPUT)
  DDRC |= _BV (4); //pinMode(33, OUTPUT)
  DDRC |= _BV (3); //pinMode(34, OUTPUT)
  DDRC |= _BV (2); //pinMode(35, OUTPUT)
  DDRC |= _BV (1); //pinMode(36, OUTPUT)
  DDRC |= _BV (0); //pinMode(37, OUTPUT)

  //Set the major galvometer's high and low bytes to all outputs
  //Major galvometer uses Port K and Port L
  //DDRK |= 0b11111111; //pinMode (A8, OUTPUT) - pinMode (A15, OUTPUT);
  //DDRL |= 0b11111111; //pinMode (42, OUTPUT) - pinMode (49, OUTPUT);
  DDRK |= _BV (0); //pinMode(A8, OUTPUT)
  DDRK |= _BV (1); //pinMode(A9, OUTPUT)
  DDRK |= _BV (2); //pinMode(A10, OUTPUT)
  DDRK |= _BV (3); //pinMode(A11, OUTPUT)
  DDRK |= _BV (4); //pinMode(A12, OUTPUT)
  DDRK |= _BV (5); //pinMode(A13, OUTPUT)
  DDRK |= _BV (6); //pinMode(A14, OUTPUT)
  DDRK |= _BV (7); //pinMode(A15, OUTPUT)
  DDRL |= _BV (7); //pinMode(42, OUTPUT)
  DDRL |= _BV (6); //pinMode(43, OUTPUT)
  DDRL |= _BV (5); //pinMode(44, OUTPUT)
  DDRL |= _BV (4); //pinMode(45, OUTPUT)
  DDRL |= _BV (3); //pinMode(46, OUTPUT)
  DDRL |= _BV (2); //pinMode(47, OUTPUT)
  DDRL |= _BV (1); //pinMode(48, OUTPUT)
  DDRL |= _BV (0); //pinMode(49, OUTPUT)

  //I'm not sure what this pin is, there's no documentation here (can this be used further up as an output pin)
  DDRE &= ~_BV (0);//pinMode(0, INPUT)
  initialize();
  
}

//Delays for 3 cycles at 16 Mhz
void wait() {
  __asm__("nop\n\t""nop\n\t""nop\n\t");

}

//Delays for 3*x cycles at 16 Mhz
void waitMore(unsigned long x) {
  for (unsigned long i=0; i<x; i++) {
    wait();
  
  }

}

//Prints debugging information to screen via serial interface
void printPos() {
  String outData = "X = ";
  outData += String(Pos_X);
  outData += " | Y = ";
  outData += String(Pos_Y);
  outData += " | Diode = ";
  outData += String(analogRead(A7));
  outData += " | signal = ";
  outData += String(analogRead(0));
  outData += " | signalX = ";
  outData += String(analogRead(2));
  outData += " | signalY = ";
  outData += String(analogRead(3));
  outData += "\e[J\r";
  Serial.print(outData);
  delay(50);
  
}

//changes the x position of the beam 
void changeX(unsigned int X, unsigned long cycles) {
  //write pin high to ready for change
  PORTG |= _BV(0);
  waitMore(2);
  //low byte high byte write
  PORTK = lowByte(X);
  PORTL = highByte(X);
  waitMore(2);
  //write pin low to complete change
  PORTG &= ~_BV(0);
  //give the mirror time to move
  waitMore(cycles);
  
}

//changes the y position of the beam
void changeY(unsigned int Y, unsigned long cycles) {
  //write pin high to ready for change
  PORTG |= _BV(0);
  waitMore(3);
  //low byte high byte write
  PORTA = lowByte(Y);
  PORTC = highByte(Y);
  waitMore(3);
  //write pin low to complete change
  PORTG &= ~_BV(0);
  //give the mirror time to move
  waitMore(cycles);
  
}



int scan() {
  int numScans = 0;
  while (analogRead(0) > threshold && numScans < 5) {
        Serial.print("\e[KTry #: ");
        Serial.print((numScans+1));
		Serial.print("\e[K\r\n");
        Serial.print("\e[KScanning, please wait...\e[K\r\n"); 
        //set starting position to last know beam location
        Pos_X = Initial_X;
        Pos_Y = Initial_Y;
        
        //move to last know beam location
        changeX(Pos_X,3);
        changeY(Pos_Y, 300);
        //printPos(); //uncomment this line to have outputs printed to output serial stream during scanning
        
        //this creates a 10x10 grid that scans from the center out in a spiral like square pattern
	for (int i=1; i<=10; i++) {
          if (analogRead(0) < threshold) { return numScans; }
    	  for (int j=1; j<=i; j++) {
	    if (analogRead(0) < threshold) { return numScans; }
	    Pos_X = Pos_X + (pow(-1, (i))*Scale_factor);
	    changeX(Pos_X, 300);
            //printPos(); //this makes the scans VERY slow
            		
	}
		
        for (int j=1; j<=i; j++) {
	  if (analogRead(0) < threshold) { return numScans; }
	  Pos_Y = Pos_Y + (pow(-1, (i))*Scale_factor);
	  changeY(Pos_Y, 300);
          //printPos(); //uncomment this line to have outputs printed to output serial stream during scanning
			
        }
      }
      numScans++;
  }
  
  return numScans;
}

void track() {
  //reset Initial_X and Intial_Y to newly found beam location
  Initial_Y = Pos_Y;
  Initial_X = Pos_X;
  
  //move beam based on position sensor x output voltage
  Pos_X = Pos_X + (analogRead(2) - centerX)/3;
  //if (analogRead(2) > centerX) { Pos_X = Pos_X - stepX; }
  //else { Pos_X = Pos_X + stepX; }
  changeX(Pos_X, 2);
      
  //move beam based on position sensor y output voltage
  Pos_Y = Pos_Y + (analogRead(3) - centerY)/3;
  //if (analogRead(3) > centerY){ Pos_Y = Pos_Y - stepY; }
  //else { Pos_Y = Pos_Y + stepY; }
  changeY(Pos_Y, 2);
  printPos(); //uncomment this line to have outputs printed to output serial stream during tacking
  
}

//sends that it is ok to raise beam power
void sendClear() {
	PORTH |= _BV (4); //digitalWrite(5, HIGH);

}

void shutDown() {
	Serial.print("\e[KError detected, shutting down...\e[K\r\n");
        
	//send low to lab-jack, shutter, interlock
	//send low to interlock (probably on pin 3)
	PORTH &= ~_BV(3); //digitalWrite(6, LOW) //to interlock
        PORTH &= ~_BV(4); //digitalWrite(7, LOW) //to computer (beam high OK)
        PORTG &= ~_BV (5); //digitalWrite(4, LOW) //to shutter
	PORTE &= ~_BV (3); // digitalWrite(5, LOW) //to computer (CTF)
        delay(4000);
	//while pin from computer is not high, loop to infinity and beyond
	int countDots = 0;
        String waiting = "Scanning/Tracking stopped, waiting for CTS from Lab-jack.";
        while((PINF & _BV (6)) == 0) { 
            Serial.print("\e[K");
            Serial.print(waiting);
            Serial.print("\e[K\r");
            if (countDots > 5) {
                  waiting = "Scanning/Tracking stopped, waiting for CTS from Lab-jack.";
                  countDots = 0;
            }
            else {
                  waiting += ".";
                  countDots++;
            } 
            delay(500); 
         }
	//reinitialize everything, begin restart process
	initialize();
	
}
	
void found() {
    Serial.print("\e[KSignal is found, tracking...\e[K\r\n");
    delay(100);
	foundOnce = true;
	firstLost = true;
	sendClear();
	
}
void lost() {
        //checks to see if 5 seconds have elapsed since the beam was first lost, less than 5
        //continue to scan
	if ((millis() - lostTime) < 5000) { scans = scan(); }
        //if 5 or more seconds have passed, proceed with shutdown
	else { 
          shutDown(); 
          PORTH &= ~_BV(4); //digitalWrite(7, LOW) //to computer (beam high no longer OK)
        }
	
}

void loop()
{	
  //while lab-jack is keeping digital pin 2 high, scan or track
  while((PINF & _BV(6)) != 0) {
    //if the combined output signal from the position sensor is above threshold, scan
    if (analogRead(0) > threshold) {
		//if the beam has not been found since the last initialization, just scan
                //the number that scans is set to decides how many scans to complete before checking
		if (!foundOnce && scans < 5) { scans = scan(); }
		//if the beam has been found since last initialization, and subsequently lost, log time of loss
		//and perform scan for no more than 5 seconds
		else { 
			//first time the beam is lost, set time of loss and then scan
			if (firstLost) { 
				lostTime = millis(); 
				firstLost = false;
				lost(); 
			} 
			//while still lost, check if less than 5 seconds have
                        //have elapsed, if not, continue to scan. Otherwise, shutdown
			else {
				lost(); 
			} 
		}
    }
    //if it is below threshold, track beam
    else { 
		//if it has not been found before, mark as found and send "clear to turn on laser"
                //if this is the first time it has been found since it has been lost, reset parameters
                //for waiting 5 seconds before shutdown
		if (!foundOnce || firstLost == false) { found(); } 
		track(); 
	}
    
  }
  shutDown();
  
}
