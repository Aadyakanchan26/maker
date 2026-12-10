#ifndef THINGPROPERTIES_H
#define THINGPROPERTIES_H

const char DEVICE_LOGIN_NAME[]  = "9c80225b-e9f8-42d8-b9f9-f0998eb24817"; // device 4
//const char DEVICE_LOGIN_NAME[]  = "3c8e9a00-f517-45e2-a8ca-c4c3169fc968"; // device 3
//const char DEVICE_LOGIN_NAME[]  = "8c84ea92-a1c1-460a-af87-e4a06d54bc15"; // device 2
//const char DEVICE_LOGIN_NAME[]  = "d2b99005-1a21-4a71-97c6-d6bd83ed84a8"; // device 1

const char SSID[]     = "Kudana";
const char PASS[]     = "Arpit@2020";

const char DEVICE_KEY[]  = "y4S2T?H3?ON89RDZGKE552DTZ";    // Secret device password device 4
//const char DEVICE_KEY[]  = "DKkQwFY??tiT5dbCRzs2?!uWA";    // Secret device password device 3
//const char DEVICE_KEY[]  = "1leE4rH8!fAWutjnBdohMQ3dH";    // Secret device password device 2
//const char DEVICE_KEY[]  = "IoIHZwOFaicC5CSXlfuSfn3mQ";    // Secret device password device 1

float flowRateCloud;
float mode1Flow;
float mode2Flow;
float mode3Flow;
float mode4Flow;
bool leakDetected=false;

void initProperties(){

  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(DEVICE_KEY);
  ArduinoCloud.addProperty(flowRateCloud, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(mode1Flow, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(mode2Flow, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(mode3Flow, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(mode4Flow, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(leakDetected, READWRITE, ON_CHANGE, NULL);
}

WiFiConnectionHandler ArduinoIoTPreferredConnection(SSID, PASS);

#endif