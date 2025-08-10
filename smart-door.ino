#include <WiFi.h>
#include <WebServer.h>
#include <Keypad.h>
#include <ESP32Servo.h>

// Hardware Configuration
#define LED_RED_PIN 21      
#define LED_GREEN_PIN 22   
#define SERVO_PIN 23        

// WiFi Credentials
const char* ssid = "Mosh";
const char* password = "Mosh2002";

// OTP Configuration
const int OTP_VALIDITY = 120000; // 2 minutes

// Keypad Configuration
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 12, 14, 27}; // Connect to row pinouts
byte colPins[COLS] = {26, 25, 33, 32}; // Connect to column pinouts

// Global Variables
WebServer server(80);
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
Servo doorLockServo;
char generatedOTP[5] = "";
char enteredOTP[5] = "";
byte otpIndex = 0;
unsigned long otpExpiryTime = 0;
bool doorUnlocked = false;

void lockDoor() {
  digitalWrite(LED_RED_PIN, HIGH);    // Red ON = Lockedvs
  digitalWrite(LED_GREEN_PIN, LOW);   // Green OFF
  doorLockServo.write(0);             // Lock position (adjust angle as needed)
  doorUnlocked = false;
  Serial.println("Door locked");
}

void unlockDoor() {
  digitalWrite(LED_RED_PIN, LOW);     // Red OFF
  digitalWrite(LED_GREEN_PIN, HIGH);  // Green ON = Unlocked
  doorLockServo.write(90);            // Unlock position (adjust angle as needed)
  doorUnlocked = true;
  Serial.println("Door unlocked");
}

void handleKeypad() {
  char key = keypad.getKey();
  
  if (key) {
    Serial.print("Key pressed: ");
    Serial.println(key);
    
    if (key == 'D') { // Submit OTP
      enteredOTP[otpIndex] = '\0'; // Null terminate the string
      if (otpIndex == 4) {
        Serial.print("Submitted OTP: ");
        Serial.println(enteredOTP);
        
        if (strcmp(enteredOTP, generatedOTP) == 0 && millis() < otpExpiryTime) {
          unlockDoor();
          otpIndex = 0;
          memset(enteredOTP, 0, sizeof(enteredOTP)); // Clear entered OTP
        } else {
          Serial.println("Invalid OTP");
          // Blink red LED to indicate error
          for (int i = 0; i < 3; i++) {
            digitalWrite(LED_RED_PIN, LOW);
            delay(200);
            digitalWrite(LED_RED_PIN, HIGH);
            delay(200);
          }
        }
      }
      otpIndex = 0;
      memset(enteredOTP, 0, sizeof(enteredOTP)); // Clear entered OTP
    }
    else if (key == '*') { // Clear input
      otpIndex = 0;
      memset(enteredOTP, 0, sizeof(enteredOTP));
      Serial.println("Input cleared");
    }
    else if (otpIndex < 4 && isDigit(key)) { // Only accept digits
      enteredOTP[otpIndex] = key;
      otpIndex++;
      Serial.print("Current OTP input: ");
      for (int i = 0; i < otpIndex; i++) {
        Serial.print(enteredOTP[i]);
      }
      Serial.println();
    }
  }
}

void handleRoot() {
 String html = R"=====( <!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Door Lock</title>
    <style>
        :root {
            --primary: #3a86ff;
            --danger: #ef233c;
            --success: #06d6a0;
            --dark: #2b2d42;
            --light: #f8f9fa;
            --shadow: 0 4px 20px rgba(0, 0, 0, 0.1);
        }
        
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
            font-family: 'Inter', system-ui, sans-serif;
        }
        
        body {
            background: #001f4d;
            color: var(--dark);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }
        
        .card {
            background: white;
            border-radius: 16px;
            box-shadow: var(--shadow);
            padding: 2.5rem;
            width: 100%;
            max-width: 420px;
            text-align: center;
            transition: transform 0.3s ease;
        }
        
        .card:hover {
            transform: translateY(-5px);
        }
        
        h1 {
            color: var(--primary);
            margin-bottom: 1.5rem;
            font-weight: 700;
            font-size: 1.8rem;
        }
        
        .status-container {
            margin: 2rem 0;
            display: flex;
            flex-direction: column;
            align-items: center;
            gap: 1rem;
        }
        
        .status {
            font-size: 1.2rem;
            font-weight: 600;
            padding: 1rem 2rem;
            border-radius: 50px;
            width: fit-content;
        }
        
        .locked {
            background-color: var(--danger);
            color: white;
            animation: pulse-red 2s infinite;
        }
        
        .unlocked {
            background-color: var(--success);
            color: white;
            animation: pulse-green 2s infinite;
        }
        
        @keyframes pulse-red {
            0% { box-shadow: 0 0 0 0 rgba(239, 35, 60, 0.7); }
            70% { box-shadow: 0 0 0 12px rgba(239, 35, 60, 0); }
            100% { box-shadow: 0 0 0 0 rgba(239, 35, 60, 0); }
        }
        
        @keyframes pulse-green {
            0% { box-shadow: 0 0 0 0 rgba(6, 214, 160, 0.7); }
            70% { box-shadow: 0 0 0 12px rgba(6, 214, 160, 0); }
            100% { box-shadow: 0 0 0 0 rgba(6, 214, 160, 0); }
        }
        
        .led {
            width: 24px;
            height: 24px;
            border-radius: 50%;
            margin-top: 1rem;
            box-shadow: 0 0 12px currentColor;
        }
        
        .form-group {
            margin: 1.5rem 0;
            width: 100%;
        }
        
        input {
            width: 100%;
            padding: 1rem;
            border: 2px solid #e9ecef;
            border-radius: 8px;
            font-size: 1rem;
            text-align: center;
            letter-spacing: 0.5em;
            margin-bottom: 1rem;
            transition: all 0.3s ease;
        }
        
        input:focus {
            outline: none;
            border-color: var(--primary);
            box-shadow: 0 0 0 3px rgba(58, 134, 255, 0.2);
        }
        
        .btn {
            background-color: var(--primary);
            color: white;
            border: none;
            padding: 1rem;
            border-radius: 8px;
            cursor: pointer;
            font-size: 1rem;
            font-weight: 600;
            width: 100%;
            transition: all 0.3s ease;
            margin: 0.5rem 0;
        }
        
        .btn:hover {
            opacity: 0.9;
            transform: translateY(-2px);
        }
        
        .btn:active {
            transform: translateY(0);
        }
        
        .btn-secondary {
            background-color: #6c757d;
        }
        
        .otp-display {
            font-size: 1.5rem;
            letter-spacing: 0.5em;
            margin: 1rem 0;
            padding: 1rem;
            background: #f8f9fa;
            border-radius: 8px;
            display: none;
        }
        
        @media (max-width: 480px) {
            .card {
                padding: 1.5rem;
            }
            
            h1 {
                font-size: 1.5rem;
            }
            
            input {
                padding: 0.8rem;
                letter-spacing: 0.3em;
            }
        }
    </style>
