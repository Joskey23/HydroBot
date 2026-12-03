#include "DHT.h"
#include <AccelStepper.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#define SOUND_SPEED 0.034
#define CM_TO_INCH 0.393701
#define FIREBASE_HOST "https://iot-irrigation-a0027-default-rtdb.asia-southeast1.firebasedatabase.app/"
#define API_KEY "AIzaSyA2gIkR89G2Jc0PnVG0Tp7i0-vRurl7ZNs"
#define urgentbutton 4
//const char* ssid = "Kerajaan Langit";
//const char* password = "Av4d4K3davra";
//const char* ssid = "CyberiaB152_2.4Ghz";
//const char* password = "B152@2002";
const char* ssid = "SPYWARE.net";//define the network pararmeter
const char* password = "mkmk3939";
//const char* ssid = "JojoTocatoca";//define the network SSID
//const char* password = "Amongus2373";//define the network password
//firebase parameter initialization
FirebaseData fbdo;
FirebaseAuth auth;//authenticate anomynese
FirebaseConfig config;
int battpin1  = 14;
int battpin2  = 27;   // Analog input pin
const int trigPin = 26;
const int echoPin = 25;
int sensorValue1; 
int sensorValue2;
long duration;
float distanceCm;
float distanceInch;
float calibration1 = 1.06; // Check  Battery voltage using multimeter & add/subtract the value
float calibration2 = 1.04; // Check  Battery voltage using multimeter & add/subtract the value
float voltage1;
float voltage2;
float bat_percentage1;
float bat_percentage2;
float h;
float t;
volatile bool stopprogram=false;
unsigned long sendDataPrevMillis = 0;//declare the variable that store the programming time
bool signupOK = false;
int pumpstatus;//3 modes for pump
const int dhtpin=33;//pin 33 for dht sensor
const int sensorpin=36;//Vn pin for the sensor
const int sensorpin2=35;//for sensor 2
const int sensorpin3=34;//for sensor 3
const int pumppin=21;//for water pump
const int motorpin=7;//for stepper motor
const int sensorThreshold=2172;// the wetter, the lower the sensorlevel, like dryness! Once normalized, it is 30%
const int sensorThreshold2=2240;
const int sensorThreshold3=2238;
double sensorLevel=0;//store analog values from the soil moisture sensor
double sensorLevel2=0;
double sensorLevel3=0;
double percentage_sensorlevel;//normlised values of the sensor level in percentage
double percentage_sensorlevel2;
double percentage_sensorlevel3;
// Define number of steps per revolution:
const int stepsPerRevolution = 200;
// Initialize the stepper library on pins 8 through 11:
int motorstatus;//3 modes for motor

//initialise variable to record position of motor
double Diameter_of_pulley=0.79;
double circumference= Diameter_of_pulley*3.142;
double distance_per_step= circumference/stepsPerRevolution;
int stepstaken=0;//the number of steps motor has taken
double motor_position;
// Initialize the stepper library on pins 16 through 19:
AccelStepper stepper(AccelStepper::FULL4WIRE, 19, 18, 17, 16);// stepper motor uses pin 19,18,17,16 as IN1,2,3,4
long moveToPosition = stepsPerRevolution; // Set the desired position
DHT dht(dhtpin, DHT11);
void readandprint_position(){
  stepstaken = stepper.currentPosition();
                      Serial.print("positionin steps:");
                      Serial.print(stepstaken);
                      Serial.println("steps");
  motor_position = stepstaken*distance_per_step;
                      Serial.print("position in cm:");
                      Serial.print(motor_position);
                      Serial.println("cm");
  if (Firebase.RTDB.setFloat(&fbdo, "/motor/distance", motor_position)){
  Serial.print("Distance (cm): ");
  Serial.println(motor_position);
}                    
};
void motor_move(int step){
  stepper.moveTo(step);
  stepper.runToPosition();
};
//interrupt function stop the whole program
void IRAM_ATTR urgent_ISR(){
  Serial.println("Urgent button pressed");
  stopprogram=!stopprogram;
};
//functions for shortcut
void Wificonnect(){
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED){
    delay(1000);
    Serial.println("Connecting to Wifi...");
  }
  Serial.println("Connected to WiFi");
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
};
//functions for shortcut
void getinputpump(){
   if(Firebase.RTDB.getInt(&fbdo, "/pump/digital")){
      if (fbdo.dataType() == "int")
      {
        pumpstatus = fbdo.intData();
        Serial.print("Successful READ from ");
        Serial.print(fbdo.dataPath());
        Serial.print(":");
        Serial.println(pumpstatus);
        }
}
};
//functions for shortcut
void sendsensorlevel(){
  if (Firebase.RTDB.setFloat(&fbdo, "/Moisture sensor/dryness", percentage_sensorlevel)) {
              Serial.print("Dryness level by the moisture sensor: ");//get dryness and print it in firebase
               Serial.print(percentage_sensorlevel);
                Serial.println("%");
           }
           else{
              Serial.println("fail to get sensor readings, ERROR ERROR ERROR");
           }
};
void sendsensorlevel2(){
  if (Firebase.RTDB.setFloat(&fbdo, "/Moisture sensor2/dryness", percentage_sensorlevel2)) {
              Serial.print("Dryness level by the moisture sensor2: ");//get dryness and print it in firebase
               Serial.print(percentage_sensorlevel2);
                Serial.println("%");
           }
           else{
              Serial.println("fail to get sensor readings2, ERROR ERROR ERROR");
           }
};
void sendsensorlevel3(){
  if (Firebase.RTDB.setFloat(&fbdo, "/Moisture sensor3/dryness", percentage_sensorlevel3)) {
              Serial.print("Dryness level by the moisture sensor3: ");//get dryness and print it in firebase
               Serial.print(percentage_sensorlevel3);
                Serial.println("%");
           }
           else{
              Serial.println("fail to get sensor readings3, ERROR ERROR ERROR");
           }
};
void sendDHT(){
h = dht.readHumidity();
t = dht.readTemperature();
if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
if (Firebase.RTDB.setFloat(&fbdo, "/DHT/humidity", h)){
  Serial.print("Humidity: ");
  Serial.print(h);
  Serial.println("%");
}
if (Firebase.RTDB.setFloat(&fbdo, "/DHT/temperature", t)){
  Serial.print("Temperature: ");
  Serial.print(t);
  Serial.println("°C ");
}
};

