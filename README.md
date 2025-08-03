# ESP32-CAM Object Detection System with Email Alerts

A sophisticated IoT-based object detection system that combines edge computing with automated email alerting. This project uses an ESP32-CAM to perform real-time object detection using Edge Impulse machine learning models and sends email notifications when objects are detected.

## 🚀 Features

- **Edge AI Object Detection**: Runs machine learning inference directly on ESP32-CAM
- **Real-time Monitoring**: Continuous image capture and analysis every 2 seconds
- **Automated Email Alerts**: Sends notifications with captured images when objects are detected
- **Configurable Detection Threshold**: 60% confidence threshold for reliable detections
- **Anti-spam Protection**: 2-minute cooldown between email alerts
- **Image Collection Tool**: Dedicated Arduino sketch for training data collection
- **Web-based Interface**: Easy-to-use web interface for manual image collection

## 🏗️ System Architecture

```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│   ESP32-CAM     │    │   Local Server   │    │   Email Service │
│                 │    │   (Python/Flask) │    │   (SendGrid)    │
│ ┌─────────────┐ │    │                  │    │                 │
│ │   Camera    │ │    │ ┌──────────────┐ │    │ ┌─────────────┐ │
│ │   Module    │ │    │ │ Flask Server │ │    │ │ SendGrid    │ │
│ └─────────────┘ │    │ └──────────────┘ │    │ │ API         │ │
│                 │    │                  │    │ └─────────────┘ │
│ ┌─────────────┐ │    │ ┌──────────────┐ │    │                 │
│ │ Edge Impulse│ │    │ │ HTTP Endpoint│ │    │ ┌─────────────┐ │
│ │   Model     │ │    │ │ /send-email  │ │    │ │ Email       │ │
│ └─────────────┘ │    │ └──────────────┘ │    │ │ Recipients  │ │
│                 │    │                  │    │ └─────────────┘ │
│ ┌─────────────┐ │    │                  │    │                 │
│ │   WiFi      │ │    │                  │    │                 │
│ │  Module     │ │    │                  │    │                 │
│ └─────────────┘ │    │                  │    │                 │
└─────────────────┘    └──────────────────┘    └─────────────────┘
        │                       │                       │
        │                       │                       │
        ▼                       ▼                       ▼
   Captures Image         Receives HTTP POST        Sends Email
   Runs Inference         Processes Base64 Image    with Attachment
   Detects Objects        Calls SendGrid API        to Recipients
```

## 📋 Prerequisites

### Hardware Requirements
- **ESP32-CAM AI Thinker** with OV2640 camera module
- **Micro USB cable** for programming
- **FTDI programmer** or USB-to-TTL converter (for programming)
- **Computer** with WiFi connectivity

### Software Requirements
- **Arduino IDE** (for ESP32 development)
- **Python 3.7+** (for email server)
- **Edge Impulse Studio** account
- **SendGrid** account for email delivery

### Required Libraries
#### Arduino Libraries
- `eloquent_esp32cam` - Camera management
- `WiFi` - WiFi connectivity
- `HTTPClient` - HTTP requests
- `esp_camera` - ESP32 camera functions
- Edge Impulse SDK (generated from your model)

#### Python Libraries
```bash
pip install flask sendgrid
```

## 🔧 Installation & Setup

### 1. Hardware Setup

1. **Connect ESP32-CAM to FTDI programmer:**
   ```
   ESP32-CAM    FTDI Programmer
   ─────────    ───────────────
   VCC    →     5V
   GND    →     GND
   U0R    →     RX
   U0T    →     TX
   GPIO0  →     GND (for programming mode)
   ```

2. **Power the ESP32-CAM** and ensure the camera module is properly connected.

### 2. Edge Impulse Model Setup