</head>
<body>
    <div class="card">
        <h1>Smart Door Lock</h1>
        
        <div class="status-container">
            <div id="status" class="status locked">LOCKED</div>
            <div id="led" class="led" style="background-color: var(--danger);"></div>
        </div>
        
        <div class="form-group">
            <button class="btn" onclick="requestOTP()">Generate Unlock Code</button>
            <div id="otpDisplay" class="otp-display"></div>
        </div>
    </div>
    
    <script>
        function updateUI(isLocked) {
            const statusDiv = document.getElementById('status');
            const led = document.getElementById('led');
            
            if (isLocked) {
                statusDiv.className = "status locked";
                statusDiv.textContent = "LOCKED";
                led.style.backgroundColor = "var(--danger)";
            } else {
                statusDiv.className = "status unlocked";
                statusDiv.textContent = "UNLOCKED";
                led.style.backgroundColor = "var(--success)";
            }
        }
        
        function requestOTP() {
            fetch('/request_otp')
                .then(response => {
                    if (!response.ok) throw new Error('Network error');
                    return response.text();
                })
                .then(otp => {
                    const otpDisplay = document.getElementById('otpDisplay');
                    otpDisplay.textContent = otp;
                    otpDisplay.style.display = 'block';
                    setTimeout(() => {
                        otpDisplay.style.display = 'none';
                    }, 30000); // Hide OTP after 30 seconds
                })
                .catch(error => {
                    alert("Failed to generate OTP");
                    console.error('Error:', error);
                });
        }
        
        // Initialize UI
        updateUI(true);
    </script>
</body>
</html>
)=====";
server.send(200, "text/html", html);
}

void handleUnlock() {
  if (server.hasArg("otp")) {
    String otp = server.arg("otp");
    if (otp.equals(generatedOTP) && millis() < otpExpiryTime) {
      unlockDoor();
      server.send(200, "text/plain", "Door unlocked");
    } else {
      server.send(401, "text/plain", "Invalid OTP");
    }
  } else {
    server.send(400, "text/plain", "Missing OTP");
  }
}

void handleStatus() {
  server.send(200, "text/plain", doorUnlocked ? "UNLOCKED" : "LOCKED");
}

void handleRequestOTP() {
  snprintf(generatedOTP, sizeof(generatedOTP), "%04d", random(1000, 9999));
  otpExpiryTime = millis() + OTP_VALIDITY;
  server.send(200, "text/plain", generatedOTP);
  Serial.print("Generated OTP: ");
  Serial.println(generatedOTP);
}

void setup() {
  Serial.begin(115200);
  
  // Initialize hardware
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  doorLockServo.attach(SERVO_PIN);
  lockDoor(); // Start in locked state
  
  // Connect to WiFi
  Serial.println("\nAttempting to connect to:");
Serial.println("SSID: " + String(ssid));
Serial.println("Password: " + String(password));
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  
  // Set up web server
  server.on("/", handleRoot);
  server.on("/unlock", handleUnlock);
  server.on("/status", handleStatus);
  server.on("/request_otp", handleRequestOTP);
  server.begin();
  
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
  handleKeypad();
  
  // Auto-lock after expiration
  if (doorUnlocked && millis() > otpExpiryTime + 10000) {
    lockDoor();
  }
}