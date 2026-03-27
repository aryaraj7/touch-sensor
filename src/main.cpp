#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "Narayan 2G";
const char* password = "narayan516";

const int TOUCH_PIN = 13;
const unsigned long DEBOUNCE_MS = 1000;

hw_timer_t *timer = NULL;
volatile bool timerExpired = true;
volatile bool touched = false;

WebServer server(80);

void IRAM_ATTR onTimer() {
  timerExpired = true;
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head><title>Touch Sensor</title></head>
<body>
<h1>Waiting for touch...</h1>
<script>
setInterval(function() {
  fetch('/status').then(r => r.text()).then(s => {
    if (s === 'touched') {
      window.location.href = 'https://www.youtube.com/';
    }
  });
}, 500);
</script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleStatus() {
  if (touched) {
    touched = false;
    server.send(200, "text/plain", "touched");
  } else {
    server.send(200, "text/plain", "waiting");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);

  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &onTimer, true);
  timerAlarmWrite(timer, DEBOUNCE_MS * 1000, false);
  timerAlarmEnable(timer);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    unsigned long start = millis();
    while (millis() - start < 500) { /* wait */ }
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Connected to WiFi!");
  String ip = WiFi.localIP().toString();
  Serial.println("Open this in Chrome: http://" + ip);
  Serial.flush();

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.begin();
}

void loop() {
  server.handleClient();

  if (digitalRead(TOUCH_PIN) == HIGH && timerExpired) {
    timerExpired = false;
    timerRestart(timer);
    timerAlarmEnable(timer);

    touched = true;
    Serial.println("Touch detected!");
  }
}