1. **Create an Edge Impulse account** at [edgeimpulse.com](https://edgeimpulse.com)
2. **Create a new project** for object detection
3. **Collect training data** using the provided `Collect_Images_for_EdgeImpulse_copy_20250702084331.ino` sketch
4. **Train your model** with the collected images
5. **Deploy the model** to ESP32-CAM and download the generated library

### 3. Configuration

#### WiFi Configuration
Update the WiFi credentials in `main.cpp`:
```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

#### Server Configuration
Update the local server URL in `main.cpp`:
```cpp
const char* local_server_url = "http://YOUR_PC_IP:5000/send-email";
```

#### Email Configuration
Set up SendGrid API key as environment variable:
```bash
export SENDGRID_API_KEY="your_sendgrid_api_key_here"
```

Update email addresses in `Send_Message.py`:
```python
from_email="your_email@gmail.com"
to_emails="recipient_email@gmail.com"
```

### 4. Deployment

#### Step 1: Upload Image Collection Tool
1. Open `Collect_Images_for_EdgeImpulse_copy_20250702084331.ino` in Arduino IDE
2. Select ESP32-CAM board and correct port
3. Upload the sketch
4. Open Serial Monitor (115200 baud)
5. Note the IP address displayed

#### Step 2: Collect Training Data
1. Open the IP address in your web browser
2. Use the web interface to capture images for each class
3. Upload images to Edge Impulse Studio
4. Train your model

#### Step 3: Deploy Main Application
1. Replace the Edge Impulse library in your project with the generated one
2. Upload `main.cpp` to ESP32-CAM
3. Monitor Serial output for initialization status

#### Step 4: Start Email Server
```bash
python Send_Message.py
```

## 🎯 Usage

### Normal Operation
1. **Power on** the ESP32-CAM
2. **Wait for initialization** (WiFi connection, camera setup)
3. **Monitor Serial output** for status messages
4. **Position camera** in the area you want to monitor
5. **System will automatically** detect objects and send email alerts

### Detection Parameters
- **Inference Interval**: 2 seconds between captures
- **Confidence Threshold**: 60% (0.6) for reliable detections
- **Email Cooldown**: 2 minutes between alerts
- **Image Quality**: High-quality JPEG capture

### Monitoring
- **Serial Monitor**: Real-time status and detection logs
- **Email Alerts**: Automatic notifications with captured images
- **Local Storage**: Images saved as `snapshot.jpg` on the server

## 📁 Project Structure

```
David_Project/
├── main.cpp                                    # Main ESP32-CAM application
├── Collect_Images_for_EdgeImpulse_copy_20250702084331.ino  # Image collection tool
├── Send_Message.py                             # Python email server
├── README.md                                   # This file
└── .idea/                                      # IDE configuration files
```

## 🔍 Troubleshooting

### Common Issues

#### ESP32-CAM Not Connecting to WiFi
- Check WiFi credentials in `main.cpp`
- Ensure WiFi network is 2.4GHz (ESP32 doesn't support 5GHz)
- Verify signal strength

#### Camera Initialization Failed
- Check camera module connections
- Verify GPIO pin definitions match your hardware
- Ensure proper power supply (3.3V)

#### Email Not Sending
- Verify SendGrid API key is set correctly
- Check local server is running on correct IP/port
- Ensure ESP32 can reach the local server

#### Poor Detection Accuracy
- Collect more training data
- Ensure good lighting conditions
- Adjust confidence threshold if needed
- Retrain model with more diverse samples

### Debug Information
Enable debug output by monitoring Serial Monitor at 115200 baud rate. The system provides detailed status messages for:
- WiFi connection status
- Camera initialization
- Inference results
- Email sending status

## 🔧 Customization

### Adjusting Detection Sensitivity
Modify the confidence threshold in `main.cpp`:
```cpp
if (bb.value > 0.6) {  // Change 0.6 to desired threshold
```

### Changing Email Interval
Update the email cooldown period:
```cpp
const unsigned long EMAIL_INTERVAL = 120000; // 2 minutes in milliseconds
```

### Adding New Detection Classes
1. Collect images for new objects using the collection tool
2. Retrain your Edge Impulse model
3. Deploy the updated model to ESP32-CAM

## 📊 Performance Specifications

- **Processing Speed**: ~2 seconds per inference cycle
- **Memory Usage**: Optimized for ESP32-CAM's limited RAM
- **Image Resolution**: 320x240 (QVGA)
- **Detection Range**: Depends on camera lens and lighting
- **Email Latency**: <5 seconds from detection to email delivery

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## 📄 License

This project is open source and available under the [MIT License](LICENSE).

## 🙏 Acknowledgments

- **Edge Impulse** for the machine learning platform
- **Eloquent** for the ESP32-CAM library
- **SendGrid** for email delivery service
- **ESP32 community** for hardware support


For issues and questions:
1. Check the troubleshooting section above
2. Review Edge Impulse documentation
3. Check ESP32-CAM hardware documentation
4. Open an issue in this repository

---

**Note**: This system is designed for educational and monitoring purposes. Ensure compliance with local privacy laws when deploying in public or private spaces. 