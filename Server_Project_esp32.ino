#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

#define SD_CS_PIN 5 // Change to your SD card CS pin

const char* ssid = "Redmi 12 5G";
const char* password = "00000000";

AsyncWebServer server(80);
File root;

// HTML template for the web interface
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP32 File Manager</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        h1 { color: #333; }
        table { width: 100%; border-collapse: collapse; margin: 20px 0; }
        th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }
        th { background-color: #f4f4f4; }
        a { color: #007BFF; text-decoration: none; }
        a:hover { text-decoration: underline; }
        .btn { padding: 10px 15px; background-color: #28a745; color: white; border: none; cursor: pointer; }
        .btn:hover { background-color: #218838; }
    </style>
</head>
<body>
    <h1>ESP32 File Manager</h1>
    <h2>Upload File</h2>
    <form method="POST" action="/upload" enctype="multipart/form-data">
        <input type="file" name="file" required>
        <button class="btn" type="submit">Upload</button>
    </form>
    <h2>File List</h2>
    <table>
        <tr>
            <th>File Name</th>
            <th>Size</th>
            <th>Actions</th>
        </tr>
        %FILE_LIST%
    </table>
</body>
</html>
)rawliteral";

// Replace %FILE_LIST% with dynamic content
String getFileList() {
    String list = "";
    File root = SD.open("/");
    while (true) {
        File entry = root.openNextFile();
        if (!entry) break;
        list += "<tr><td>" + String(entry.name()) + "</td><td>" + String(entry.size()) + " bytes</td>";
        list += "<td><a href=\"/download?file=" + String(entry.name()) + "\">Download</a> | ";
        list += "<a href=\"/delete?file=" + String(entry.name()) + "\" style=\"color:red;\">Delete</a></td></tr>";
        entry.close();
    }
    return list;
}

void setup() {
    Serial.begin(115200);

    // Connect to Wi-Fi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.println("Connecting to WiFi...");
    }
    Serial.println("Connected to WiFi");
    Serial.println(WiFi.localIP());

    // Initialize SD card
    if (!SD.begin(SD_CS_PIN)) {
        Serial.println("SD Card Mount Failed");
        return;
    }

    // Serve the main page
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        String page = htmlPage;
        page.replace("%FILE_LIST%", getFileList());
        request->send(200, "text/html", page);
    });

    // Handle file upload
    server.on("/upload", HTTP_POST, [](AsyncWebServerRequest *request) {},
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
        static File uploadFile;
        if (!index) {
            uploadFile = SD.open("/" + filename, FILE_WRITE);
        }
        if (uploadFile) {
            uploadFile.write(data, len);
        }
        if (final) {
            uploadFile.close();
            request->send(200, "text/plain", "File Uploaded Successfully");
        }
    });

    // Handle file download
    server.on("/download", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("file")) {
        String filename = request->getParam("file")->value();
        if (!filename.startsWith("/")) {
            filename = "/" + filename; // Ensure the path starts with '/'
        }
        if (SD.exists(filename)) {
            request->send(SD, filename, "application/octet-stream");
        } else {
            request->send(404, "text/plain", "File Not Found");
        }
    } else {
        request->send(400, "text/plain", "File Parameter Missing");
    }
});

    // Handle file deletion
    server.on("/delete", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("file")) {
        String filename = request->getParam("file")->value();
        if (!filename.startsWith("/")) {
            filename = "/" + filename; // Ensure the path starts with '/'
        }
        if (SD.exists(filename)) {
            SD.remove(filename);
            request->send(200, "text/plain", "File Deleted Successfully");
        } else {
            request->send(404, "text/plain", "File Not Found");
        }
    } else {
        request->send(400, "text/plain", "File Parameter Missing");
    }
});


    // Start server
    server.begin();
}

void loop() {
    // Nothing to do here
}