void autopump(int sensornumber,int motorpos, int sensorlvl, int sensorthres){
  if(sensorlvl>=sensorthres)
                    {//Over the threshold
                      Serial.printf("Moisture level %d too low, motor to sensor %d and water pump on\n", sensornumber, sensornumber);
                      motor_move(motorpos);
                      readandprint_position();
                      delay(2000);
                      digitalWrite(pumppin, HIGH);
                      delay(3000);//pump on for 5 secs(can add)
                      digitalWrite(pumppin, LOW);
                      delay(1000);
                    }
   else             {//not over the threshold
                      Serial.printf("Moisture level %d normal\n", sensornumber);
                      digitalWrite(pumppin, LOW);
                      delay(1000);//delay to chk moisture level clearly
                    }
                    
};
//functions for shortcut
void mode01pump(){
   while (pumpstatus==0||pumpstatus==1){
            pumpstatus=Firebase.RTDB.getInt(&fbdo, "/pump/digital");
            pumpstatus=fbdo.intData();
            sensorLevel=analogRead(sensorpin);//Read status of sensor pin
            sensorLevel2=analogRead(sensorpin2);//Read status of sensor pin2
            sensorLevel3=analogRead(sensorpin3);//Read status of sensor pin3

            percentage_sensorlevel=((sensorLevel-1000)/3000)*100;//turn sensor level to percentage
            percentage_sensorlevel2=((sensorLevel2-1000)/3000)*100;//turn sensor level to percentage
            percentage_sensorlevel3=((sensorLevel3-1000)/3000)*100;//turn sensor level to percentage

            Firebase.RTDB.setFloat(&fbdo, "Moisture sensor/dryness", percentage_sensorlevel);
            Firebase.RTDB.setFloat(&fbdo, "Moisture sensor2/dryness", percentage_sensorlevel2);
            Firebase.RTDB.setFloat(&fbdo, "Moisture sensor3/dryness", percentage_sensorlevel3);
            
           if (pumpstatus==0){
              digitalWrite(pumppin, LOW);
                Serial.println("user turn off water pump");
                delay(1000);
              }
            if (pumpstatus==1){
              digitalWrite(pumppin, HIGH);
              Serial.println("user turn on water pump");
              delay(1000);
              }
              delay(2000);
           }
           Serial.println("return to automatic mode");
};
void sendUltrasonic(){
  double waterlevel;
      // Clears the trigPin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  // Sets the trigPin on HIGH state for 10 micro seconds
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
    // Reads the echoPin, returns the sound wave travel time in microseconds
  duration = pulseIn(echoPin, HIGH);
  
  // Calculate the distance
  distanceCm = duration * SOUND_SPEED/2;
  
  // Convert to inches
  distanceInch = distanceCm * CM_TO_INCH;

  if (Firebase.RTDB.setFloat(&fbdo, "/ultra/distance(cm)", distanceCm)){
  Serial.print("Distance (cm): ");
  Serial.println(distanceCm);
}
if (Firebase.RTDB.setFloat(&fbdo, "/ultra/distance(inch)", distanceInch)){
  Serial.print("Distance (inch): ");
  Serial.println(distanceInch);
}
waterlevel=map(distanceCm, 15, 2, 0,100);
if (Firebase.RTDB.setFloat(&fbdo, "/ultra/water level", waterlevel)){
  Serial.print("water level: ");
  Serial.println(waterlevel);
}
};
float mapfloat(float x, float in_min, float in_max, float out_min, float out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
};

