#include "WebController.h"
#include "Config.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <LittleFS.h>

WebController::WebController(MotorShield &m, ServoController &s, PoseStorage &p) : motors_(m), servos_(s), storage_(p) {}

void WebController::sendState(uint8_t client)
{
    const uint8_t *a = servos_.targets();
    String msg = "{\"type\":\"state\",\"angles\":[";
    for (int i = 0; i < 4; i++)
    {
        if (i)
            msg += ',';
        msg += String(a[i]);
    }
    msg += "]}";
    ws_.sendTXT(client, msg);
}

void WebController::broadcastState()
{
    const uint8_t *a = servos_.targets();
    String msg = "{\"type\":\"state\",\"angles\":[";
    for (int i = 0; i < 4; i++)
    {
        if (i)
            msg += ',';
        msg += String(a[i]);
    }
    msg += "]}";
    ws_.broadcastTXT(msg);
}

void WebController::event(uint8_t client, WStype_t type, uint8_t *payload, size_t length)
{
    if (type == WStype_CONNECTED)
    {
        sendState(client);
        return;
    }
    if (type == WStype_DISCONNECTED)
    {
        if (controller_ == client)
        {
            motors_.stop();
            controller_ = -1;
            lastDrive_ = 0;
        }
        return;
    }
    if (type != WStype_TEXT || length == 0 || length > 80)
        return;
    char msg[81];
    memcpy(msg, payload, length);
    msg[length] = 0;
    // Serial.println(msg);
    // Simple bounded protocol: drive,left,right | servo,joint,angle | stop | home
    if (!strcmp(msg, "stop"))
    {
        if (controller_ == -1 || controller_ == client)
        {
            motors_.stop();
            controller_ = -1;
            lastDrive_ = 0;
        }
        return;
    }
    if (controller_ != -1 && controller_ != client)
        return; // single active controller
    int x, y;
    char tail;
    if (sscanf(msg, "drive,%d,%d%c", &x, &y, &tail) == 2)
    {
        if (x < -255 || x > 255 || y < -255 || y > 255)
            return;
        controller_ = client;
        lastDrive_ = millis();
        motors_.drive(x, y);
        return;
    }
    if (sscanf(msg, "servo,%d,%d%c", &x, &y, &tail) == 2)
    {
        if (x < 0 || x > 3)
            return;
        controller_ = client;
        if (servos_.setTarget(x, y))
        {
            poseDirty_ = true;
            lastPoseChange_ = millis();
            broadcastState();
        }
        return;
    }
    if (!strcmp(msg, "home"))
    {
        controller_ = client;
        for (int i = 0; i < 4; i++)
            servos_.setTarget(i, Config::SERVO_HOME[i]);
        poseDirty_ = true;
        lastPoseChange_ = millis();
        broadcastState();
    }
}

void WebController::begin()
{
    LittleFS.begin(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(Config::AP_SSID, Config::AP_PASSWORD);
    if (MDNS.begin(Config::HOSTNAME))
    {
        MDNS.addService("http", "tcp", 80);
    }
    http_.on("/", HTTP_GET, [this]()
             {File f=LittleFS.open("/index.html","r");if(!f){http_.send(404,"text/plain","Upload LittleFS data");return;}http_.streamFile(f,"text/html");f.close(); });
    http_.on("/style.css", HTTP_GET, [this]()
             {File f=LittleFS.open("/style.css","r");if(!f){http_.send(404);return;}http_.streamFile(f,"text/css");f.close(); });
    http_.on("/app.js", HTTP_GET, [this]()
             {File f=LittleFS.open("/app.js","r");if(!f){http_.send(404);return;}http_.streamFile(f,"application/javascript");f.close(); });
    http_.begin();
    ws_.begin();
    ws_.onEvent([this](uint8_t n, WStype_t t, uint8_t *p, size_t l)
                { event(n, t, p, l); });
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
}

void WebController::update()
{
    http_.handleClient();
    ws_.loop();
    uint32_t now = millis();
    if (controller_ != -1 && lastDrive_ && now - lastDrive_ > Config::DRIVE_TIMEOUT_MS)
    {
        motors_.stop();
        lastDrive_ = 0;
    }
    if (poseDirty_ && now - lastPoseChange_ >= Config::POSE_SAVE_IDLE_MS)
    {
        storage_.save(servos_.targets());
        poseDirty_ = false;
    }
}
