#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESP32Servo.h>

const char* ssid = "";     // <-- Put your WiFi
const char* password = "abhirocks@04"; // <-- Put your password

WiFiUDP udp;
unsigned int localUdpPort = 4210;  // Port to listen on
char incomingPacket[255];
IPAddress remoteIP;
unsigned int remotePort;

Servo myservo;

TaskHandle_t sendTaskHandle;
TaskHandle_t receiveTaskHandle;

void sendTask(void *param) {
    while (true) {
        if (remoteIP) { // If we've received from someone, we know where to send back
            String message = "Hello from ESP32 via UDP!";
            udp.beginPacket(remoteIP, remotePort);
            udp.write((const uint8_t*)message.c_str(), message.length());
            udp.endPacket();
            Serial.println("Sent to MATLAB: Hello from ESP32 via UDP!");
        }
        vTaskDelay(2000 / portTICK_PERIOD_MS); // Send every 2 seconds
    }
}

void receiveTask(void *param) {
    while (true) {
        int packetSize = udp.parsePacket();
        if (packetSize) {
            int len = udp.read(incomingPacket, 255);
            if (len > 0) {
                incomingPacket[len] = 0;
            }
            Serial.print("Received from MATLAB: ");
            Serial.println(incomingPacket);

            int servoAngle = atoi(incomingPacket);
            myservo.write(servoAngle);
            Serial.print("Printed angle :");
            Serial.println(servoAngle);
            
            // Save sender's info to reply back
            remoteIP = udp.remoteIP();
            remotePort = udp.remotePort();
        }
        vTaskDelay(100 / portTICK_PERIOD_MS); // check every 100 ms
    }
}

void setup() {
    Serial.begin(115200);
    
    WiFi.begin(ssid, password);
    Serial.println("Connecting to WiFi...");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nConnected to WiFi!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    udp.begin(localUdpPort);
    Serial.printf("UDP listening on IP: %s, port: %d\n", WiFi.localIP().toString().c_str(), localUdpPort);

    myservo.attach(14);

    xTaskCreatePinnedToCore(sendTask, "SendTask", 4096, NULL, 1, &sendTaskHandle, 1);  // Core 1
    xTaskCreatePinnedToCore(receiveTask, "ReceiveTask", 4096, NULL, 1, &receiveTaskHandle, 0); // Core 0
}

void loop() {
    // Nothing here, tasks are handling everything
}