void batterylevel(){
  int overall=(bat_percentage1+bat_percentage2)/2;
  sensorValue1 = analogRead(battpin1);
  sensorValue2 = analogRead(battpin2);
  voltage1 = (((sensorValue1 * 3.3) / 4095) * 2 * calibration1); //multiply by two as voltage divider network is 100K & 100K Resistor
  voltage2 = (((sensorValue2 * 3.3) / 4095) * 2 * calibration2);

  bat_percentage1 = mapfloat(voltage1, 2.8, 4.2, 0, 100); //2.8V as  Battery Cut off Voltage & 4.2V as Maximum Voltage
  bat_percentage2 = mapfloat(voltage2, 2.8, 4.2, 0, 100);

  if (bat_percentage1 >= 100)
  {
    bat_percentage1 = 100;
  }
  if (bat_percentage1 <= 0)
  {
    bat_percentage1 = 0;
  }
   if (bat_percentage2 >= 100)
  {
    bat_percentage2 = 100;
  }
  if (bat_percentage2 <= 0)
  {
    bat_percentage2 = 0;
  }
  if (Firebase.RTDB.setFloat(&fbdo, "/battery/level", overall)){
  Serial.print("battery level: ");
  Serial.println(overall);
}
};

void setup() {
  Serial.begin(115200);// set the baud rate to 115200
  pinMode(BUILTIN_LED,OUTPUT);// to indicate database is connected
  pinMode(pumppin,OUTPUT);// for pump to be output
  pinMode(sensorpin,INPUT);//moisture sensor as input
  pinMode(sensorpin2,INPUT);//moisture sensor as input
  pinMode(sensorpin3,INPUT);//moisture sensor as input
  pinMode(urgentbutton,INPUT_PULLUP);//moisture sensor as input
  pinMode(trigPin, OUTPUT); // Sets the trigPin as an Output
  pinMode(echoPin, INPUT); // Sets the echoPin as an Input
  dht.begin();
  attachInterrupt(digitalPinToInterrupt(urgentbutton), &urgent_ISR, RISING);
   // Set maximum speed and acceleration
  stepper.setMaxSpeed(1000); // Adjust this value as needed
  stepper.setAcceleration(500); // Adjust this value as needed
  //if wifi connected, shows connected with ip...//if not, loop connecting...
  Wificonnect();
//store Web API Key and Firebase website for esp32 to be connected to firebase
  config.api_key = API_KEY;
  config.database_url = FIREBASE_HOST;
  if(Firebase.signUp(&config, &auth, "", "")){
    Serial.println("SignUp OK");
    signupOK = true;
    digitalWrite(BUILTIN_LED,HIGH);
  }
  else{
    Serial.printf("%s\n", config.signer.signupError.message.c_str());
    Serial.println("");
  }
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectNetwork(true);
}

void loop() {
  motor_position=stepstaken*distance_per_step;
  sensorLevel=analogRead(sensorpin);//Read status of sensor pin
  sensorLevel2=analogRead(sensorpin2);//Read status of sensor pin2
  sensorLevel3=analogRead(sensorpin3);//Read status of sensor pin2
  percentage_sensorlevel=map(sensorLevel,2654,1266,0,100);//normalize sensor level to percentage
  percentage_sensorlevel2=map(sensorLevel2,2630,1250,0,100);//normalize sensor level2 to percentage 
  percentage_sensorlevel3=map(sensorLevel3,3031,1424,0,100);//normalize sensor level2 to percentage 
  //send data to firebase
  if(stopprogram==true){
    while(stopprogram==true)
    {
      Serial.println("stop!!!");
      delay(1000);
    }
  }
if(stopprogram==false){
if(Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > 2000 || sendDataPrevMillis == 0))
{
  Serial.println("start program");
  readandprint_position();
  delay(3000);
  sendDataPrevMillis = millis();
  sendDHT();
  sendUltrasonic();
  sendsensorlevel();
  if(stopprogram==true){
    return;
  }
  
  Serial.println("chk sensor2");
  sendsensorlevel2();
  if(stopprogram==true){
    return;
  }
  Serial.println("chk sensor3");
  sendsensorlevel3();
  if(stopprogram==true){
    return;
  }
  Serial.println("start irrigation...");
  autopump(1,0, sensorLevel, sensorThreshold);
  if(stopprogram==true){
    return;
  }
  Serial.println("done irrigation, returning to initial position...");
                    motor_move(0);
                    readandprint_position();
  autopump(2,800, sensorLevel2, sensorThreshold2);
  if(stopprogram==true){
    return;
  }
  Serial.println("done irrigation, returning to initial position...");
                    motor_move(0);
                    readandprint_position();
  autopump(3,-800, sensorLevel3, sensorThreshold3);
  if(stopprogram==true){
    return;
  }
  Serial.println("done irrigation, returning to initial position...");
                    motor_move(0);
                    readandprint_position();

}

//Get user input
  if(Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > 5000 || sendDataPrevMillis == 0))
  {
    sendDataPrevMillis = millis();
    //getinputmotor();
    getinputpump();
    
    mode01pump();
    
    Serial.println("end program");

  }
}
}
